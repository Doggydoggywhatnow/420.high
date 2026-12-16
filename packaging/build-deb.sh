#!/usr/bin/env bash
# Build a Debian/Ubuntu package (.deb) for 420.high.
#
#   ./packaging/build-deb.sh            -> dist/420high_<version>_<arch>.deb
#
# Build requirements (Debian 12+/Ubuntu 22.04+):
#   sudo apt install build-essential cmake pkg-config libgtk-4-dev dpkg-dev
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build-deb"
STAGE="$BUILD/stage"
DIST="$ROOT/dist"

PKG=420high
VERSION="$(sed -n 's/^project(high420 VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
ARCH="$(dpkg --print-architecture)"

rm -rf "$BUILD"
mkdir -p "$STAGE" "$DIST"

cmake -S "$ROOT" -B "$BUILD/cmake" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$BUILD/cmake" --parallel
DESTDIR="$STAGE" cmake --install "$BUILD/cmake"
strip --strip-unneeded "$STAGE/usr/bin/420high"

install -Dm644 "$ROOT/LICENSE" "$STAGE/usr/share/doc/$PKG/copyright"

# Work out library dependencies from the binary when dpkg-shlibdeps is available.
DEPENDS="libgtk-4-1 (>= 4.6), libc6"
if command -v dpkg-shlibdeps >/dev/null 2>&1; then
    tmp="$(mktemp -d)"
    mkdir -p "$tmp/debian"
    printf 'Source: %s\n\nPackage: %s\nArchitecture: any\n' "$PKG" "$PKG" > "$tmp/debian/control"
    if (cd "$tmp" && dpkg-shlibdeps -O "$STAGE/usr/bin/420high" > shlibs.out 2>/dev/null); then
        computed="$(sed -n 's/^shlibs:Depends=//p' "$tmp/shlibs.out")"
        [ -n "$computed" ] && DEPENDS="$computed"
    fi
    rm -rf "$tmp"
fi

INSTALLED_SIZE="$(du -sk "$STAGE/usr" | cut -f1)"
mkdir -p "$STAGE/DEBIAN"
cat > "$STAGE/DEBIAN/control" <<CONTROL
Package: $PKG
Version: $VERSION
Section: utils
Priority: optional
Architecture: $ARCH
Installed-Size: $INSTALLED_SIZE
Depends: $DEPENDS
Recommends: adwaita-icon-theme
Maintainer: 420.high maintainers <maintainers@420high.invalid>
Homepage: https://github.com/doggydoggywhatnow/420.high
Description: simple, neutral tracker for smoking challenges
 Create challenges for pipe or bong bowls (weed or tobacco), joints or
 cigarettes, set a goal and keep count for everyone taking part.
 Includes black, white and dark green themes. Runs on X11 and Wayland.
CONTROL

find "$STAGE" -type d -exec chmod 755 {} +
OUT="$DIST/${PKG}_${VERSION}_${ARCH}.deb"
dpkg-deb --root-owner-group --build "$STAGE" "$OUT"
echo
echo "Built $OUT"
echo "Install with:  sudo apt install $OUT"
