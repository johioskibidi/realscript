#!/bin/sh
# RealScript installer for Linux and macOS.
# It copies the 'realscript' program to ~/.local/bin and adds that folder to PATH.
set -e
DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$HOME/.realscript"
BIN="$HOME/.local/bin"
mkdir -p "$BIN" "$ROOT/examples" "$ROOT/extensions"
if [ ! -f "$DIR/realscript" ]; then
  echo "I can not find 'realscript' next to this script."
  exit 1
fi
cp "$DIR/realscript" "$BIN/realscript"
chmod +x "$BIN/realscript"
if [ -f "$DIR/compiler/RealScriptAgent-linux" ]; then
  cp "$DIR/compiler/RealScriptAgent-linux" "$BIN/RealScriptAgent"
  chmod +x "$BIN/RealScriptAgent"
fi
if [ -d "$DIR/compiler" ]; then
  mkdir -p "$BIN/compiler"
  cp -r "$DIR/compiler/." "$BIN/compiler/"
  mkdir -p "$ROOT/compiler"
  cp -r "$DIR/compiler/." "$ROOT/compiler/"
fi
if [ -d "$DIR/engine" ]; then
  mkdir -p "$BIN/engine"
  cp -r "$DIR/engine/." "$BIN/engine/"
  mkdir -p "$ROOT/engine"
  cp -r "$DIR/engine/." "$ROOT/engine/"
fi
[ -f "$DIR/RealScript-Guide.md" ] && cp "$DIR/RealScript-Guide.md" "$ROOT/"
[ -f "$DIR/README.md" ] && cp "$DIR/README.md" "$ROOT/"
[ -f "$DIR/README.md" ] || true
cp -r "$DIR/examples/." "$ROOT/examples/" 2>/dev/null || true
cp -r "$DIR/extensions/." "$ROOT/extensions/" 2>/dev/null || true
LINE='export PATH="$HOME/.local/bin:$PATH"'
for RC in "$HOME/.bashrc" "$HOME/.zshrc" "$HOME/.profile"; do
  if [ -f "$RC" ] && ! grep -q '.local/bin' "$RC" 2>/dev/null; then
    echo "$LINE" >> "$RC"
  fi
done
echo "Installed RealScript to $BIN/realscript"
echo "Open a new terminal, then type: realscript help"
