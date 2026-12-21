#!/usr/bin/env bash
# Needs: sudo apt install build-essential cmake git libasound2-dev libfreetype-dev libfontconfig1-dev \
#        libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev libxcomposite-dev
set -euo pipefail
cd "$(dirname "$0")/.."
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
