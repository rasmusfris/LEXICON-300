#!/usr/bin/env bash
set -euo pipefail

VER="${1:-9.8.09}"
HOST="rasmus@192.168.1.190"
REMOTE_DIR="/home/rasmus/lexicon300"

echo "=== [1/4] C++ 11-Trins DSP Kædetest (-Wall -Wextra -Werror) ==="
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -I. -I/tmp tests/dsp_audit.cpp -o /tmp/dsp_audit
/tmp/dsp_audit

echo "=== [2/4] Opdaterer version til $VER ==="
python3 -c "
import re, sys
v = sys.argv[1]
for p in ['rpi_headless/CMakeLists.txt', 'rpi_headless/HeadlessMain.cpp', 'rpi_headless/index.html']:
    t = open(p).read()
    t = re.sub(r'9\.[0-9]+\.[0-9]+', v, t)
    open(p, 'w').write(t)
" "$VER"

echo "=== [3/4] Git Commit & Push ==="
git add -A
if ! git diff --cached --quiet; then
    git commit -m "feat(asic): 11/11 PASS calibrated 96-step U22 RandomHall VM v$VER"
    git push origin main &
fi

echo "=== [4/4] Ren Deploy til Shuttle DS77U ($HOST) ==="
scp -q PluginProcessor.h engines/*.h "$HOST:$REMOTE_DIR/engines/"
scp -q rpi_headless/CMakeLists.txt rpi_headless/HeadlessMain.cpp rpi_headless/index.html "$HOST:$REMOTE_DIR/rpi_headless/"

ssh "$HOST" "cd $REMOTE_DIR && cp rpi_headless/index.html index.html && cmake --build build_shuttle --target lexicon300-headless -j4 && rm -f $REMOTE_DIR/lexicon300-headless && cp build_shuttle/lexicon300-headless_artefacts/Release/lexicon300-headless $REMOTE_DIR/lexicon300-headless && killall -9 lexicon300-headless jackd 2>/dev/null || true; sleep 10 && curl -s http://127.0.0; echo ''"
wait || true
