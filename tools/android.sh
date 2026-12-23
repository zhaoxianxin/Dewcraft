#!/bin/bash
set -eu
cd "$(dirname "$0")/../android"
mkdir -p ../dist
export ANDROID_HOME="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
export JAVA_HOME="${JAVA_HOME:-$(/usr/libexec/java_home -v 21)}"
./gradlew :app:assembleDebug "$@"
cp app/build/outputs/apk/debug/app-debug.apk ../dist/Dewcraft-Android.apk
