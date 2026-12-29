#!/bin/sh
# Builds c64_run (see c64_run.cpp) from the same core files the kit uses.  build.sh [output]
set -e
cd "$(dirname "$0")/../../.."
OUT=${1:-/tmp/c64_run}
g++ -std=gnu++20 -O2 -w -DFRODO_ESP32 -DPRECISE_CPU_CYCLES=1 -DPRECISE_CIA_CYCLES=1 $CXXFLAGS -Iprboom-go/components/frodo-lite -Iprboom-go/components/c64 \
    prboom-go/components/frodo-lite/*.cpp prboom-go/components/c64/c64_media.cpp tools/tests/c64/c64_run.cpp -o "$OUT"
