#!/bin/bash
# Regenerate ModularSynth.icns from your image
# Usage: ./make_icon.sh [path/to/your_icon.png]
# Default: uses icon_source.png in this directory

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
INPUT="${1:-$SCRIPT_DIR/icon_source.png}"
ICONSET="$SCRIPT_DIR/ModularSynth.iconset"

if [[ ! -f "$INPUT" ]]; then
    echo "Error: Input image not found: $INPUT"
    echo "Usage: $0 [path/to/icon.png]"
    echo "Place your 1024x1024 PNG as icon_source.png and run without args, or pass path."
    exit 1
fi

mkdir -p "$ICONSET"
sips -z 16 16 "$INPUT" --out "$ICONSET/icon_16x16.png"
sips -z 32 32 "$INPUT" --out "$ICONSET/icon_16x16@2x.png"
sips -z 32 32 "$INPUT" --out "$ICONSET/icon_32x32.png"
sips -z 64 64 "$INPUT" --out "$ICONSET/icon_32x32@2x.png"
sips -z 128 128 "$INPUT" --out "$ICONSET/icon_128x128.png"
sips -z 256 256 "$INPUT" --out "$ICONSET/icon_128x128@2x.png"
sips -z 256 256 "$INPUT" --out "$ICONSET/icon_256x256.png"
sips -z 512 512 "$INPUT" --out "$ICONSET/icon_256x256@2x.png"
sips -z 512 512 "$INPUT" --out "$ICONSET/icon_512x512.png"
sips -z 1024 1024 "$INPUT" --out "$ICONSET/icon_512x512@2x.png"

iconutil -c icns "$ICONSET" -o "$SCRIPT_DIR/ModularSynth.icns"
rm -rf "$ICONSET"
echo "Done: ModularSynth.icns created"
