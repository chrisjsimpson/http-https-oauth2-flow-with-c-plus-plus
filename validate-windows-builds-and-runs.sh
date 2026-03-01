#!/bin/bash

set -exuo pipefail

# Build windows exe
./build-windows-target.sh

# Run using wine in background
wine server.exe &
BACKGROUND_PID=$!

# Give wine/server some time to start (more Wine than the server)
sleep 6

# Curl with dummy code to validate at least a response from the server
curl -v http://127.0.0.1:8081/callback?code=1234abcd123&state=

sleep 5
kill "$BACKGROUND_PID"
# Force empty new line for clean output
echo