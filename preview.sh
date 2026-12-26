#!/usr/bin/env bash
# A quick look with no Arnold at all: ./preview.sh [A|B] [scale]  ->  out/preview_A.ppm
set -euo pipefail; cd "$(dirname "$0")"; mkdir -p bin out
[ bin/preview -nt tools/preview.cpp ] || g++ -std=c++17 -O3 -march=native -fopenmp -w -I. tools/preview.cpp -o bin/preview
bin/preview cam="${1:-A}" az=7.5 el=39.5 dome=24 settle=data/settle.bin scale="${2:-.2}" out="out/preview_${1:-A}"
