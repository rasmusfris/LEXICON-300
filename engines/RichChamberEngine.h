#pragma once
#include "RandomHallEngine.h"
struct RichChamberEngine : public RandomHallEngine {
    void process(float* c0, float* c1, const float* r1, int n, int ch, Params p, float& pL, float& pR) {
        p.concertMode = true;
        p.sizeM = std::max(6.0f, p.sizeM * 0.76f);
        p.spinP = p.spinP * 0.50f;
        p.wandUs = std::min(20000.0f, p.wandUs * 0.45f);
        RandomHallEngine::process(c0, c1, r1, n, ch, p, pL, pR);
    }
};
