#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include "../engines/RandomHallEngine.h"

struct PresetSpec { const char* name; float rtim, shpe, sprd, size, roll, bass, xovr, tdcy, diff, spin, wand; };

int main() {
    const double sr = 48000.0;
    const std::vector<PresetSpec> hallPresets = {
        {"P101 LARGE HALL",    2.00f, 120.0f, 157.0f, 37.1f, 6961.0f, 1.20f, 200.0f, 7112.0f, 65.0f, 38.0f, 10100.0f},
        {"P102 MEDIUM HALL",   1.70f, 100.0f,  97.0f, 29.3f, 6300.0f, 1.20f, 200.0f, 4400.0f, 68.0f, 33.0f,  8016.0f},
        {"P103 SMALL HALL",    1.10f,  70.0f,  64.0f, 23.6f, 7500.0f, 1.20f, 200.0f, 5500.0f, 65.0f, 28.0f,  6762.0f},
        {"P104 CHURCH",        4.00f,  82.0f, 226.0f, 38.8f, 4000.0f, 1.50f, 900.0f, 2900.0f, 70.0f, 40.0f, 10100.0f},
        {"P105 ROOMS",         0.70f,  52.0f,  82.0f, 19.1f, 6600.0f, 1.20f, 500.0f, 3600.0f, 65.0f, 38.0f,  6258.0f},
        {"P108 LIVEDRUMROOM",  1.00f, 168.0f,  11.0f, 18.6f, 8200.0f, 0.80f, 265.0f, 7500.0f, 18.0f, 34.0f, 11348.0f},
        {"P114 SYNTH HALL",    3.70f,   0.0f,   0.0f, 22.0f, 4800.0f, 0.60f, 400.0f, 5500.0f, 99.0f, 30.0f,   147.0f},
        {"P115 DANCE HALL",    1.40f, 135.0f, 129.0f, 20.3f, 8500.0f, 1.20f, 1400.0f, 7500.0f, 98.0f, 18.0f, 4410.0f}
    };

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "=== C++ RandomHallEngine Full Preset & Parameter Audit ===\n";
    int fails = 0;

    for (const auto& pr : hallPresets) {
        const int N = static_cast<int>(sr * std::max(2.0f, pr.rtim * 1.6f));
        RandomHallEngine eng;
        eng.prepare(sr);
        RandomHallEngine::Params p{};
        p.sizeM = pr.size; p.rlvlDb = 0.0f; p.rtimS = pr.rtim; p.bassMult = pr.bass; p.tdcyHz = pr.tdcy;
        p.shpeV = pr.shpe; p.sprdV = pr.sprd; p.diffP = pr.diff; p.spinP = pr.spin; p.wandUs = pr.wand;
        p.rollHz = pr.roll; p.xovrHz = pr.xovr; p.mixV = 1.0f; p.killDry = true;
        p.lvl1Db = p.lvl2Db = p.lvl3Db = p.lvl4Db = -48.0f;

        std::vector<float> L(N, 0.0f), R(N, 0.0f);
        L.at(0) = 1.0f; R.at(0) = 1.0f;
        float pkL = 0.0f, pkR = 0.0f;
        eng.process(L.data(), R.data(), R.data(), N, 2, p, pkL, pkR);

        double totE = 0.0;
        const int startIdx = static_cast<int>(sr * 0.11);
        for (int i = startIdx; i < N; ++i) totE += double(L.at(i)) * double(L.at(i));
        double remE = totE;
        int idx5 = -1, idx35 = -1;
        for (int i = startIdx; i < N; ++i) {
            double db = 10.0 * std::log10(std::max(remE / totE, 1e-15));
            if (idx5 < 0 && db < -5.0) idx5 = i;
            if (idx35 < 0 && db < -35.0) { idx35 = i; break; }
            remE -= double(L.at(i)) * double(L.at(i));
        }
        double rt60 = (idx35 > idx5 && idx5 >= 0) ? 2.0 * (double(idx35 - idx5) / sr) : -1.0;

        double num = 0.0, denL = 0.0, denR = 0.0;
        for (int i = startIdx; i < int(sr * 1.11); ++i) {
            num += double(L.at(i)) * double(R.at(i));
            denL += double(L.at(i)) * double(L.at(i));
            denR += double(R.at(i)) * double(R.at(i));
        }
        double corr = num / std::sqrt(denL * denR + 1e-18);
        bool ok = std::isfinite(rt60) && rt60 > 0.10 && pkL > 0.005f && pkL < 1.0f;
        if (!ok) ++fails;
        std::cout << "  " << std::left << std::setw(18) << pr.name
                  << " | target=" << pr.rtim << "s -> RT60=" << rt60 << "s"
                  << " | Corr=" << std::showpos << corr << std::noshowpos
                  << " | Pk=" << pkL << " -> " << (ok ? "PASS" : "FAIL") << "\n";
    }
    // Kontinuerlig -6 dBFS signaltest (fanger skrat/overstyring ved musik/tale)
    {
        RandomHallEngine eng;
        eng.prepare(sr);
        RandomHallEngine::Params p{};
        p.sizeM = 37.1f; p.rtimS = 2.00f; p.bassMult = 1.20f; p.tdcyHz = 7112.0f;
        p.shpeV = 120.0f; p.sprdV = 157.0f; p.diffP = 65.0f; p.spinP = 38.0f; p.wandUs = 10100.0f;
        p.rollHz = 6961.0f; p.xovrHz = 200.0f; p.mixV = 1.0f; p.killDry = true;
        p.lvl1Db = p.lvl2Db = p.lvl3Db = p.lvl4Db = -48.0f;
        const int M = 48000;
        std::vector<float> cL(M), cR(M);
        for (int i = 0; i < M; ++i) {
            float s = 0.25f * std::sin(2.0f * 3.14159265f * 440.0f * i / float(sr))
                    + 0.25f * std::sin(2.0f * 3.14159265f * 1320.0f * i / float(sr));
            cL[size_t(i)] = s; cR[size_t(i)] = s;
        }
        float pkL = 0.0f, pkR = 0.0f;
        eng.process(cL.data(), cR.data(), cR.data(), M, 2, p, pkL, pkR);
        bool clean = std::isfinite(pkL) && pkL > 0.02f && pkL < 0.98f;
        if (!clean) ++fails;
        std::cout << "  CONTINUOUS -6dBFS   | PeakL=" << pkL << " PeakR=" << pkR << " -> " << (clean ? "PASS" : "FAIL") << "\n";
    }
    // 10-sekunders bredbånds hvid-støj + stilheds-henfaldstest (fanger al resonans og selvsving)
    {
        RandomHallEngine eng;
        eng.prepare(sr);
        RandomHallEngine::Params p{};
        p.sizeM = 37.1f; p.rtimS = 2.00f; p.bassMult = 1.20f; p.tdcyHz = 7112.0f;
        p.shpeV = 120.0f; p.sprdV = 157.0f; p.diffP = 65.0f; p.spinP = 38.0f; p.wandUs = 10100.0f;
        p.rollHz = 6961.0f; p.xovrHz = 200.0f; p.mixV = 1.0f; p.killDry = true;
        p.lvl1Db = p.lvl2Db = p.lvl3Db = p.lvl4Db = -48.0f;
        const int M = 480000; // 10 sekunder @ 48 kHz
        std::vector<float> nL(M, 0.0f), nR(M, 0.0f);
        uint32_t seed = 123456789u;
        for (int i = 0; i < 240000; ++i) { // 5 sek hvid støj (-12 dBFS)
            seed = seed * 1664525u + 1013904223u;
            float r1 = (float(int32_t(seed)) / 2147483648.0f) * 0.25f;
            seed = seed * 1664525u + 1013904223u;
            float r2 = (float(int32_t(seed)) / 2147483648.0f) * 0.25f;
            nL[size_t(i)] = r1; nR[size_t(i)] = r2;
        }
        float pkL = 0.0f, pkR = 0.0f;
        eng.process(nL.data(), nR.data(), nR.data(), M, 2, p, pkL, pkR);
        double rmsNoise = 0.0, rmsTailEnd = 0.0;
        for (int i = 48000; i < 240000; ++i) rmsNoise += double(nL[size_t(i)])*nL[size_t(i)] + double(nR[size_t(i)])*nR[size_t(i)];
        for (int i = 432000; i < 480000; ++i) rmsTailEnd += double(nL[size_t(i)])*nL[size_t(i)] + double(nR[size_t(i)])*nR[size_t(i)];
        rmsNoise = std::sqrt(rmsNoise / (192000.0 * 2.0));
        rmsTailEnd = std::sqrt(rmsTailEnd / (48000.0 * 2.0));
        bool stable = std::isfinite(pkL) && pkL < 0.85f && rmsNoise > 0.01f && rmsTailEnd < (rmsNoise * 0.02);
        if (!stable) ++fails;
        std::cout << "  NOISE 10s STABILITY | Pk=" << pkL << " RmsWet=" << rmsNoise << " EndTail=" << rmsTailEnd << " -> " << (stable ? "PASS" : "FAIL") << "\n";
    }
    // 60-sekunders stress- & parameter-sweep-test (extremer af SIZE, RTIM, SPIN, WAND, DIFF)
    {
        RandomHallEngine eng;
        eng.prepare(sr);
        RandomHallEngine::Params p{};
        p.bassMult = 1.50f; p.tdcyHz = 12000.0f; p.shpeV = 200.0f; p.sprdV = 250.0f;
        p.rollHz = 12000.0f; p.xovrHz = 200.0f; p.mixV = 1.0f; p.killDry = true;
        p.lvl1Db = p.lvl2Db = p.lvl3Db = p.lvl4Db = -48.0f;
        const int blk = 512;
        std::vector<float> bL(blk), bR(blk);
        uint32_t seed = 987654321u;
        float maxPk = 0.0f;
        double finalTailRms = 0.0;
        const int totalBlocks = (48000 * 60) / blk; // 60 sekunder
        for (int b = 0; b < totalBlocks; ++b) {
            float tSec = float(b * blk) / 48000.0f;
            bool activeSignal = (tSec < 40.0f); // 45s dynamisk burst-lyd, derefter 15s stilhed
            p.sizeM = (b % 200 < 100) ? 39.4f : 8.0f;
            p.rtimS = (b % 300 < 150) ? 4.5f : 0.4f;
            p.diffP = (b % 160 < 80) ? 99.0f : 10.0f;
            p.spinP = 99.0f;
            p.wandUs = 37100.0f;
            for (int i = 0; i < blk; ++i) {
                if (activeSignal && ((b % 12) < 4)) {
                    seed = seed * 1664525u + 1013904223u;
                    bL[size_t(i)] = (float(int32_t(seed)) / 2147483648.0f) * 0.35f;
                    seed = seed * 1664525u + 1013904223u;
                    bR[size_t(i)] = (float(int32_t(seed)) / 2147483648.0f) * 0.35f;
                } else {
                    bL[size_t(i)] = 0.0f;
                    bR[size_t(i)] = 0.0f;
                }
            }
            float pkL = 0.0f, pkR = 0.0f;
            eng.process(bL.data(), bR.data(), bR.data(), blk, 2, p, pkL, pkR);
            maxPk = std::max(maxPk, std::max(pkL, pkR));
            if (tSec >= 58.0f) {
                for (int i = 0; i < blk; ++i)
                    finalTailRms += double(bL[size_t(i)])*bL[size_t(i)] + double(bR[size_t(i)])*bR[size_t(i)];
            }
        }
        finalTailRms = std::sqrt(finalTailRms / (48000.0 * 2.0 * 2.0));
        bool ok = std::isfinite(maxPk) && maxPk < 0.95f && finalTailRms < 0.002;
        if (!ok) ++fails;
        std::cout << "  STRESS 60s & SWEEP  | MaxPk=" << maxPk << " Final2sRms=" << finalTailRms << " -> " << (ok ? "PASS" : "FAIL") << "\n";
    }
    return fails == 0 ? 0 : 1;
}
