#!/usr/bin/env bash

binname="$1"
cname="$binname.cc"
echo "$cname -> $binname"

# AVX2
    # -march=native \

# No AVX
    # -march=native -mno-avx

# Enable debug symbols
    # -g \

# Disable optimiziations
    # -O0 \

# Enable auto-vectorization
# by default we leave this off to have a solid
# comparison between unoptimized and SIMD versions
    # -ffast-math \

g++ \
    -std=c++17 \
    -fverbose-asm -masm=intel -save-temps -Wall \
    -march=native \
    -O3 \
    -o ./dist/$binname ./src/$cname -lm