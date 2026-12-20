#!/bin/bash
# Builds release/Realscript.apk.
# Needs: JDK 17, Android SDK (platform 34, build-tools 34.0.0) and zig (to build the wasm engine).
set -e
ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT"
ANDROID_HOME="${ANDROID_HOME:-/tmp/android/sdk}"
JAVA_HOME="${JAVA_HOME:-/tmp/android/jdk-17.0.9+9}"
export JAVA_HOME
export PATH="$JAVA_HOME/bin:$PATH"
BT="$ANDROID_HOME/build-tools/34.0.0"
PLAT="$ANDROID_HOME/platforms/android-34/android.jar"
ZIG="${ZIG:-/tmp/zig/zig-linux-x86_64-0.13.0/zig}"
OUT="$ROOT/build/android"
rm -rf "$OUT"
mkdir -p "$OUT/classes" "$OUT/dex" "$OUT/assets"

echo "== 1. engine -> wasm"
"$ZIG" cc -target wasm32-freestanding -O2 -nostdlib -DRS_WASM -Wl,--no-entry \
  -Wl,--export=rs_run -Wl,--export=rs_out_ptr -Wl,--export=rs_out_len -Wl,--export=rs_out_reset \
  -Wl,--export=rs_alloc -Wl,--export-memory -o "$OUT/realscript.wasm" src/realscript.c src/wasm_shim.c

echo "== 2. page with the engine inside"
TPL="src/android/assets/index.html.template"
MARKER='const WASM_B64="__WASM_BASE64__";'
N=$(grep -n -F "$MARKER" "$TPL" | head -1 | cut -d: -f1)
[ -n "$N" ] || { echo "marker not found in $TPL"; exit 1; }
head -n $((N - 1)) "$TPL" > "$OUT/assets/index.html"
printf 'const WASM_B64="' >> "$OUT/assets/index.html"
base64 -w0 "$OUT/realscript.wasm" >> "$OUT/assets/index.html"
printf '";\n' >> "$OUT/assets/index.html"
tail -n +$((N + 1)) "$TPL" >> "$OUT/assets/index.html"

echo "== 3. manifest and assets"
"$BT/aapt2" link -o "$OUT/base.apk" -I "$PLAT" --manifest src/android/AndroidManifest.xml \
  -A "$OUT/assets" --min-sdk-version 24 --target-sdk-version 34 --version-code 1 --version-name 1.0.0

echo "== 4. java -> dex"
"$JAVA_HOME/bin/javac" -source 8 -target 8 -bootclasspath "$PLAT" -d "$OUT/classes" src/android/MainActivity.java 2>&1 | grep -v "warning" || true
"$BT/d8" --lib "$PLAT" --min-api 24 --output "$OUT/dex" $(find "$OUT/classes" -name '*.class')

echo "== 5. put dex into the apk"
cp "$OUT/base.apk" "$OUT/unsigned.apk"
(cd "$OUT/dex" && zip -q "$OUT/unsigned.apk" classes.dex)

echo "== 6. align and sign"
"$BT/zipalign" -f 4 "$OUT/unsigned.apk" "$OUT/aligned.apk"
KS="$ROOT/build/debug.keystore"
if [ ! -f "$KS" ]; then
  "$JAVA_HOME/bin/keytool" -genkeypair -keystore "$KS" -storepass android -keypass android \
    -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 \
    -dname "CN=RealScript,O=RealScript,C=US" > /dev/null 2>&1
fi
mkdir -p "$ROOT/release"
"$BT/apksigner" sign --ks "$KS" --ks-pass pass:android --key-pass pass:android \
  --out "$ROOT/release/Realscript.apk" "$OUT/aligned.apk"
"$BT/apksigner" verify --verbose "$ROOT/release/Realscript.apk" | head -4
ls -la "$ROOT/release/Realscript.apk"
