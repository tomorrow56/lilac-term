# Lilac Term

**Lilac Term は Ubuntu 向けの端末アプリです。** シリアル通信・SSH・Telnet・ローカルシェルが Ubuntu で使え、複数接続をタブで切り替えられます。GTK + VTE で新規に実装しています。

> Tera Term の使い勝手を参考にした**非公式の再実装**です。
> TeraTerm Project の製品ではありません。
> (旧名: Tera Term Ubuntu。元は [teraterm-mac/teraterm-mac](https://github.com/teraterm-mac/teraterm-mac) の fork でした)
>
> 不具合・要望は **[このリポジトリの Issues](https://github.com/tomorrow56/lilac-term/issues)** へお願いします。

- ダウンロード: **[Releases](https://github.com/tomorrow56/lilac-term/releases)** から `lilac-term_<版>_amd64.deb` を取得
- ソース: [`ubuntu/`](ubuntu/) (C / GTK3 / VTE)
- 対応: Ubuntu 22.04 / 24.04 (amd64、提供する .deb はこれら向け。20.04 はソースからビルド)

## インストール

```sh
sudo apt install ./lilac-term_<版>_amd64.deb
```

アプリメニューから「Lilac Term」で起動できます。

## できること

| 機能 | 内容 |
|---|---|
| 接続 | シリアルポート / SSH (システムの `ssh` を使用、ユーザー名・ポート・秘密鍵指定) / Telnet / ローカルシェル。複数接続はタブで切り替え |
| 端末 | VTE による VT100/xterm 互換 (256 色・TrueColor、スクロールバック 10000 行、縦スクロールバー) |
| メニュー | Tera Term 風メニューバー (ファイル/編集/設定/コントロール/ヘルプ) |
| ログ | 受信データをファイルに保存 (全接続種別、タブごと) |
| シリアル | ボーレート・データ長・パリティ・ストップビット、切断時の自動再接続、Break 送信 |
| 接続リスト | 接続先を名前付きで保存・呼び出し (`~/.config/lilac-term/hosts.ini`、ttpmenu 相当) |
| 設定 | 前回の接続先・フォントを `~/.config/lilac-term/config.ini` に保存 (旧 `~/.config/tera-term-ubuntu/` から自動移行) |

まだないもの: TTL マクロ、X/Y/ZMODEM などのファイル転送、文字コード変換 (現在 UTF-8 固定)。

詳しくは [ubuntu/README.md](ubuntu/README.md) を見てください。

## ビルド

```sh
sudo apt install build-essential meson ninja-build libgtk-3-dev libvte-2.91-dev
cd ubuntu
meson setup build && ninja -C build
./build/lilac-term
./packaging/build-deb.sh   # dist/ に .deb を作る
```

※ Ubuntu 20.04 でもビルド・実行できます (meson 0.53 では `meson compile` が無いので `ninja -C` を使う)。

`ubuntu/**` への push で GitHub Actions が .deb をビルドします。

## このリポジトリについて

- **`ubuntu/`** — Lilac Term (このプロジェクト)
- **`macos/`** — fork 元の Tera Term Mac (Swift / AppKit。MIT License)。このプロジェクトのコードではありません
- それ以外 — 元の Tera Term (Windows 版) のソース。元のライセンス ([LICENSE.md](LICENSE.md), BSD 3-Clause) のまま
  - 元の README は [README.teraterm.md](README.teraterm.md) にあります
