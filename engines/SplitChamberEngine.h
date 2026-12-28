#pragma once
#include "RandomHallEngine.h"
struct SplitChamberEngine : public RandomHallEngine {
    void process(float* c0, float* c1, const float* r1, int n, int ch, Params p, float& pL, float& pR) {
        p.concertMode = false;
        p.sizeM = std::max(6.5f, p.sizeM * 0.80f);
        p.sprdV = std::min(255.0f, p.sprdV * 1.18f + 16.0f);
        p.spinP = p.spinP * 0.55f;
        p.wandUs = std::min(24000.0f, p.wandUs * 0.50f);
        RandomHallEngine::process(c0, c1, r1, n, ch, p, pL, pR);
    }
};
