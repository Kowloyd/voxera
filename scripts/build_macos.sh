#!/usr/bin/env bash
# Universal (arm64 + x86_64) AU / VST3 / Standalone
set -euo pipefail
cd "$(dirname "$0")/.."
cmake -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
echo "Plug-ins: build/VOXERA_artefacts/Release/{AU,VST3,Standalone}"
