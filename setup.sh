#!/bin/bash
git clone git@github.com:yhirose/cpp-httplib.git
cd cpp-httplib
git checkout v0.35.0
cd -
cp cpp-httplib/httplib.h ./

# nlohmann/json library
curl -L https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp -o json.hpp


# Patch mingw
# See https://github.com/openssl/openssl/issues/29818#issuecomment-3813743200
# annd https://gist.github.com/udnaan/80c5ad125fc4702309b9
# Not needed as using pre-compiled OpenSSL for MinGW see setup-mingw-openssl.sh
#sudo sed -i '/SIO_UDP_CONNRESET/a #define SIO_UDP_NETRESET _WSAIOW(IOC_VENDOR,15)' /usr/x86_64-w64-mingw32/include/mswsock.h

# Cross-compile OpenSSL for Windows support also
# git clone https://github.com/openssl/openssl.git
# cd openssl
# git checkout openssl-3.6.1
# ./Configure --cross-compile-prefix=x86_64-w64-mingw32- mingw64
# make -j$(nproc)
# sudo make install
# cd -