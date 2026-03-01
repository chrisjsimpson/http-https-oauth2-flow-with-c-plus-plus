#!/bin/bash
set -x
#g++ -std=c++23 -o server -I. main.cc

# Build for Linux
./build-linux-target.sh

# Build for Windows
./build-windows-target.sh