#!/usr/bin/env bash
# TAPECRAFT — macOS release script: Universal build -> codesign -> .pkg installer -> notarize -> staple.
# NOT executed yet. Run on a Mac with Xcode 15+, CMake >= 3.22 and the JUCE submodule checked out.
#
# Required environment:
#   DEV_ID_APP      "Developer ID Application: Your Name (TEAMID)"
#   DEV_ID_INSTALL  "Developer ID Installer: Your Name (TEAMID)"
#   NOTARY_PROFILE  keychain profile created with: xcrun notarytool store-credentials <profile> ...
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="$ROOT/build-macos"
VERSION="$(sed -n 's/^project (TAPECRAFT VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
OUT="$ROOT/dist/macos"
: "${DEV_ID_APP:?set DEV_ID_APP}"
: "${DEV_ID_INSTALL:?set DEV_ID_INSTALL}"
: "${NOTARY_PROFILE:?set NOTARY_PROFILE}"

cmake -S "$ROOT" -B "$BUILD" -G Xcode \
      -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=10.13 \
      -DTAPECRAFT_JUCE_DIR="$ROOT/External/JUCE" -DTAPECRAFT_BUILD_TESTS=ON
cmake --build "$BUILD" --config Release --target Tapecraft_VST3 Tapecraft_AU Tapecraft_Standalone TapecraftTests

"$BUILD/TapecraftTests_artefacts/Release/TapecraftTests"

ART="$BUILD/Tapecraft_artefacts/Release"
VST3="$ART/VST3/TAPECRAFT.vst3"
AU="$ART/AU/TAPECRAFT.component"
APP="$ART/Standalone/TAPECRAFT.app"

for bundle in "$VST3" "$AU" "$APP"; do
    codesign --force --deep --timestamp --options runtime --sign "$DEV_ID_APP" "$bundle"
    codesign --verify --strict --verbose=2 "$bundle"
done

rm -rf "$OUT" && mkdir -p "$OUT/pkgroot"
pkgbuild --root "$(dirname "$VST3")" --identifier com.magnetoaudio.tapecraft.vst3 --version "$VERSION" \
         --install-location "/Library/Audio/Plug-Ins/VST3" "$OUT/pkgroot/vst3.pkg"
pkgbuild --root "$(dirname "$AU")" --identifier com.magnetoaudio.tapecraft.au --version "$VERSION" \
         --install-location "/Library/Audio/Plug-Ins/Components" "$OUT/pkgroot/au.pkg"
pkgbuild --root "$(dirname "$APP")" --identifier com.magnetoaudio.tapecraft.app --version "$VERSION" \
         --install-location "/Applications" "$OUT/pkgroot/app.pkg"

productbuild --synthesize --package "$OUT/pkgroot/vst3.pkg" --package "$OUT/pkgroot/au.pkg" \
             --package "$OUT/pkgroot/app.pkg" "$OUT/distribution.xml"
productbuild --distribution "$OUT/distribution.xml" --package-path "$OUT/pkgroot" \
             --sign "$DEV_ID_INSTALL" "$OUT/TAPECRAFT-$VERSION-macOS.pkg"

xcrun notarytool submit "$OUT/TAPECRAFT-$VERSION-macOS.pkg" --keychain-profile "$NOTARY_PROFILE" --wait
xcrun stapler staple "$OUT/TAPECRAFT-$VERSION-macOS.pkg"

# AU validation (after installing the package)
echo "Install the package, then run:  auval -v aumf Tpcf Mgnt"
echo "Done: $OUT/TAPECRAFT-$VERSION-macOS.pkg"
