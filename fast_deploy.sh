#!/bin/bash
set -e
COPYFILE_DISABLE=1 tar czf - engines/ | ssh rasmus@192.168.1.190 "tar xzf - -C /home/rasmus/lexicon300/ && cmake --build /home/rasmus/lexicon300/build_shuttle -j4 && cp -f /home/rasmus/lexicon300/build_shuttle/lexicon300-headless_artefacts/Release/lexicon300-headless /home/rasmus/lexicon300/lexicon300-headless.new && mv -f /home/rasmus/lexicon300/lexicon300-headless.new /home/rasmus/lexicon300/lexicon300-headless && sudo systemctl restart lexicon300"
echo "Hurtig deploy færdig!"
