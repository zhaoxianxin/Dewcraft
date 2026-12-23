#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export PATH="$HOME/Library/Android/sdk/cmake/3.22.1/bin:$PATH"
sdk=${1:-iphoneos}
arch=arm64
if [[ "$sdk" == iphonesimulator ]]; then python3 tools/simlibs.py; fi
mkdir -p dist build
XCODE_XCCONFIG_FILE="$PWD/tools/Probe.xcconfig" cmake -S . -B build/"$sdk" -GXcode -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT="$sdk" -DCMAKE_OSX_ARCHITECTURES="$arch" -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 -DCMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED=NO
xcodebuild -project build/"$sdk"/Dewcraft.xcodeproj -target Dewcraft -configuration Release -sdk "$sdk" ARCHS="$arch" CODE_SIGNING_ALLOWED=NO -jobs 5 build
python3 tools/apple_package.py "$sdk"
