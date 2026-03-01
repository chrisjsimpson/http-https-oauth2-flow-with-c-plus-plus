#!/bin/bash
set -x

# Build for Windows
x86_64-w64-mingw32-g++ -o server.exe -I. -I./openssl-mingw/mingw64/include main.cc -L./openssl-mingw/mingw64/lib -static -lstdc++ -lssl -lcrypto -lws2_32 -lcrypt32