#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# 棋譜 Note の WebAssembly を、C のソースから作る。  bash engine_build.sh
# 使うもの: clang と wasm-ld（LLVM 18）、Node.js の npx（wasm-opt は binaryen 134.0.0）
# できた en.wasm と ct.wasm を base64 にすると、index.html の EN_WASM と CT_WASM の中身と同じになる
set -e
cd "$(dirname "$0")"

# 読みエンジン
clang --target=wasm32 -O3 -msimd128 -mbulk-memory -msign-ext -mnontrapping-fptoint -fno-builtin -nostdlib \
  -Wl,--no-entry -Wl,-z,stack-size=1048576 -Wl,--initial-memory=33554432 -Wl,--max-memory=268435456 -w \
  -DXF=-1 -DSCM=0.8 -DSCE=1.24 -DORD=4 -DNEV=12 -DNBIG=12 -DMETC=4 -DNTT=7 -DLTB=16 -DMOVV -DNODIL -DPARW=10 \
  -o en_raw.wasm engine_en8.c
npx --yes --package=binaryen@134.0.0 wasm-opt -O4 --enable-simd --enable-bulk-memory --enable-sign-ext \
  --enable-nontrapping-float-to-int en_raw.wasm -o en.wasm
rm en_raw.wasm

# book の経路とうみがめ数
clang --target=wasm32 -O2 -fno-builtin -nostdlib -Wl,--no-entry,--import-memory,--strip-all -w -o ct.wasm engine_ct.c
