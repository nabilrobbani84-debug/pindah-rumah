#!/usr/bin/env bash
# Bangun versi web: PRSimCore menjadi WebAssembly, aset dan teks menjadi modul JavaScript.
# Hanya butuh clang, wasm-ld, dan header libstdc++ (paket clang, lld, dan g++ di Ubuntu). Hasilnya di out/web.
set -euo pipefail
cd "$(dirname "$0")/.."
OBJ=out/web-obj; DIST=out/web
mkdir -p "$OBJ/inc/gnu" "$OBJ/inc/bits" "$DIST/js"; rm -f "$OBJ"/*.o # sisa berkas yang sudah berganti nama jangan ikut ditautkan
: > "$OBJ/inc/gnu/stubs-32.h" # glibc 64-bit tidak menyertakan berkas ini; wasm32 hanya butuh keberadaannya
# Pengganti header utas: modulnya berjalan di satu utas, dan pthread.h untuk x86 tidak bisa dibaca sebagai wasm32.
printf '#pragma once\n#undef _GLIBCXX_HAS_GTHREADS\n#include <bits/gthr-single.h>\n' > "$OBJ/inc/bits/gthr.h"
GCC=$(ls -d /usr/include/c++/* | sort -V | tail -1); V=$(basename "$GCC")
FLAGS=(--target=wasm32 -std=c++20 -O2 -Wall -Wextra -fno-exceptions -fno-rtti -fvisibility=hidden -mbulk-memory -msign-ext -mnontrapping-fptoint -nostdlibinc
  -isystem "$OBJ/inc" -isystem "$GCC" -isystem "/usr/include/x86_64-linux-gnu/c++/$V" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include -ISource/PRSimCore/Public)
PIDS=()
for F in Source/PRSimCore/Private/PR{Body,Bots,Director,Face,HouseCarrying,Interior,Level,Match,Music,Net,Progress,Replay,Route,Rules,Score,Session,Synth,Weather}.cpp Web/src/bridge.cpp; do
  clang++ "${FLAGS[@]}" -c "$F" -o "$OBJ/$(basename "$F" .cpp).o" & PIDS+=($!)
done
for F in runtime math; do clang++ "${FLAGS[@]}" -fno-builtin -c Web/src/$F.cpp -o "$OBJ/$F.o" & PIDS+=($!); done
for P in "${PIDS[@]}"; do wait "$P"; done
wasm-ld --no-entry --gc-sections --strip-all -z stack-size=262144 "$OBJ"/*.o -o "$OBJ/core.wasm"
python3 Web/pack.py "$OBJ/core.wasm" "$DIST/js"
# PR_SERVER: alamat server main bersama (https://...), atau titik bila halaman ini disajikan server itu sendiri. Lihat Server/README.md.
[[ "${PR_SERVER:-}" =~ ^(\.|https?://[A-Za-z0-9.:-]+)?$ ]] || { echo "PR_SERVER harus berupa https://alamat atau titik." >&2; exit 1; }
sed "s#\(<meta name=\"pindah-rumah:server\" content=\"\)#\1${PR_SERVER:-}#" Web/index.html > "$DIST/index.html"; cp Web/js/*.js "$DIST/js/"; mkdir -p "$DIST/img"; cp Web/img/*.webp "$DIST/img/"
ls -la "$DIST" "$DIST/js"
