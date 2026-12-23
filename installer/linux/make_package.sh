#!/usr/bin/env bash
# VOXERA – Linux package (.tar.gz with installer script). Run after scripts/build_linux.sh.
# Output: dist/VOXERA-<version>-Linux-x64.tar.gz
set -euo pipefail
cd "$(dirname "$0")/../.."
VERSION="${VOXERA_VERSION:-$(sed -n 's/^project(VOXERA VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)}"
ART="${VOXERA_ARTEFACTS:-build/VOXERA_artefacts/Release}"
NAME="VOXERA-${VERSION}-Linux-x64"
STAGE="$(mktemp -d)/$NAME"
mkdir -p "$STAGE" dist
cp -R "$ART/VST3/VOXERA.vst3" "$STAGE/"
cp "$ART/Standalone/VOXERA" "$STAGE/"
cat > "$STAGE/install.sh" <<'EOF'
#!/usr/bin/env bash
# Installs for the current user (VST3 → ~/.vst3, app → ~/.local/bin). Use sudo + PREFIX=/usr for system-wide.
set -euo pipefail
cd "$(dirname "$0")"
VST3_DIR="${VST3_DIR:-$HOME/.vst3}"; BIN_DIR="${BIN_DIR:-$HOME/.local/bin}"
if [ -n "${PREFIX:-}" ]; then VST3_DIR="$PREFIX/lib/vst3"; BIN_DIR="$PREFIX/bin"; fi
mkdir -p "$VST3_DIR" "$BIN_DIR"
rm -rf "$VST3_DIR/VOXERA.vst3"
cp -R VOXERA.vst3 "$VST3_DIR/"
install -m 755 VOXERA "$BIN_DIR/VOXERA"
echo "VOXERA installed: $VST3_DIR/VOXERA.vst3 and $BIN_DIR/VOXERA"
EOF
chmod +x "$STAGE/install.sh"
tar -C "$(dirname "$STAGE")" -czf "dist/$NAME.tar.gz" "$NAME"
echo "created dist/$NAME.tar.gz"
