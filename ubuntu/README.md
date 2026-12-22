# Lilac Term

Tera Term の主要な使い方を Ubuntu 向けに作り直した端末アプリです。
Windows 版のソースを移植したものではなく、GTK + VTE で新規に実装しています。
(旧名: Tera Term Ubuntu)

> Tera Term の使い勝手を参考にした非公式の再実装です。
> TeraTerm Project の製品ではありません。

## できること (v0.2)

| 機能 | 内容 |
|---|---|
| 接続 | SSH (システムの `ssh` を使用、ユーザー名・ポート・秘密鍵指定) / Telnet (最小限の IAC ネゴシエーション) / ローカルシェル / シリアルポート (`/dev/ttyUSB*` 等、ボーレート・データ長・パリティ・ストップビット)。複数接続はタブで切り替え |
| 端末 | VTE による VT100/xterm 互換 (256 色、代替画面、スクロールバック 10000 行、縦スクロールバー) |
| 操作 | Tera Term 風メニューバー (ファイル/編集/設定/コントロール/ヘルプ)、Ctrl+Shift+C/V でコピー/貼り付け、マウス自動非表示 |
| ログ | 「ログ記録」で受信データをファイルに保存 (全接続種別、タブごとに設定) |
| シリアル | 切断時の自動再接続、Break 送信 (コントロールメニュー) |
| 接続リスト | 接続先を名前付きで `~/.config/lilac-term/hosts.ini` に保存・呼び出し (ttpmenu 相当) |
| 設定 | 前回使った接続先とフォントを `~/.config/lilac-term/config.ini` に保存 (旧 `~/.config/tera-term-ubuntu/` から自動移行) |

まだないもの: TTL マクロ、X/Y/ZMODEM などのファイル転送、
文字コード変換 (現在 UTF-8 固定)。

## ビルド (Ubuntu 20.04 / 22.04 / 24.04)

```sh
sudo apt install build-essential meson ninja-build libgtk-3-dev libvte-2.91-dev
cd ubuntu
meson setup build
ninja -C build
./build/lilac-term
```

Ubuntu 22.04 以降なら `ninja -C build` の代わりに `meson compile -C build` でもよい
(20.04 の meson 0.53 には `meson compile` が無い)。

インストールする場合:

```sh
sudo meson install -C build   # /usr/local/bin と .desktop を配置
```

## 構成

```
ubuntu/
  meson.build
  src/
    main.c            アプリ本体・ウインドウ・タブ・接続の振り分け
    connect_dialog.c  「新しい接続」ダイアログ (SSH/Telnet/ローカル/シリアル)
    fd_session.c      fd ↔ VTE のブリッジ + Telnet 最小ネゴシエーション
    hostlist.c        接続リスト (hosts.ini の読み書き + ダイアログ)
    serial.c          シリアルポート (termios)
    tcp.c             TCP 接続
    config.c          前回設定の保存/読み込み (旧名からの移行あり)
    session.h         共通型 (ConnParams など)
  data/lilac-term.desktop
```

## 設計メモ

- すべての接続が `FdSession` (fd ↔ VTE のブリッジ) です。
  キー入力 → fd 書き込み、fd 受信 → `vte_terminal_feed`。
- SSH / ローカルシェルは自前の `VtePty` にコマンドを spawn し、その pty
  マスターを fd セッションにするので、パスワード入力・ホスト鍵確認などが
  そのまま使え、受信ログも他の接続と同じ仕組みで取れます。
- Telnet はソケット fd、シリアルは termios 設定したデバイス fd。
- 各接続は GtkNotebook のタブで管理し、接続状態はタブごとの `Session` が持つ。
- シリアル受信はノンブロッキング fd + `g_io_add_watch` で、
  スレッドは使っていません。
