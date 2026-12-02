#!/bin/bash
# Restored universal AU/VST3/CLAP entry point, based on Victor Tsaran's port.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT"
[[ "$(uname -s)" == Darwin ]] || { echo 'This build requires macOS.' >&2; exit 1; }
BUILD="$ROOT/build-macos"
PACKAGE_ARGS=()
if [[ $# -eq 1 && "$1" == --release ]]; then
  PACKAGE_ARGS=(--release)
elif [[ $# -ne 0 ]]; then
  echo 'Usage: bash BUILD_MACOS.sh [--release]' >&2; exit 2
fi
exec > >(tee "$ROOT/BUILD_MACOS_LOG.txt") 2>&1
[[ ! -e "$BUILD/portable" && ! -e "$BUILD/release" ]] || { echo 'Move previous portable and release output aside first.' >&2; exit 1; }
python3 scripts/fetch-macos-deps.py
cmake -S native -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -UOPTILAB_EXPERIMENTAL_UNIFIED_FINAL -DOPTILAB_BUILD_JUCE_PLUGINS=ON \
  -DOPTILAB_BUILD_WINAMP=OFF -DOPTILAB_BUILD_FOOBAR2000=OFF \
  '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build "$BUILD" --config Release --parallel "$(sysctl -n hw.ncpu)"
ctest --test-dir "$BUILD" -C Release --output-on-failure
grep -Fqx 'OPTILAB_NATIVE_ENGINE_REVISION:INTERNAL=1.7' "$BUILD/CMakeCache.txt"
for format in AU VST3 CLAP; do
  case "$format" in AU) suffix=component;; VST3) suffix=vst3;; CLAP) suffix=clap;; esac
  lipo "$BUILD/OptiLabCoreJuce_artefacts/Release/$format/OptiLab Core.$suffix/Contents/MacOS/OptiLab Core" -verify_arch arm64 x86_64
done
VERSION=$(sed -nE 's/^project\(optilab_core VERSION ([0-9]+\.[0-9]+\.[0-9]+).*$/\1/p' native/CMakeLists.txt)
[[ "$VERSION" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
python3 scripts/stage_macos.py --build "$BUILD"
python3 scripts/package_macos.py --portable "$BUILD/portable" --output-dir "$BUILD/release" --version "$VERSION" ${PACKAGE_ARGS[@]+"${PACKAGE_ARGS[@]}"}
echo "Mac native packages ready in $BUILD/release. Nothing installed."
