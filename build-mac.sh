#!/bin/bash
# Builds DeskTwin on this Mac. Output (in ./dist):
#   DeskTwin-<v>-mac.zip                         VST3 + AU, universal (Apple Silicon + Intel)
#   DeskTwin-AAX-Audient-ASP8024-HE-<v>-mac-universal.zip   Pro Tools AAX, preset to the Audient (needs PACE signing for regular Pro Tools)
# Needs Apple's command line tools (run: xcode-select --install) and CMake (brew install cmake, or cmake.org).
# Add --install to also copy the VST3 and AU into your plug-in folders.
set -euo pipefail
cd "$(dirname "$0")"
command -v cmake >/dev/null || { echo "CMake is missing. Install it with: brew install cmake  (or from cmake.org), then run this again."; exit 1; }
xcode-select -p >/dev/null 2>&1 || { echo "Apple's command line tools are missing. Run: xcode-select --install  then run this again."; exit 1; }
v=$(cat VERSION)
ARCH=(-DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0)

echo "== Building DeskTwin VST3 + AU (universal). The first build downloads JUCE and takes several minutes."
cmake -S plugin -B build "${ARCH[@]}"
cmake --build build --target DeskTwinLink_VST3 DeskTwinLink_AU -j "$(sysctl -n hw.ncpu)"

echo "== Building the Pro Tools AAX, Audient ASP8024-HE edition (universal)"
cmake -S plugin -B build-aax "${ARCH[@]}" -DDT_DESK_NAME="Audient ASP8024-HE" -DDT_DESK_CH=48
cmake --build build-aax --target DeskTwinLink_AAX -j "$(sysctl -n hw.ncpu)"

R=build/DeskTwinLink_artefacts/Release; A=build-aax/DeskTwinLink_artefacts/Release/AAX
for b in "$R/VST3/DeskTwin.vst3" "$R/AU/DeskTwin.component" "$A/DeskTwin.aaxplugin"; do
  lipo "$b/Contents/MacOS/DeskTwin" -verify_arch arm64 x86_64   # both Mac types inside
  codesign --force --deep -s - "$b"
done

rm -rf dist && mkdir -p dist/mac dist/aax
cp -R "$R/VST3/DeskTwin.vst3" "$R/AU/DeskTwin.component" plugin/INSTALL.txt dist/mac/
cp -R "$A/DeskTwin.aaxplugin" plugin/AAX-README.txt plugin/sign-aax.sh dist/aax/
(cd dist/mac && zip -qry "../DeskTwin-$v-mac.zip" .)
(cd dist/aax && zip -qry "../DeskTwin-AAX-Audient-ASP8024-HE-$v-mac-universal.zip" .)
echo "== Done: $(pwd)/dist"
ls -1 dist/*.zip

if [[ "${1:-}" == "--install" ]]; then
  mkdir -p ~/Library/Audio/Plug-Ins/VST3 ~/Library/Audio/Plug-Ins/Components
  rm -rf ~/Library/Audio/Plug-Ins/VST3/DeskTwin.vst3 ~/Library/Audio/Plug-Ins/Components/DeskTwin.component
  cp -R dist/mac/DeskTwin.vst3 ~/Library/Audio/Plug-Ins/VST3/
  cp -R dist/mac/DeskTwin.component ~/Library/Audio/Plug-Ins/Components/
  killall -9 AudioComponentRegistrar 2>/dev/null || true   # make Logic/GarageBand rescan the AU
  echo "== Installed VST3 and AU. Rescan plug-ins in your DAW."
  echo "   For Pro Tools, copy dist/aax/DeskTwin.aaxplugin to /Library/Application Support/Avid/Audio/Plug-Ins/ (see AAX-README.txt about signing)."
fi
