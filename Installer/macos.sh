#!/bin/bash
# Builds dist/SessionRack-macOS.pkg (VST3 + AU + app). Ad-hoc signed, not notarized.
set -euo pipefail
cd "$(dirname "$0")/.."
A=build/SessionRack_artefacts/Release; W=build/pkg; rm -rf "$W"; mkdir -p "$W" dist
make() { # name source destination
  mkdir -p "$W/$1"; ditto "$2" "$W/$1/$(basename "$2")"; codesign --force --deep -s - "$W/$1/$(basename "$2")"
  pkgbuild --analyze --root "$W/$1" "$W/$1.plist"; plutil -replace 0.BundleIsRelocatable -bool NO "$W/$1.plist"
  pkgbuild --root "$W/$1" --component-plist "$W/$1.plist" --identifier "com.sessionrack.$1" --version 2.0.0 --install-location "$3" "$W/$1.pkg"
}
make vst3 "$A/VST3/Session Rack.vst3" /Library/Audio/Plug-Ins/VST3
make au "$A/AU/Session Rack.component" /Library/Audio/Plug-Ins/Components
make app "$A/Standalone/Session Rack.app" /Applications
productbuild --package "$W/vst3.pkg" --package "$W/au.pkg" --package "$W/app.pkg" dist/SessionRack-macOS.pkg
