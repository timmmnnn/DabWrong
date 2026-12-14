#!/usr/bin/env bash
# Builds and runs the logic tests on this computer: no board, ESPHome or Home Assistant needed.
#   tests/run.sh            uses g++ (set CXX to use another compiler, e.g. CXX=clang++)
# The Firmware build check on GitHub runs this on every push and pull request.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
cxx="${CXX:-g++}"

# Once as C++17 and once as C++20 (the ESP32 build uses gnu++20), with warnings as
# errors and the address and undefined-behaviour checkers on.
for std in c++17 c++20; do
  echo "== $cxx -std=$std"
  "$cxx" -std="$std" -O1 -g -Wall -Wextra -Wpedantic -Wshadow -Werror \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    -I "$here/../firmware" -I "$here" \
    "$here/test_logic.cpp" -o "$out/test_logic_$std"
  "$out/test_logic_$std"
done
