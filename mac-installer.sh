#!/bin/bash
set -e
A=build/KingAmb_artefacts/Release
P="stage/Library/Audio/Plug-Ins"
mkdir -p stage/Applications "$P/VST3" "$P/Components" installer
cp -R "$A"/VST3/*.vst3 "$P/VST3/"
cp -R "$A"/AU/*.component "$P/Components/"
cp -R "$A"/Standalone/*.app stage/Applications/
pkgbuild --analyze --root stage parts.plist
i=0; while /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" parts.plist 2>/dev/null; do i=$((i+1)); done
pkgbuild --root stage --component-plist parts.plist --identifier com.onproductions.kinglyambience --version 1.0.1 --install-location / component.pkg
productbuild --synthesize --package component.pkg dist.xml
sed -i '' 's|</installer-gui-script>|<title>Kingly Ambience</title><license file="EULA.txt"/></installer-gui-script>|' dist.xml
productbuild --distribution dist.xml --resources . --package-path . installer/KinglyAmbience-Mac.pkg
