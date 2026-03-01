#!/bin/bash
set -x

# Build for Linux
g++ -o server -I. main.cc -lssl -lcrypto