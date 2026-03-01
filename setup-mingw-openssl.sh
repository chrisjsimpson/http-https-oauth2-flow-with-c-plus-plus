#!/bin/bash
set -e

echo "Downloading MinGW OpenSSL..."
# The URL for the MSYS2 MinGW-w64 OpenSSL package
PKG_URL="https://mirror.msys2.org/mingw/mingw64/mingw-w64-x86_64-openssl-3.4.1-1-any.pkg.tar.zst"
PKG_FILE="mingw-w64-x86_64-openssl.pkg.tar.zst"

curl -L -o "$PKG_FILE" "$PKG_URL"

echo "Extracting..."
# MSYS2 packages are in .tar.zst format
mkdir -p openssl-mingw
tar -I zstd -xf "$PKG_FILE" -C openssl-mingw

rm "$PKG_FILE"
echo "Done. OpenSSL for MinGW is ready in ./openssl-mingw"
