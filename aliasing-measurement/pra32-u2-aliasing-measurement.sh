#!/bin/sh
# PRA32-U2 Aliasing Measurement: builds "pra32-u2-render-note" with PRA32-U2 Native (of this repository, and of another
# version if its directory is given, e.g. a worktree of a tag) into "build" here, and prints the tables of README.md
#
#   sh aliasing-measurement/pra32-u2-aliasing-measurement.sh [<directory of another version>]
#
# Needs g++ (C++17), python3, and numpy. Tested on Linux
set -e
cd "$(dirname "$0")"
mkdir -p build
build() {
  g++ -O2 -std=c++17 $3 -I"$1/PRA32-U2-Native/Source" -I"$1/Digital-Synth-PRA32-U2" \
    "$1/PRA32-U2-Native/Source/PRA32U2Engine.cpp" pra32-u2-render-note.cc -o "$2"
}
build .. build/pra32-u2-render-note
# The Lite versions (the Filter as in them), for the output clip
build .. build/pra32-u2-render-note-lite -DPRA32_U2_DISABLE_FILTER_DRIVE
if [ -n "$1" ]; then
  build "$(cd "$1" && pwd)" build/pra32-u2-render-note-other
  python3 pra32-u2-aliasing-measurement.py --lite build/pra32-u2-render-note-lite build/pra32-u2-render-note build/pra32-u2-render-note-other
else
  python3 pra32-u2-aliasing-measurement.py --lite build/pra32-u2-render-note-lite build/pra32-u2-render-note
fi
