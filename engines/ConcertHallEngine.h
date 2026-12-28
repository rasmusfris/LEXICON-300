#pragma once
#include "RandomHallEngine.h"

struct ConcertHallEngine : public RandomHallEngine {
    void process (float* c0, float* c1, const float* r1, int n, int ch, Params p, float& pL, float& pR) {
        p.concertMode = true;
        RandomHallEngine::process (c0, c1, r1, n, ch, p, pL, pR);
    }
};
