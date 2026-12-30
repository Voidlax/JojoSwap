#!/bin/bash
# The zip people get. Build first.
set -e
cd "$(dirname "$0")"
V=${1:-0.9.3}
Z=dist/zip
rm -rf $Z dist/JojoSwap-$V.zip
mkdir -p $Z/plugins/JojoSwap $Z/mods/stream/jojo $Z/mods/textures/jojo $Z/licenses
cp build/cm/Release/JojoSwap.asi $Z/plugins/
cp -r build/pack/*/ $Z/plugins/JojoSwap/
cp assets/subtitles.ttf assets/tbc.png $Z/plugins/JojoSwap/
cp build/stream/*.zdd build/stream/loading/*.ztd $Z/mods/stream/jojo/
cp build/textures/*.dgtex $Z/mods/textures/jojo/
cp README.md CHANGELOG.md LICENSE $Z/
cp licenses/*.txt $Z/licenses/
cp SDK/LICENSE-vicehook $Z/licenses/ViceHook-MIT.txt
cp SDK/LICENSE-nativedb $Z/licenses/NativeDB-CC-BY.txt
python -c "import shutil; shutil.make_archive('dist/JojoSwap-$V', 'zip', '$Z')"
rm -rf $Z
ls -la dist/JojoSwap-$V.zip
