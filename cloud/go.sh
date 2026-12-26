#!/usr/bin/env bash
# On the farm's machine: build ladies against the Arnold installed there, render one line of cloud/shots.txt, send the results back.
#   go.sh <bucket> <job name> <line>
set -euo pipefail
bucket=$1 job=$2 shot=$3; cd "$(dirname "$0")/.."; t0=$(date +%s); say() { printf '== %4d s  %s\n' $(( $(date +%s) - t0 )) "$*"; }
root=${CONDA_PREFIX:?}; kick=$(find "$root" -path '*/bin/kick' -type f -print -quit); arnold=$(dirname "$(dirname "$kick")"); inc=$(dirname "$(find "$arnold/include" -name ai.h -print -quit)")
cxx=$(command -v x86_64-conda-linux-gnu-g++ || command -v g++); say "$(nproc) cores, licence server $([ -n "${ADSKFLEX_LICENSE_FILE:-}" ] && echo yes || echo NONE)"
keep=/var/tmp/ladies_keep; mkdir -p $keep; key=$( { find src -type f | LC_ALL=C sort | xargs sha256sum; } | sha256sum | cut -c1-16); exe=$keep/ladies_$key
[ -x "$exe" ] || { say compiling; "$cxx" -std=c++17 -O2 -w -DNDEBUG -I"$inc" -Isrc src/ladies.cpp -o "$exe.tmp" -L"$arnold/bin" -lai -lpthread -Wl,-rpath,"$arnold/bin" -Wl,-rpath,"$root/lib" -Wl,--allow-shlib-undefined; mv "$exe.tmp" "$exe"; }
line=$(grep -v '^[[:space:]]*\(#\|$\)' cloud/shots.txt | sed -n "${shot}p"); name=$(echo "${line%%|*}" | xargs); args=${line#*|}; mkdir -p out; say "rendering $name"; code=0
( while sleep 30; do tail -n 1 "out/$name.log" 2>/dev/null | cut -c1-160; done ) & beat=$!
LD_LIBRARY_PATH=$arnold/bin:$root/lib "$exe" data/scene.cfg $args threads=0 out=out/$name || code=$?
{ pkill -P $beat; kill $beat; } 2>/dev/null || true
grep -i 'error\|warning\|watermark' "out/$name.log" | cut -c1-240 | sort | uniq -c | head -20 || true
for f in out/$name*; do aws s3 cp --only-show-errors "$f" "s3://$bucket/out/$job/$(basename "$f")"; done; say "sent, code $code"; exit $code
