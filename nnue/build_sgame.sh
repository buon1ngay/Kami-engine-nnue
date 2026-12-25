#!/bin/sh
# Bien dich cong cu dau A/B khac tham so tim kiem (NNUE). Dung: sh nnue/build_sgame.sh  -> build/sgame
set -e; cd "$(dirname "$0")/.."; mkdir -p build
cp engine.h build/engine_b.h; echo "// b" >> build/engine_b.h
F="-O3 -ffp-contract=off -fno-fast-math -std=c++17 -pthread -DKAMI_TT_BITS=20 -DKAMI_TUNE -DKAMI_STUNE"
g++ $F -c -Dkami=kamiA engine.cpp -o build/sA.o
g++ $F -c -Dkami=kamiB engine.cpp -o build/sB.o
g++ -O3 -std=c++17 -pthread -DKAMI_TUNE -DKAMI_STUNE nnue/sgame.cpp build/sA.o build/sB.o -o build/sgame
