#!/bin/bash
# Indovinella's 120-riddle catalog, semantic validator, sprint scoring, and persistence verified without hardware.
set -e
cd "$(dirname "$0")"
BUILD_DIR="${TMPDIR:-/tmp}/$(basename "${CXX:-c++}")-indovinella-tests-$(cd ../.. && pwd | cksum | cut -d" " -f1)"
mkdir -p "$BUILD_DIR"
SRC=../../src/apps_local/indovinella
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O2 -I"$SRC" test_indovinella.cpp "$SRC/IndovinellaCore.cpp" -o "$BUILD_DIR/test_indovinella"
"$BUILD_DIR/test_indovinella"
