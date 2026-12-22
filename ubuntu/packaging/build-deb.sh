#!/bin/sh
# ubuntu/ 配下のソースをビルドし、dist/ に .deb を作る。
# Ubuntu 上で実行: ./packaging/build-deb.sh
set -eu

cd "$(dirname "$0")/.."
VERSION=$(sed -n "s/.*version : '\([0-9.]*\)'.*/\1/p" meson.build | head -1)
ARCH=amd64
PKG="dist/lilac-term_${VERSION}_${ARCH}.deb"

meson setup build-deb --buildtype=release --prefix=/usr
# ninja 直接呼び出し (meson compile は meson 0.54+ のため、20.04 の 0.53 では使えない)
ninja -C build-deb

ROOT=packaging/root
rm -rf "$ROOT" dist
mkdir -p "$ROOT/usr/bin" "$ROOT/usr/share/applications" \
         "$ROOT/usr/share/icons/hicolor/scalable/apps" dist
cp build-deb/lilac-term "$ROOT/usr/bin/"
cp data/lilac-term.desktop "$ROOT/usr/share/applications/"
cp data/lilac-term.svg \
   "$ROOT/usr/share/icons/hicolor/scalable/apps/"
cp -r packaging/DEBIAN "$ROOT/"
sed -i "s/^Version:.*/Version: ${VERSION}/" "$ROOT/DEBIAN/control"
sed -i "s/^Architecture:.*/Architecture: ${ARCH}/" "$ROOT/DEBIAN/control"
find "$ROOT" -type d -exec chmod 755 {} +
chmod 755 "$ROOT/usr/bin/lilac-term"

dpkg-deb --build "$ROOT" "$PKG"
echo "built: $PKG"
