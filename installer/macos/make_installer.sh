#!/usr/bin/env bash
# VOXERA – macOS installer (.pkg) for AU, VST3 and the Standalone app.
#
# Run after a Release build (scripts/build_macos.sh). Signing and notarisation are optional and
# only happen when these environment variables are set:
#   DEVELOPER_ID_APP        "Developer ID Application: Name (TEAMID)"   – signs the plug-in bundles
#   DEVELOPER_ID_INSTALLER  "Developer ID Installer: Name (TEAMID)"     – signs the .pkg
#   NOTARY_APPLE_ID, NOTARY_TEAM_ID, NOTARY_PASSWORD (app-specific password) – notarise + staple
#
# Output: dist/VOXERA-<version>-macOS.pkg
set -euo pipefail
cd "$(dirname "$0")/../.."

VERSION="${VOXERA_VERSION:-$(sed -n 's/^project(VOXERA VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)}"
ART="${VOXERA_ARTEFACTS:-build/VOXERA_artefacts/Release}"
IDENT="com.voxera.hybridvocalsynth"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
mkdir -p dist

for b in "$ART/AU/VOXERA.component" "$ART/VST3/VOXERA.vst3" "$ART/Standalone/VOXERA.app"; do
    [ -e "$b" ] || { echo "missing $b – build first (scripts/build_macos.sh)"; exit 1; }
done

sign_bundle () {
    if [ -n "${DEVELOPER_ID_APP:-}" ]; then
        codesign --force --deep --options runtime --timestamp --sign "$DEVELOPER_ID_APP" "$1"
        codesign --verify --deep --strict "$1"
    else
        echo "note: DEVELOPER_ID_APP not set – $1 stays ad-hoc signed (fine for your own Mac)"
    fi
}

# one component package per format, installed to the standard system locations
make_component () { # name bundle install-location
    local name="$1" bundle="$2" dest="$3"
    mkdir -p "$WORK/root-$name"
    cp -R "$bundle" "$WORK/root-$name/"
    sign_bundle "$WORK/root-$name/$(basename "$bundle")"
    pkgbuild --analyze --root "$WORK/root-$name" "$WORK/$name.plist"
    plutil -replace BundleIsRelocatable -bool NO "$WORK/$name.plist"
    pkgbuild --root "$WORK/root-$name" --component-plist "$WORK/$name.plist" \
             --install-location "$dest" --identifier "$IDENT.$name" --version "$VERSION" "$WORK/$name.pkg"
}

make_component au         "$ART/AU/VOXERA.component"   "/Library/Audio/Plug-Ins/Components"
make_component vst3       "$ART/VST3/VOXERA.vst3"      "/Library/Audio/Plug-Ins/VST3"
make_component standalone "$ART/Standalone/VOXERA.app" "/Applications"

cat > "$WORK/distribution.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>VOXERA ${VERSION}</title>
    <welcome file="welcome.txt"/>
    <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <domains enable_localSystem="true"/>
    <choices-outline>
        <line choice="au"/>
        <line choice="vst3"/>
        <line choice="standalone"/>
    </choices-outline>
    <choice id="au" title="Audio Unit (Logic Pro, GarageBand)"><pkg-ref id="$IDENT.au"/></choice>
    <choice id="vst3" title="VST3"><pkg-ref id="$IDENT.vst3"/></choice>
    <choice id="standalone" title="Standalone application"><pkg-ref id="$IDENT.standalone"/></choice>
    <pkg-ref id="$IDENT.au" version="$VERSION">au.pkg</pkg-ref>
    <pkg-ref id="$IDENT.vst3" version="$VERSION">vst3.pkg</pkg-ref>
    <pkg-ref id="$IDENT.standalone" version="$VERSION">standalone.pkg</pkg-ref>
</installer-gui-script>
EOF
mkdir -p "$WORK/res"
cat > "$WORK/res/welcome.txt" <<EOF
VOXERA ${VERSION} – Hybrid Vocal Synthesizer

Installs the Audio Unit, VST3 and Standalone versions (Apple Silicon and Intel).
Your presets and samples in ~/Library/Application Support/VOXERA are never modified.
EOF

OUT="dist/VOXERA-${VERSION}-macOS.pkg"
if [ -n "${DEVELOPER_ID_INSTALLER:-}" ]; then
    productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK" --resources "$WORK/res" \
                 --sign "$DEVELOPER_ID_INSTALLER" "$OUT"
else
    productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK" --resources "$WORK/res" "$OUT"
fi

if [ -n "${NOTARY_APPLE_ID:-}" ] && [ -n "${NOTARY_TEAM_ID:-}" ] && [ -n "${NOTARY_PASSWORD:-}" ]; then
    xcrun notarytool submit "$OUT" --apple-id "$NOTARY_APPLE_ID" --team-id "$NOTARY_TEAM_ID" \
                                   --password "$NOTARY_PASSWORD" --wait
    xcrun stapler staple "$OUT"
else
    echo "note: notarisation skipped (NOTARY_* not set). Unsigned packages open via right-click > Open."
fi
echo "created $OUT"
