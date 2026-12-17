#!/usr/bin/env bash
# Build the tool, create a test image and run every filter on it.
set -euo pipefail

make
mkdir -p output

./imgtool gen output/input.bmp 320 240
./imgtool info output/input.bmp
./imgtool grayscale  output/input.bmp output/gray.bmp
./imgtool invert     output/input.bmp output/invert.bmp
./imgtool brightness output/input.bmp output/bright.bmp 60
./imgtool blur       output/input.bmp output/blur.bmp
./imgtool edges      output/input.bmp output/edges.bmp

echo
echo "Done. Open the files in the output/ folder to see the results."
