#!/bin/bash
# Creates a basic macOS app bundle for ion.
# Usage: scripts/make_app.sh [binary]    (default: ./Release/ion)
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BINARY="${1:-$ROOT/Release/ion}"
ICON="$ROOT/docs/ion_512x512.png"
HEADER="$ROOT/src/common.hpp"
APP="$ROOT/Release/ion.app"

for f in "$BINARY" "$ICON" "$HEADER"; do
    [[ -f "$f" ]] || { echo "error: $f not found" >&2; exit 1; }
done

# Value of a #define or constant in common.hpp, quoted or not
header_value() {
    sed -nE '/^[[:space:]]*\/\//!s/.*[[:space:]*]'"$1"'(\[[0-9]*\])?[[:space:]]*[={]?[[:space:]]*"?([0-9A-Za-z._-]+).*/\2/p' "$HEADER" | head -n 1
}

YEAR="$(header_value APP_YEAR)"
DATE="$(header_value APP_DATE)"
[[ -n "$YEAR" && -n "$DATE" ]] || { echo "error: no APP_YEAR/APP_DATE in $HEADER" >&2; exit 1; }
VERSION="$YEAR.$DATE"

rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
cp "$BINARY" "$APP/Contents/MacOS/ion"
chmod +x "$APP/Contents/MacOS/ion"

# Icon
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
mkdir "$TMP/ion.iconset"
for size in 16 32 128 256 512; do
    sips -z $size $size "$ICON" --out "$TMP/ion.iconset/icon_${size}x${size}.png" >/dev/null
    if (( size < 512 )); then
        double=$((size * 2))
        sips -z $double $double "$ICON" --out "$TMP/ion.iconset/icon_${size}x${size}@2x.png" >/dev/null
    fi
done
iconutil -c icns "$TMP/ion.iconset" -o "$APP/Contents/Resources/ion.icns"

cat > "$APP/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>ion</string>
    <key>CFBundleExecutable</key><string>ion</string>
    <key>CFBundleIdentifier</key><string>com.elmerucr.ion</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleIconFile</key><string>ion</string>
    <key>CFBundleShortVersionString</key><string>$VERSION</string>
    <key>CFBundleVersion</key><string>$VERSION</string>
    <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST

# Ad-hoc signature, enough for running on your own Mac
codesign --force --sign - "$APP"
touch "$APP"    # make Finder notice the changes

echo "Created $APP (version $VERSION)"
