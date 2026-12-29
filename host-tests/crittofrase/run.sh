#!/bin/bash
# Crittofrase's rules, economy, wrapping, and database verified without hardware.
set -e
cd "$(dirname "$0")"
BUILD_DIR="${TMPDIR:-/tmp}/$(basename "${CXX:-c++}")-crittofrase-tests-$(cd ../.. && pwd | cksum | cut -d" " -f1)"
mkdir -p "$BUILD_DIR"
SRC=../../src/apps_local/crittofrase
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O2 -I"$SRC" test_crittofrase.cpp "$SRC/CrittofraseCore.cpp" -o "$BUILD_DIR/test_crittofrase"
"$BUILD_DIR/test_crittofrase"
