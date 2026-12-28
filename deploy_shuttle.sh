#!/bin/bash
set -e
cd /Users/rasmus/Desktop/GitHub/ContemPlate300
VER="${1#v}"
[ -z "$VER" ] && exit 1
python3 -c "import pathlib, re; [p.write_text(re.sub(r'(?:[689]|1[0-9])\.\d+\.\d+', '$VER', p.read_text())) for p in map(pathlib.Path, ['PluginEditor.cpp','rpi_headless/HeadlessMain.cpp','rpi_headless/index.html'])]"
git add -A && git commit -m "v$VER" || true
tar czf - engines/ PluginProcessor.h PluginProcessor.cpp PluginEditor.h PluginEditor.cpp rpi_headless/HeadlessMain.cpp rpi_headless/index.html rpi_headless/tank.html | ssh rasmus@192.168.1.190 "tar xzf - -C /home/rasmus/lexicon300/ && cmake --build /home/rasmus/lexicon300/build_shuttle -j4 && cp -f /home/rasmus/lexicon300/build_shuttle/lexicon300-headless_artefacts/Release/lexicon300-headless /home/rasmus/lexicon300/lexicon300-headless.new && mv -f /home/rasmus/lexicon300/lexicon300-headless.new /home/rasmus/lexicon300/lexicon300-headless && sudo systemctl restart lexicon300"
