#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p artifacts
CXX=${CXX:-g++}
flags=(-std=c++17 -g -O1 -Wall -Wextra -Wno-ignored-qualifiers -Wno-type-limits
       -fno-omit-frame-pointer -fsanitize=address,undefined -fno-pie -no-pie -DDF4_HOST_TEST -Itest/stubs)
"$CXX" "${flags[@]}" test/test_main.cpp src/input_filter.cpp src/input_manager.cpp \
  src/display_manager.cpp src/save_manager.cpp src/game_manager.cpp src/menu_system.cpp src/main.cpp \
  src/games/snake/{snake_game,snake,fruit,position}.cpp -o artifacts/test_host
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 artifacts/test_host
