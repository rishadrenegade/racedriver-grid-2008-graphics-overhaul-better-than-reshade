#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp -R src/renderer "$work/renderer"
sh "$work/renderer/Source/build.sh"
echo "x86 renderer built"
sha256sum "$work/renderer/d3d9.dll" | cut -c1-64
mkdir -p "$work/tests" "$work/src"
mv "$work/renderer" "$work/src/renderer"
for t in check material; do
 cp tests/"$t.c" "$work/tests/"
 gcc -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections -fno-strict-aliasing "$work/tests/$t.c" -o "$work/$t" -lm
 "$work/$t"
done
python3 tests/compile.py
python3 tests/paint.py
python3 tests/eye.py src/renderer
