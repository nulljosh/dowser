#!/bin/sh
# Builds the web copy, then deploys the landing to dowser.jaybulb.com.
set -e
cd "$(dirname "$0")"
./build.sh
npx wrangler deploy
