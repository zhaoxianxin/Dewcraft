#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build dist
tools/test.sh
tools/android.sh "$@" > build/android.log 2>&1 &
a=$!
tools/ios.sh > build/ios.log 2>&1 &
b=$!
tools/ios.sh iphonesimulator > build/sim.log 2>&1 &
c=$!
fail=0
for p in "$a" "$b" "$c"; do wait "$p" || fail=1; done
grep -E 'error:|BUILD (SUCCEEDED|SUCCESSFUL|FAILED)' build/{android,ios,sim}.log | head -30
exit "$fail"
