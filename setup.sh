#!/bin/bash
git clone git@github.com:yhirose/cpp-httplib.git
cd cpp-httplib
git checkout v0.35.0
cd -
cp cpp-httplib/httplib.h ./
