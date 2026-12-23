#!/usr/bin/env bash
# VOXERA – validates the built plug-ins with Tracktion pluginval (VST3 everywhere, AU on macOS via auval).
# Usage: scripts/run_pluginval.sh [strictness 1-10, default 5]
set -euo pipefail
cd "$(dirname "$0")/.."
LEVEL="${1:-5}"
ART="${VOXERA_ARTEFACTS:-build/VOXERA_artefacts/Release}"
TOOLS="$(mktemp -d)"

case "$(uname -s)" in
    Darwin)  ZIP=pluginval_macOS.zip;   BIN="$TOOLS/pluginval.app/Contents/MacOS/pluginval" ;;
    Linux)   ZIP=pluginval_Linux.zip;   BIN="$TOOLS/pluginval" ;;
    MINGW*|MSYS*|CYGWIN*) ZIP=pluginval_Windows.zip; BIN="$TOOLS/pluginval.exe" ;;
    *) echo "unsupported OS"; exit 1 ;;
esac

curl -sSL -o "$TOOLS/pv.zip" "https://github.com/Tracktion/pluginval/releases/latest/download/$ZIP"
if command -v unzip >/dev/null 2>&1; then
    unzip -q "$TOOLS/pv.zip" -d "$TOOLS"
else # Windows Git Bash has no unzip
    powershell -NoProfile -Command "Expand-Archive -Force -Path '$(cygpath -w "$TOOLS/pv.zip")' -DestinationPath '$(cygpath -w "$TOOLS")'"
fi
chmod +x "$BIN" 2>/dev/null || true

RUN=("$BIN" --strictness-level "$LEVEL" --validate-in-process --timeout-ms 600000)
if [ "$(uname -s)" = "Linux" ]; then
    RUN=(xvfb-run -a "${RUN[@]}")
fi

"${RUN[@]}" --validate "$ART/VST3/VOXERA.vst3"

if [ "$(uname -s)" = "Darwin" ]; then
    mkdir -p ~/Library/Audio/Plug-Ins/Components
    rm -rf ~/Library/Audio/Plug-Ins/Components/VOXERA.component
    cp -R "$ART/AU/VOXERA.component" ~/Library/Audio/Plug-Ins/Components/
    killall -9 AudioComponentRegistrar 2>/dev/null || true
    auval -v aumu Vxr1 Voxr
    "${RUN[@]}" --validate ~/Library/Audio/Plug-Ins/Components/VOXERA.component
fi
echo "pluginval: all validations passed"
