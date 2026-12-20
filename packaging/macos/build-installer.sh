#!/bin/bash
# Stage ad-hoc signed Cash bundles and build the universal macOS installer.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD_DIR="${1:-$ROOT/build}"
OUT_DIR="${2:-$ROOT/dist}"
STAGE="$OUT_DIR/stage"
PKG_DIR="$OUT_DIR/pkgs"
ZIP_ROOT="$OUT_DIR/Cash-VST-Suite-macOS-Universal"
README="$ROOT/packaging/macos/README-MAC-INSTALL.txt"

rm -rf "$STAGE" "$PKG_DIR" "$ZIP_ROOT"
mkdir -p "$STAGE/vst3" "$STAGE/au" "$STAGE/apps" "$PKG_DIR" \
         "$ZIP_ROOT/Plugins/VST3" "$ZIP_ROOT/Plugins/Components" "$OUT_DIR"

sign_bundle() {
    codesign --force --deep --sign - "$1" >&2
}

collect() {
    local pattern="$1"
    local dest="$2"
    local count=0
    local bundle
    while IFS= read -r bundle; do
        [[ -n "$bundle" ]] || continue
        sign_bundle "$bundle"
        ditto "$bundle" "$dest/$(basename "$bundle")"
        count=$((count + 1))
    done < <(find "$BUILD_DIR" -path "*_artefacts/Release/*" -name "$pattern" -type d | sort)
    printf '%s\n' "$count"
}

vst3_count="$(collect "*.vst3" "$STAGE/vst3")"
au_count="$(collect "*.component" "$STAGE/au")"
app_count="$(collect "*.app" "$STAGE/apps")"

if [[ "$vst3_count" -ne 15 || "$au_count" -ne 15 || "$app_count" -ne 15 ]]; then
    echo "Expected 15 VST3, 15 AU, and 15 Standalone bundles." >&2
    echo "Found VST3=$vst3_count AU=$au_count APP=$app_count" >&2
    exit 1
fi

sample="$(find "$STAGE/vst3" -name "*.vst3" -type d | head -n 1)"
binary="$(find "$sample/Contents/MacOS" -type f | head -n 1)"
lipo -info "$binary"
lipo -info "$binary" | grep -q "arm64"
lipo -info "$binary" | grep -q "x86_64"

disable_relocation() {
    local root="$1"
    local plist="$2"
    pkgbuild --analyze --root "$root" "$plist"
    local index=0
    while /usr/libexec/PlistBuddy -c "Print :$index:BundleIsRelocatable" "$plist" >/dev/null 2>&1; do
        /usr/libexec/PlistBuddy -c "Set :$index:BundleIsRelocatable false" "$plist"
        index=$((index + 1))
    done
}

disable_relocation "$STAGE/vst3" "$PKG_DIR/vst3.plist"
disable_relocation "$STAGE/au" "$PKG_DIR/au.plist"
disable_relocation "$STAGE/apps" "$PKG_DIR/apps.plist"

pkgbuild --root "$STAGE/vst3" \
    --component-plist "$PKG_DIR/vst3.plist" \
    --install-location /Library/Audio/Plug-Ins/VST3 \
    --identifier com.cashaudio.suite.vst3 \
    --version 1.0.0 \
    "$PKG_DIR/CashVST3.pkg"

pkgbuild --root "$STAGE/au" \
    --component-plist "$PKG_DIR/au.plist" \
    --install-location /Library/Audio/Plug-Ins/Components \
    --identifier com.cashaudio.suite.au \
    --version 1.0.0 \
    "$PKG_DIR/CashAU.pkg"

pkgbuild --root "$STAGE/apps" \
    --component-plist "$PKG_DIR/apps.plist" \
    --install-location "/Applications/Cash Audio" \
    --identifier com.cashaudio.suite.apps \
    --version 1.0.0 \
    "$PKG_DIR/CashApps.pkg"

productbuild --distribution "$ROOT/packaging/macos/Distribution.xml" \
    --package-path "$PKG_DIR" \
    "$OUT_DIR/Cash-VST-Suite-macOS-Universal.pkg"

ditto "$STAGE/vst3/." "$ZIP_ROOT/Plugins/VST3"
ditto "$STAGE/au/." "$ZIP_ROOT/Plugins/Components"
cp "$OUT_DIR/Cash-VST-Suite-macOS-Universal.pkg" "$ZIP_ROOT/"
cp "$README" "$ZIP_ROOT/README-MAC-INSTALL.txt"
cp "$README" "$OUT_DIR/README-MAC-INSTALL.txt"

rm -f "$OUT_DIR/Cash-VST-Suite-macOS-Universal.zip"
ditto -c -k --keepParent "$ZIP_ROOT" "$OUT_DIR/Cash-VST-Suite-macOS-Universal.zip"

echo "Wrote $OUT_DIR/Cash-VST-Suite-macOS-Universal.pkg"
echo "Wrote $OUT_DIR/Cash-VST-Suite-macOS-Universal.zip"
