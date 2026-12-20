#include "session.h"

#include <glib/gstdio.h> /* g_rename */

static gchar *config_path(void)
{
    return g_build_filename(g_get_user_config_dir(),
                            "lilac-term", "config.ini", NULL);
}

/* 旧名 (tera-term-ubuntu) の設定があれば新パスへ移す。
   初回アクセス時に一度だけ呼ぶ。 */
static void config_migrate(void)
{
    gchar *old_dir = g_build_filename(g_get_user_config_dir(),
                                      "tera-term-ubuntu", NULL);
    gchar *old_path = g_build_filename(old_dir, "config.ini", NULL);
    gchar *new_path = config_path();
    if (g_file_test(old_path, G_FILE_TEST_EXISTS) &&
        !g_file_test(new_path, G_FILE_TEST_EXISTS)) {
        gchar *dir = g_path_get_dirname(new_path);
        g_mkdir_with_parents(dir, 0700);
        g_rename(old_path, new_path);
        g_free(dir);
    }
    g_free(new_path);
    g_free(old_path);
    g_free(old_dir);
}

void conn_params_init(ConnParams *p)
{
    memset(p, 0, sizeof(*p));
    p->type = CONN_SSH;
    p->port = 22;
    p->baud = 115200;
    p->data_bits = 8;
    p->parity = 'N';
    p->stop_bits = 1;
}

void conn_params_copy(ConnParams *dst, const ConnParams *src)
{
    conn_params_clear(dst);
    *dst = *src;
    dst->host = g_strdup(src->host);
    dst->user = g_strdup(src->user);
    dst->keyfile = g_strdup(src->keyfile);
    dst->device = g_strdup(src->device);
    dst->name = g_strdup(src->name);
}

void conn_params_clear(ConnParams *p)
{
    g_free(p->host);
    g_free(p->user);
    g_free(p->keyfile);
    g_free(p->device);
    g_free(p->name);
    p->host = p->user = p->keyfile = p->device = p->name = NULL;
}

void config_load_last(ConnParams *p)
{
    config_migrate();
    gchar *path = config_path();
    GKeyFile *kf = g_key_file_new();
    if (g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, NULL)) {
        p->type = (ConnType)g_key_file_get_integer(kf, "last", "type", NULL);
        g_free(p->host);
        p->host = g_key_file_get_string(kf, "last", "host", NULL);
        p->port = (guint16)g_key_file_get_integer(kf, "last", "port", NULL);
        g_free(p->user);
        p->user = g_key_file_get_string(kf, "last", "user", NULL);
        g_free(p->device);
        p->device = g_key_file_get_string(kf, "last", "device", NULL);
        guint b = (guint)g_key_file_get_integer(kf, "last", "baud", NULL);
        if (b != 0) {
            p->baud = b;
        }
        if (p->port == 0) {
            p->port = 22;
        }
    }
    g_key_file_free(kf);
    g_free(path);
}

gchar *config_load_font(void)
{
    config_migrate();
    gchar *path = config_path();
    GKeyFile *kf = g_key_file_new();
    gchar *font = NULL;
    if (g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, NULL)) {
        font = g_key_file_get_string(kf, "ui", "font", NULL);
    }
    g_key_file_free(kf);
    g_free(path);
    return font;
}

void config_save_font(const char *font)
{
    gchar *path = config_path();
    GKeyFile *kf = g_key_file_new();
    g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, NULL);
    g_key_file_set_string(kf, "ui", "font", font);
    gchar *dir = g_path_get_dirname(path);
    g_mkdir_with_parents(dir, 0700);
    gchar *data = g_key_file_to_data(kf, NULL, NULL);
    g_file_set_contents(path, data, -1, NULL);
    g_free(data);
    g_free(dir);
    g_free(path);
    g_key_file_free(kf);
}

void config_save_last(const ConnParams *p)
{
    /* 既存の設定 (フォント等) を消さないよう、まず読み込んでから更新する */
    gchar *path = config_path();
    GKeyFile *kf = g_key_file_new();
    g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, NULL);
    g_key_file_set_integer(kf, "last", "type", (int)p->type);
    if (p->host != NULL) {
        g_key_file_set_string(kf, "last", "host", p->host);
    }
    g_key_file_set_integer(kf, "last", "port", (int)p->port);
    if (p->user != NULL) {
        g_key_file_set_string(kf, "last", "user", p->user);
    }
    if (p->device != NULL) {
        g_key_file_set_string(kf, "last", "device", p->device);
    }
    g_key_file_set_integer(kf, "last", "baud", (int)p->baud);

    gchar *dir = g_path_get_dirname(path);
    g_mkdir_with_parents(dir, 0700);
    gchar *data = g_key_file_to_data(kf, NULL, NULL);
    g_file_set_contents(path, data, -1, NULL);
    g_free(data);
    g_free(dir);
    g_free(path);
    g_key_file_free(kf);
}
