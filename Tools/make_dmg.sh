#!/bin/bash
# Builds S-mulator (VST3 + AU, Apple Silicon + Intel) and packs an installer into a .dmg.  Run on the Mac:
#   bash ~/Projekte/S5Sampler/Tools/make_dmg.sh
set -e
cd "$(dirname "$0")/.."
ROOT="$PWD"
B="$ROOT/build-release"
OUT="$HOME/Desktop"
VER="$(date +%Y.%m.%d)"
STAGE="$(mktemp -d)/S-mulator"
mkdir -p "$STAGE" "$B"

echo "== 1/4 Bauen (dauert beim ersten Mal einige Minuten) =="
cmake -S . -B "$B" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build "$B" --config Release --target S5Sampler_VST3 -j 8
cmake --build "$B" --config Release --target S5Sampler_AU -j 8

VST3="$(find "$B" -maxdepth 6 -name 'S-mulator.vst3' -path "*Release*" | head -1)"
AU="$(find "$B" -maxdepth 6 -name 'S-mulator.component' -path "*Release*" | head -1)"
[ -d "$VST3" ] || { echo "VST3 nicht gefunden"; exit 1; }
[ -d "$AU" ]   || { echo "AU nicht gefunden"; exit 1; }
# an incomplete bundle (only some KB, Contents/MacOS empty) must not go into the installer: rm -rf build-release and run again
[ -n "$(ls "$VST3/Contents/MacOS" 2>/dev/null)" ] || { echo "VST3 unvollstaendig (Contents/MacOS leer): rm -rf build-release und erneut starten"; exit 1; }
[ -n "$(ls "$AU/Contents/MacOS" 2>/dev/null)" ]   || { echo "AU unvollstaendig (Contents/MacOS leer): rm -rf build-release und erneut starten"; exit 1; }

echo "== 2/4 Signieren (ad hoc) =="
xattr -cr "$VST3" "$AU" 2>/dev/null || true
codesign --force --deep -s - "$VST3"
codesign --force --deep -s - "$AU"

echo "== 3/4 Installer-Paket =="
PK="$(mktemp -d)"
pkgbuild --component "$VST3" --install-location /Library/Audio/Plug-Ins/VST3       --identifier de.smulator.vst3 --version "$VER" "$PK/vst3.pkg"
pkgbuild --component "$AU"   --install-location /Library/Audio/Plug-Ins/Components  --identifier de.smulator.au   --version "$VER" "$PK/au.pkg"
cat > "$PK/dist.xml" <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>S-mulator</title>
  <options customize="always" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <choices-outline><line choice="vst3"/><line choice="au"/></choices-outline>
  <choice id="vst3" title="VST3 (Cubase, Reaper, Ableton ...)"><pkg-ref id="de.smulator.vst3"/></choice>
  <choice id="au"   title="Audio Unit (Logic, GarageBand, MainStage)"><pkg-ref id="de.smulator.au"/></choice>
  <pkg-ref id="de.smulator.vst3">vst3.pkg</pkg-ref>
  <pkg-ref id="de.smulator.au">au.pkg</pkg-ref>
</installer-gui-script>
X
productbuild --distribution "$PK/dist.xml" --package-path "$PK" "$STAGE/S-mulator installieren.pkg"
cat > "$STAGE/LIES MICH.txt" <<X
S-mulator - Installation
1. "S-mulator installieren.pkg" mit Rechtsklick > Oeffnen starten (einmalig bestaetigen, die Datei ist nicht notarisiert).
2. VST3 und/oder Audio Unit waehlen und installieren.
3. DAW neu starten (Cubase: Plug-in-Manager > Neu einlesen; Logic: Plug-in-Manager > Zuruecksetzen).
Installiert nach /Library/Audio/Plug-Ins/VST3 und /Library/Audio/Plug-Ins/Components.
Entfernen: diese beiden Dateien "S-mulator.vst3" und "S-mulator.component" loeschen.
X

echo "== 4/4 DMG =="
DMG="$OUT/S-mulator_$VER.dmg"
rm -f "$DMG"
hdiutil create -volname "S-mulator" -srcfolder "$STAGE" -ov -format UDZO "$DMG"
echo "Fertig: $DMG"
