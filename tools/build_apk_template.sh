#!/bin/bash
# Builds release/compiler/apk/AndroidManifest.xml and classes.dex (the APK
# template used by 'realscript compile'). Needs the Android SDK + JDK.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
SDK="${ANDROID_HOME:-$HOME/AppData/Local/Android/Sdk}"
BT="$SDK/build-tools/34.0.0"
PLAT="$SDK/platforms/android-35/android.jar"
OUT="$ROOT/build/apktpl"
rm -rf "$OUT"; mkdir -p "$OUT/classes" "$OUT/dex" "$OUT/res" "$ROOT/release/compiler/apk"
"$BT/aapt2.exe" link -o "$OUT/base.apk" -I "$PLAT" --manifest src/android/app/AndroidManifest.xml \
  --min-sdk-version 24 --target-sdk-version 29 --version-code 1 --version-name 1.0.0
javac -source 8 -target 8 -bootclasspath "$PLAT" -d "$OUT/classes" src/android/app/AppActivity.java 2>&1 | grep -v "warning" || true
"$BT/d8.bat" --lib "$PLAT" --min-api 24 --output "$OUT/dex" $(find "$OUT/classes" -name '*.class')
cd "$OUT" && rm -rf x && mkdir x && cd x && unzip -q ../base.apk && ls -R .
cp AndroidManifest.xml "$ROOT/release/compiler/apk/AndroidManifest.xml"
cp ../dex/classes.dex "$ROOT/release/compiler/apk/classes.dex"
ls -la "$ROOT/release/compiler/apk"
