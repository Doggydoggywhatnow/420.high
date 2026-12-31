#!/usr/bin/env bash
# Build a sideloadable Android .apk (arm64).
#
# Needs: JDK 17+, meson, ninja, pkg-config, zip, curl, and an Android SDK with
#   sdkmanager "platforms;android-35" "build-tools;35.0.0" "ndk;27.2.12479018"
# (sdkmanager asks you to accept Google's licenses), then:
#   ANDROID_HOME=/path/to/sdk ./packaging/build-apk.sh
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
: "${ANDROID_HOME:?set ANDROID_HOME to your Android SDK}"
NDK="$ANDROID_HOME/ndk/27.2.12479018"
BT="$ANDROID_HOME/build-tools/35.0.0"
JAR="$ANDROID_HOME/platforms/android-35/android.jar"
TC="$NDK/toolchains/llvm/prebuilt/$(uname -s | tr '[:upper:]' '[:lower:]')-x86_64/bin"
API=28   # Android 9: first release with iconv, which GLib needs
GLIB=2.80.5
VERSION="$(sed -n 's/^project(high420 VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
IFS=. read -r MA MI PA <<< "$VERSION"
CODE=$((MA * 10000 + MI * 100 + PA))

B="$ROOT/build-apk"
PREFIX="$B/glib-prefix"
mkdir -p "$B" "$ROOT/dist"

# 1. GLib for Android (static, built once)
if [ ! -f "$PREFIX/lib/libglib-2.0.a" ]; then
    curl -fL -o "$B/glib.tar.xz" "https://download.gnome.org/sources/glib/${GLIB%.*}/glib-$GLIB.tar.xz"
    tar -xf "$B/glib.tar.xz" -C "$B"
    cat > "$B/android.cross" <<CROSS
[binaries]
c = '$TC/aarch64-linux-android$API-clang'
cpp = '$TC/aarch64-linux-android$API-clang++'
ar = '$TC/llvm-ar'
strip = '$TC/llvm-strip'
pkg-config = 'pkg-config'
[host_machine]
system = 'android'
cpu_family = 'aarch64'
cpu = 'aarch64'
endian = 'little'
CROSS
    PKG_CONFIG_LIBDIR="$PREFIX/lib/pkgconfig" meson setup "$B/glib-build" "$B/glib-$GLIB" \
        --cross-file "$B/android.cross" --prefix "$PREFIX" --libdir lib \
        --default-library static --buildtype release -Dtests=false
    meson install -C "$B/glib-build"
fi

# 2. Native library: the desktop model.c plus the JNI bridge
rm -rf "$B/pkg" "$B/classes" "$B/dex"
mkdir -p "$B/pkg/lib/arm64-v8a" "$B/classes" "$B/dex"
# shellcheck disable=SC2046
"$TC/aarch64-linux-android$API-clang" -shared -fPIC -O2 -Wall -I"$ROOT/src" \
    "$ROOT/android/jni/bridge.c" "$ROOT/src/model.c" \
    $(PKG_CONFIG_LIBDIR="$PREFIX/lib/pkgconfig" pkg-config --static --cflags --libs glib-2.0) \
    -Wl,-z,max-page-size=16384 -o "$B/pkg/lib/arm64-v8a/libhigh420.so"
"$TC/llvm-strip" "$B/pkg/lib/arm64-v8a/libhigh420.so"

# 3. Java, resources, packaging, signing
javac -source 8 -target 8 -cp "$JAR" -d "$B/classes" \
    "$ROOT"/android/java/io/github/doggydoggywhatnow/high420/*.java
"$BT/d8" --release --min-api $API --lib "$JAR" --output "$B/dex" $(find "$B/classes" -name '*.class')
"$BT/aapt2" compile --dir "$ROOT/android/res" -o "$B/res.zip"
"$BT/aapt2" link -I "$JAR" --manifest "$ROOT/android/AndroidManifest.xml" \
    --min-sdk-version $API --target-sdk-version 34 \
    --version-code "$CODE" --version-name "$VERSION" -o "$B/unsigned.apk" "$B/res.zip"
(cd "$B/dex" && zip -q "$B/unsigned.apk" classes.dex)
(cd "$B/pkg" && zip -qr "$B/unsigned.apk" lib)
"$BT/zipalign" -f 4 "$B/unsigned.apk" "$B/aligned.apk"

# Keep this key: Android only installs an update signed with the same one.
KEY="${KEYSTORE:-$HOME/.android/420high.keystore}"
if [ ! -f "$KEY" ]; then
    mkdir -p "$(dirname "$KEY")"
    keytool -genkeypair -keystore "$KEY" -storepass android -keypass android -alias key \
        -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=420.high"
fi
OUT="$ROOT/dist/420high_${VERSION}_arm64.apk"
"$BT/apksigner" sign --ks "$KEY" --ks-pass pass:android --key-pass pass:android --out "$OUT" "$B/aligned.apk"
echo "Built $OUT"
