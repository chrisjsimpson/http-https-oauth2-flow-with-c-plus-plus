#!/bin/bash
set -x
#g++ -std=c++23 -o server -I. main.cc
g++ -o server -I. main.cc -lssl -lcrypto