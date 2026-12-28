#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="${AXERECALL_VERSION:-1.0.0}"
BUILD_DIR="$ROOT_DIR/build-universal"
DIST_DIR="$ROOT_DIR/dist"
STAGE_DIR="$BUILD_DIR/pkg-stage"
CMAKE_BIN="${CMAKE_BIN:-/opt/homebrew/bin/cmake}"

if ! command -v "$CMAKE_BIN" >/dev/null 2>&1; then
    CMAKE_BIN="$(command -v cmake)"
fi

echo "==> Configuring Universal Binary (arm64 + x86_64) Release build..."
"$CMAKE_BIN" -S "$ROOT_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0

echo "==> Building AU, VST3, and Standalone (Universal Binary)..."
"$CMAKE_BIN" --build "$BUILD_DIR" --parallel 8

ARTEFACTS="$BUILD_DIR/AxeRecall_artefacts/Release"
AU_BUNDLE="$ARTEFACTS/AU/AxeRecall.component"
VST3_BUNDLE="$ARTEFACTS/VST3/AxeRecall.vst3"
APP_BUNDLE="$ARTEFACTS/Standalone/AxeRecall.app"

echo "==> Verifying Universal Binary architectures..."
lipo -info "$AU_BUNDLE/Contents/MacOS/AxeRecall"
lipo -info "$VST3_BUNDLE/Contents/MacOS/AxeRecall"
lipo -info "$APP_BUNDLE/Contents/MacOS/AxeRecall"

# Optional Developer ID signing when CODESIGN_APP_IDENTITY is set
if [[ -n "${CODESIGN_APP_IDENTITY:-}" ]]; then
    echo "==> Signing bundles with Developer ID: $CODESIGN_APP_IDENTITY"
    codesign --force --deep --options runtime --timestamp --sign "$CODESIGN_APP_IDENTITY" "$AU_BUNDLE"
    codesign --force --deep --options runtime --timestamp --sign "$CODESIGN_APP_IDENTITY" "$VST3_BUNDLE"
    codesign --force --deep --options runtime --timestamp --sign "$CODESIGN_APP_IDENTITY" "$APP_BUNDLE"
fi

echo "==> Staging component packages..."
rm -rf "$STAGE_DIR"
mkdir -p "$STAGE_DIR/au" "$STAGE_DIR/vst3" "$STAGE_DIR/standalone" "$STAGE_DIR/pkgs" "$DIST_DIR"

cp -R "$AU_BUNDLE" "$STAGE_DIR/au/"
cp -R "$VST3_BUNDLE" "$STAGE_DIR/vst3/"
cp -R "$APP_BUNDLE" "$STAGE_DIR/standalone/"

pkgbuild \
    --root "$STAGE_DIR/au" \
    --identifier "com.axecontrol.axerecall.au" \
    --version "$VERSION" \
    --install-location "/Library/Audio/Plug-Ins/Components" \
    "$STAGE_DIR/pkgs/AxeRecall-AU.pkg"

pkgbuild \
    --root "$STAGE_DIR/vst3" \
    --identifier "com.axecontrol.axerecall.vst3" \
    --version "$VERSION" \
    --install-location "/Library/Audio/Plug-Ins/VST3" \
    "$STAGE_DIR/pkgs/AxeRecall-VST3.pkg"

pkgbuild \
    --root "$STAGE_DIR/standalone" \
    --identifier "com.axecontrol.axerecall.standalone" \
    --version "$VERSION" \
    --install-location "/Applications" \
    "$STAGE_DIR/pkgs/AxeRecall-Standalone.pkg"

FINAL_PKG="$DIST_DIR/AxeRecall-${VERSION}-macOS-Universal.pkg"

echo "==> Building final macOS installer package..."
if [[ -n "${CODESIGN_INSTALLER_IDENTITY:-}" ]]; then
    productbuild \
        --distribution "$ROOT_DIR/Installer/distribution.xml" \
        --resources "$ROOT_DIR/Installer" \
        --package-path "$STAGE_DIR/pkgs" \
        --sign "$CODESIGN_INSTALLER_IDENTITY" \
        "$FINAL_PKG"
else
    productbuild \
        --distribution "$ROOT_DIR/Installer/distribution.xml" \
        --resources "$ROOT_DIR/Installer" \
        --package-path "$STAGE_DIR/pkgs" \
        "$FINAL_PKG"
fi

echo ""
echo "=========================================="
echo "  Installer ready:"
echo "  $FINAL_PKG"
echo "=========================================="
ls -lh "$FINAL_PKG"
