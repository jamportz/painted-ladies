#!/usr/bin/env bash
# Builds bin/ladies on Linux. Set ARNOLD_PATH to an Arnold SDK, or to the Arnold folder that comes with Maya (it holds bin/ and include/).
set -euo pipefail; cd "$(dirname "$0")"
: "${ARNOLD_PATH:?set ARNOLD_PATH to your Arnold folder}"
inc=$(dirname "$(find "$ARNOLD_PATH/include" -name ai.h -print -quit)"); mkdir -p bin out
"${CXX:-g++}" -std=c++17 -O2 -w -DNDEBUG -I"$inc" -Isrc src/ladies.cpp -o bin/ladies -L"$ARNOLD_PATH/bin" -lai -lpthread -Wl,-rpath,"$ARNOLD_PATH/bin" -Wl,--allow-shlib-undefined
echo "built bin/ladies"
