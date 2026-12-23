#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
app=build/iphonesimulator/Release-iphonesimulator/Dewcraft.app
if [[ ! -x "$app/Dewcraft" ]]; then
  if [[ -f dist/Dewcraft-Simulator-arm64.zip ]]; then
    mkdir -p "$(dirname "$app")"
    ditto -xk dist/Dewcraft-Simulator-arm64.zip "$(dirname "$app")"
  else
    tools/ios.sh iphonesimulator
  fi
fi
device=$(xcrun simctl list devices available --json | python3 -c '
import json,sys
phones=[d for group in json.load(sys.stdin)["devices"].values() for d in group if "iPhone" in d.get("deviceTypeIdentifier","")]
if not phones: sys.exit("请先在 Xcode 安装 iOS 模拟器并创建一台 iPhone。")
print(next((d for d in phones if d["state"]=="Booted"),phones[0])["udid"])')
xcrun simctl bootstatus "$device" -b
xcrun simctl install "$device" "$app"
xcrun simctl launch --terminate-running-process "$device" studio.dewcraft.game
open -a Simulator --args -CurrentDeviceUDID "$device"

