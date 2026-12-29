#!/usr/bin/env bash
# Bangun versi web: PRSimCore menjadi WebAssembly, aset dan teks menjadi modul JavaScript.
# Hanya butuh clang, wasm-ld, dan header libstdc++ (paket clang, lld, dan g++ di Ubuntu). Hasilnya di out/web.
set -euo pipefail
cd "$(dirname "$0")/.."
OBJ=out/web-obj; DIST=out/web
mkdir -p "$OBJ/inc/gnu" "$DIST/js"; rm -f "$OBJ"/*.o # sisa berkas yang sudah berganti nama jangan ikut ditautkan
: > "$OBJ/inc/gnu/stubs-32.h" # glibc 64-bit tidak menyertakan berkas ini; wasm32 hanya butuh keberadaannya
GCC=$(ls -d /usr/include/c++/* | sort -V | tail -1); V=$(basename "$GCC")
FLAGS=(--target=wasm32 -std=c++20 -O2 -Wall -Wextra -fno-exceptions -fno-rtti -fvisibility=hidden -mbulk-memory -msign-ext -mnontrapping-fptoint -nostdlibinc
  -isystem "$OBJ/inc" -isystem "$GCC" -isystem "/usr/include/x86_64-linux-gnu/c++/$V" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include -ISource/PRSimCore/Public)
PIDS=()
for F in Source/PRSimCore/Private/PR{Body,Bots,Director,HouseCarrying,Interior,Level,Match,Net,Progress,Route,Rules,Score,Session,Synth,Weather}.cpp Web/src/bridge.cpp; do
  clang++ "${FLAGS[@]}" -c "$F" -o "$OBJ/$(basename "$F" .cpp).o" & PIDS+=($!)
done
clang++ "${FLAGS[@]}" -fno-builtin -c Web/src/runtime.cpp -o "$OBJ/runtime.o" & PIDS+=($!)
for P in "${PIDS[@]}"; do wait "$P"; done
wasm-ld --no-entry --gc-sections --strip-all -z stack-size=262144 --allow-undefined "$OBJ"/*.o -o "$OBJ/core.wasm"
python3 Web/pack.py "$OBJ/core.wasm" "$DIST/js"
cp Web/index.html "$DIST/"; cp Web/js/*.js "$DIST/js/"
ls -la "$DIST" "$DIST/js"
