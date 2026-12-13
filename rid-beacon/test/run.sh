#!/usr/bin/env bash
# Tests the firmware on a PC (Linux, WSL or macOS; needs git, gcc and g++). Downloads TinyGPSPlus and the
# official Open Drone ID library into test/build and runs sim_test.cpp.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
[ -d build/odid ] || git clone -q --depth 1 https://github.com/opendroneid/opendroneid-core-c build/odid
[ -d build/tinygps ] || git clone -q --depth 1 https://github.com/mikalhart/TinyGPSPlus build/tinygps
inc=(-Istubs -Ibuild/tinygps/src -Ibuild/odid/libopendroneid)
gcc -O1 -w -c build/odid/libopendroneid/opendroneid.c -o build/opendroneid.o
g++ -std=c++17 -O1 -w "${inc[@]}" -DARDUINO=200 -c build/tinygps/src/TinyGPS++.cpp -o build/tinygps.o
g++ -std=c++17 -O1 -Wall -Wextra -fsanitize=address,undefined "${inc[@]}" -DARDUINO=200 -DBOARD_C3_SUPERMINI \
  sim_test.cpp build/tinygps.o build/opendroneid.o -lm -o build/sim_test
./build/sim_test
