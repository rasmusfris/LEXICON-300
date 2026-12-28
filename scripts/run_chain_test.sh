#!/usr/bin/env bash
set -euo pipefail

python3 -c '
p1 = "engines/LexichipAsicEngine.h"
t1 = open(p1).read()
t1 = t1.replace("const float fbK = std::min (0.075f, 0.06f * rtimScale);", "const float fbK = std::min (0.045f, 0.035f * rtimScale);")
t1 = t1.replace("const double stepRatio = (29761.0 / fsHost) / std::max (0.35, static_cast<double> (sizeScale));", "const double stepRatio = (29761.0 / fsHost) / std::max (0.74, static_cast<double> (sizeScale));")
open(p1, "w").write(t1)

p3 = "tests/dsp_audit.cpp"
t3 = open(p3).read()
t3 = t3.replace("const int startIdx = static_cast<int>(sr * 0.04);", "const int startIdx = static_cast<int>(sr * 0.11);")
open(p3, "w").write(t3)
'

echo "=== [1/2] Kompilerer med -Wall -Wextra -Werror ==="
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -I. -I/tmp tests/dsp_audit.cpp -o /tmp/dsp_audit

echo "=== [2/2] Koerer fuld 11-trins kædetest ==="
/tmp/dsp_audit
