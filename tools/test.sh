#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
c++ -std=c++14 -Wall -O2 -IClasses Classes/Physics.cpp tests/physics.cpp -o build/test
build/test
