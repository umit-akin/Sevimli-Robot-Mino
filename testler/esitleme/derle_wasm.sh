#!/usr/bin/env bash
# Compile the exact native firmware and simulated board into the APK's offline
# WebAssembly engine. No test-age fixture (it is excluded under __EMSCRIPTEN__).
set -euo pipefail
cd "$(dirname "$0")/../.."
em++ -std=c++17 -O2 -Wall -Wextra \
  -DMINO_NECK_ARMED=2 -DARDUINO_USB_CDC_ON_BOOT=1 \
  -I testler/mocks/kart testler/sanal_mino.cpp --no-entry \
  -sSINGLE_FILE=1 -sMODULARIZE=1 -sEXPORT_NAME=SanalMinoWasm \
  -sEXPORTED_FUNCTIONS='["_mino_komut"]' -sEXPORTED_RUNTIME_METHODS='["cwrap"]' \
  -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web,node \
  -o android/app/src/main/assets/sanal_mino.js
node testler/esitleme/test_wasm_yasam.js
