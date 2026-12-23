#!/usr/bin/env bash
# TAPECRAFT — Linux per-user install from a finished build (does not build anything).
#   Packaging/linux/install.sh [path/to/Tapecraft_artefacts/Release]
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
ART="${1:-$ROOT/build-linux/Tapecraft_artefacts/Release}"

if [ ! -d "$ART/VST3/TAPECRAFT.vst3" ]; then
    echo "Build artefacts not found in: $ART" >&2
    echo "Build first (see Documentation/BUILD.md) or pass the artefacts folder as an argument." >&2
    exit 1
fi

mkdir -p "$HOME/.vst3" "$HOME/.local/bin"
cp -R "$ART/VST3/TAPECRAFT.vst3" "$HOME/.vst3/"
echo "VST3 installed to $HOME/.vst3/TAPECRAFT.vst3"

if [ -f "$ART/Standalone/TAPECRAFT" ]; then
    install -m 755 "$ART/Standalone/TAPECRAFT" "$HOME/.local/bin/tapecraft"
    echo "Standalone installed to $HOME/.local/bin/tapecraft"
fi
echo "Rescan plugins in your DAW."
