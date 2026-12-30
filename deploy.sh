#!/bin/sh
# Builds the web copy, then deploys the landing to dowser.jaybulb.com. Set JT to a Joshua Tree checkout that has the game
# (the arroyo branch); for a change to the page alone, run npx wrangler deploy.
set -e
cd "$(dirname "$0")"
./build.sh
npx wrangler deploy
