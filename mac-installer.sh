#!/bin/bash
set -e
mkdir -p stage/Applications "stage/Library/Audio/Plug-Ins/VST3" "stage/Library/Audio/Plug-Ins/Components" installer
for v in KALoops KAPluck; do
  A=build/${v}_artefacts/Release
  cp -R "$A"/VST3/*.vst3 "stage/Library/Audio/Plug-Ins/VST3/"
  cp -R "$A"/AU/*.component "stage/Library/Audio/Plug-Ins/Components/"
  cp -R "$A"/Standalone/*.app stage/Applications/
done
pkgbuild --analyze --root stage parts.plist
# stop macOS from moving the bundles somewhere else during install
i=0; while /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" parts.plist 2>/dev/null; do i=$((i+1)); done
pkgbuild --root stage --component-plist parts.plist --identifier com.onproductions.kinglyambience --version 0.3.0 --install-location / installer/KinglyAmbience-Mac.pkg
