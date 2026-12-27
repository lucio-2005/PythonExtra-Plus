#!/usr/bin/env bash
# Builds the fx-CG 50 add-in and the example native modules, and copies them to
# the "out" folder: build.sh [version]
#
# With a version this makes a release build, otherwise a development build. Run
# it in the image from https://github.com/lucio-2005/fxsdk-cg50 or with your own
# fxSDK.
set -euo pipefail
cd "$(dirname "$0")/.."

if [ -n "${1:-}" ]; then
    options=(BUILDTYPE=RELEASE BUILDTYPE_STR=Release PE_BUILD="$1")
else
    options=(BUILDTYPE=DEV BUILDTYPE_STR=Development)
    options+=(PE_BUILD="$(git rev-parse --short HEAD)")
fi

make -C ports/fxcg50 clean
make -C ports/fxcg50 -j"$(nproc)" "${options[@]}"

rm -rf out
mkdir out
cp ports/fxcg50/PythonExtraPlus.g3a out/

for makefile in ports/sh/examples/*/Makefile; do
    dir="$(dirname "$makefile")"
    make -C "$dir"
    cp "$dir"/*.mpy "$dir"/*.py out/
done
