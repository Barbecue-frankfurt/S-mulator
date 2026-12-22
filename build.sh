#!/bin/bash
# One command: ./build.sh          builds the Standalone app (Release) and starts it
#              ./build.sh all      builds Standalone + VST3 + AU instead
#              ./build.sh clean    deletes the build folder first
set -e
cd "$(dirname "$0")"
[ "$1" = "clean" ] && { rm -rf build; shift; }
TARGETS="S5Sampler_Standalone"
[ "$1" = "all" ] && TARGETS="S5Sampler_Standalone S5Sampler_VST3 S5Sampler_AU"
JOBS=$(sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
for t in $TARGETS; do cmake --build build --target "$t" --config Release -j "$JOBS"; done
APP=$(find build -maxdepth 6 -name "*.app" -path "*Standalone*" 2>/dev/null | head -1)
if [ -n "$APP" ]; then
  if [ -z "$(ls "$APP/Contents/MacOS" 2>/dev/null)" ]; then echo "App incomplete: rebuild with ./build.sh clean"; exit 1; fi
  xattr -cr "$APP" 2>/dev/null || true
  codesign --force --deep -s - "$APP" 2>/dev/null || true
  echo "Fertig: $APP"
  [ "$1" != "all" ] && open "$APP"
fi
