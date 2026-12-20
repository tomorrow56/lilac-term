#include "session.h"

#include <glib/gstdio.h>

/* ---- 接続の表示名 -------------------------------------------------- */

gchar *conn_params_title(const ConnParams *p)
{
    switch (p->type) {
    case CONN_SSH:
        return g_strdup_printf("SSH: %s%s%s",
                               p->user != NULL ? p->user : "",
                               p->user != NULL ? "@" : "",
                               p->host);
    case CONN_TELNET:
        return g_strdup_printf("Telnet: %s", p->host);
    case CONN_LOCAL:
        return g_strdup("ローカル");
    case CONN_SERIAL:
        return g_strdup_printf("シリアル: %s", p->device);
    }
    return g_strdup("接続");
}

/* ---- hosts.ini の読み書き ------------------------------------------ */

static gchar *hosts_path(void)
{
    return g_build_filename(g_get_user_config_dir(),
                            "lilac-term", "hosts.ini", NULL);
}

void host_entry_free(gpointer data)
{
    HostEntry *e = data;
    g_free(e->name);
    conn_params_clear(&e->params);
    g_free(e);
}

/* エントリ (GKeyFile のグループ) → HostEntry */
static void entry_from_keyfile(GKeyFile *kf, const char *group, HostEntry *e)
{
    ConnParams *p = &e->params;
    e->name = g_strdup(group);
    conn_params_init(p);
    p->type = (ConnType)g_key_file_get_integer(kf, group, "type", NULL);
    p->host = g_key_file_get_string(kf, group, "host", NULL);
    p->port = (guint16)g_key_file_get_integer(kf, group, "port", NULL);
    p->user = g_key_file_get_string(kf, group, "user", NULL);
    p->keyfile = g_key_file_get_string(kf, group, "keyfile", NULL);
    p->device = g_key_file_get_string(kf, group, "device", NULL);
    guint b = (guint)g_key_file_get_integer(kf, group, "baud", NULL);
    if (b != 0) {
        p->baud = b;
    }
    guint db = (guint)g_key_file_get_integer(kf, group, "data_bits", NULL);
    if (db == 7 || db == 8) {
        p->data_bits = db;
    }
    gchar *par = g_key_file_get_string(kf, group, "parity", NULL);
    if (par != NULL && (par[0] == 'N' || par[0] == 'E' || par[0] == 'O')) {
        p->parity = par[0];
    }
    g_free(par);
    guint sb = (guint)g_key_file_get_integer(kf, group, "stop_bits", NULL);
    if (sb == 1 || sb == 2) {
        p->stop_bits = sb;
    }
}

/* HostEntry → GKeyFile のグループ */
static void entry_to_keyfile(GKeyFile *kf, const char *group,
                             const ConnParams *p)
{
    g_key_file_set_integer(kf, group, "type", (int)p->type);
    if (p->host != NULL) {
        g_key_file_set_string(kf, group, "host", p->host);
    }
    g_key_file_set_integer(kf, group, "port", (int)p->port);
    if (p->user != NULL) {
        g_key_file_set_string(kf, group, "user", p->user);
    }
    if (p->keyfile != NULL) {
        g_key_file_set_string(kf, group, "keyfile", p->keyfile);
    }
    if (p->device != NULL) {
        g_key_file_set_string(kf, group, "device", p->device);
    }
    g_key_file_set_integer(kf, group, "baud", (int)p->baud);
    g_key_file_set_integer(kf, group, "data_bits", (int)p->data_bits);
    gchar par[2] = {p->parity, '\0'};
    g_key_file_set_string(kf, group, "parity", par);
    g_key_file_set_integer(kf, group, "stop_bits", (int)p->stop_bits);
}

static GKeyFile *hosts_load_keyfile(void)
{
    gchar *path = hosts_path();
    GKeyFile *kf = g_key_file_new();
    g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, NULL);
    g_free(path);
    return kf;
}

static void hosts_store_keyfile(GKeyFile *kf)
{
    gchar *path = hosts_path();
    gchar *dir = g_path_get_dirname(path);
    g_mkdir_with_parents(dir, 0700);
    gchar *data = g_key_file_to_data(kf, NULL, NULL);
    g_file_set_contents(path, data, -1, NULL);
    g_free(data);
    g_free(dir);
    g_free(path);
}

GPtrArray *host_list_load(void)
{
    GPtrArray *arr = g_ptr_array_new_with_free_func(host_entry_free);
    GKeyFile *kf = hosts_load_keyfile();
    gsize n = 0;
    gchar **groups = g_key_file_get_groups(kf, &n);
    for (gsize i = 0; i < n; i++) {
        HostEntry *e = g_new0(HostEntry, 1);
        entry_from_keyfile(kf, groups[i], e);
        g_ptr_array_add(arr, e);
    }
    g_strfreev(groups);
    g_key_file_free(kf);
    return arr;
}

void host_list_add(const char *name, const ConnParams *p)
{
    GKeyFile *kf = hosts_load_keyfile();
    /* 同名は丸ごと上書きする */
    if (g_key_file_has_group(kf, name)) {
        g_key_file_remove_group(kf, name, NULL);
    }
    entry_to_keyfile(kf, name, p);
    hosts_store_keyfile(kf);
    g_key_file_free(kf);
}

void host_list_remove(const char *name)
{
    GKeyFile *kf = hosts_load_keyfile();
    g_key_file_remove_group(kf, name, NULL);
    hosts_store_keyfile(kf);
    g_key_file_free(kf);
}

/* ---- 接続リストダイアログ ------------------------------------------- */

#define RESP_DELETE 1
#define RESP_CONNECT GTK_RESPONSE_OK

/* 一覧を作り直す (削除後の更新用) */
static void fill_host_list(GtkListBox *list)
{
    GList *rows = gtk_container_get_children(GTK_CONTAINER(list));
    for (GList *l = rows; l != NULL; l = l->next) {
        gtk_widget_destroy(l->data);
    }
    g_list_free(rows);

    GPtrArray *arr = host_list_load();
    for (guint i = 0; i < arr->len; i++) {
        HostEntry *e = g_ptr_array_index(arr, i);
        gchar *desc = conn_params_title(&e->params);

        GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        GtkWidget *nl = gtk_label_new(e->name);
        gtk_widget_set_halign(nl, GTK_ALIGN_START);
        GtkWidget *dl = gtk_label_new(desc);
        gtk_widget_set_halign(dl, GTK_ALIGN_START);
        gtk_label_set_ellipsize(GTK_LABEL(dl), PANGO_ELLIPSIZE_END);
        gtk_widget_set_margin_top(hbox, 6);
        gtk_widget_set_margin_bottom(hbox, 6);
        gtk_widget_set_margin_start(hbox, 8);
        gtk_widget_set_margin_end(hbox, 8);
        gtk_box_pack_start(GTK_BOX(hbox), nl, FALSE, FALSE, 0);
        gtk_box_pack_end(GTK_BOX(hbox), dl, FALSE, FALSE, 0);

        /* 行がエントリを所有する (conn_params_copy で複製して渡す) */
        HostEntry *owned = g_new0(HostEntry, 1);
        owned->name = g_strdup(e->name);
        conn_params_init(&owned->params);
        conn_params_copy(&owned->params, &e->params);
        GtkWidget *row = gtk_list_box_row_new();
        g_object_set_data_full(G_OBJECT(row), "entry", owned,
                               host_entry_free);
        gtk_container_add(GTK_CONTAINER(row), hbox);
        gtk_list_box_insert(GTK_LIST_BOX(list), row, -1);
        g_free(desc);
    }
    g_ptr_array_free(arr, TRUE);
    gtk_widget_show_all(GTK_WIDGET(list));
}

/* ダブルクリック (row-activated) = 「接続」と同じ */
static void on_host_row_activated(GtkListBox *box, GtkListBoxRow *row,
                                  gpointer data)
{
    (void)box; (void)row;
    gtk_dialog_response(GTK_DIALOG(data), GTK_RESPONSE_OK);
}

gboolean hostlist_dialog_run(GtkWindow *parent, ConnParams *out)
{
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "接続リスト", parent, GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "_削除", RESP_DELETE,
        "_キャンセル", GTK_RESPONSE_CANCEL,
        "_接続", GTK_RESPONSE_OK, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_OK);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 420, 320);

    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw),
        GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    GtkWidget *list = gtk_list_box_new();
    g_signal_connect(list, "row-activated",
                     G_CALLBACK(on_host_row_activated), dlg);
    gtk_container_add(GTK_CONTAINER(sw), list);
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_container_set_border_width(GTK_CONTAINER(content), 6);
    gtk_box_pack_start(GTK_BOX(content), sw, TRUE, TRUE, 0);

    fill_host_list(GTK_LIST_BOX(list));
    gtk_widget_show_all(dlg);

    gboolean ok = FALSE;
    for (;;) {
        int resp = gtk_dialog_run(GTK_DIALOG(dlg));
        if (resp == RESP_DELETE) {
            GtkListBoxRow *row =
                gtk_list_box_get_selected_row(GTK_LIST_BOX(list));
            if (row != NULL) {
                HostEntry *e =
                    g_object_get_data(G_OBJECT(row), "entry");
                host_list_remove(e->name);
                fill_host_list(GTK_LIST_BOX(list));
            }
            continue;
        }
        if (resp == GTK_RESPONSE_OK) {
            GtkListBoxRow *row =
                gtk_list_box_get_selected_row(GTK_LIST_BOX(list));
            if (row != NULL) {
                HostEntry *e =
                    g_object_get_data(G_OBJECT(row), "entry");
                conn_params_copy(out, &e->params);
                g_free(out->name);
                out->name = g_strdup(e->name);
                ok = TRUE;
            }
        }
        break;
    }
    gtk_widget_destroy(dlg);
    return ok;
}

gchar *host_name_dialog_run(GtkWindow *parent, const char *initial)
{
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "接続リストに保存", parent,
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "_キャンセル", GTK_RESPONSE_CANCEL,
        "_保存", GTK_RESPONSE_OK, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_OK);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 12);
    GtkWidget *l = gtk_label_new("名前:");
    gtk_widget_set_halign(l, GTK_ALIGN_END);
    gtk_grid_attach(GTK_GRID(grid), l, 0, 0, 1, 1);
    GtkWidget *e = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(e), initial != NULL ? initial : "");
    gtk_entry_set_activates_default(GTK_ENTRY(e), TRUE);
    gtk_widget_set_hexpand(e, TRUE);
    gtk_grid_attach(GTK_GRID(grid), e, 1, 0, 1, 1);
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_box_pack_start(GTK_BOX(content), grid, TRUE, TRUE, 0);

    gtk_widget_show_all(dlg);
    gchar *name = NULL;
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        const char *text = gtk_entry_get_text(GTK_ENTRY(e));
        if (*text != '\0') {
            name = g_strdup(text);
        }
    }
    gtk_widget_destroy(dlg);
    return name;
}
