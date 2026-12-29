#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "LexiconModSubroutine.h"
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <sstream>

struct HallTankConfig {
    float spinHzMult = 0.2734375f, spinSamples = 6.5f, wandScale = 3.50f, sinWanderMix = 0.65f;
    float tdcyScale = 1.00f, rollScale = 1.00f, roll2PoleMix = 0.10f;
    float sprdBase = 0.85f, sprdSpan = 0.25f, bloomGain = 0.55f;
    float gApC = 0.50f, gApB = 0.50f, inDrive = 1.00f, outGain = 1.00f;
    float midDipDb = 0.0f, airShelfDb = 0.0f, spinDepth = 0.375f;
    float plateSizeBase = 108.0f / 256.0f, plateSizeSpan = 189.0f / 256.0f, plateRollScale = 1.65f;
    float plateEarlyGain = 2.45f, plateSprdBase = 0.20f, plateSprdSpan = 3.35f, plateOutGain = 0.42f;
    float ambSizeQ8 = 174.0f / 256.0f, ambRtimQ8 = 200.0f / 256.0f, ambTdcyQ8 = 56.0f / 256.0f;
    float ambTailMixQ8 = 174.0f / 256.0f, ambReflMixQ8 = 320.0f / 256.0f, ambRollScale = 1.85f;
    static HallTankConfig& global() { static HallTankConfig c; return c; }
    void resetDefaults() { *this = HallTankConfig{}; }
    template <typename Fn> void forEachParam (Fn&& fn) {
        fn("spinHzMult", spinHzMult); fn("spinSamples", spinSamples); fn("wandScale", wandScale); fn("sinWanderMix", sinWanderMix); fn("spinDepth", spinDepth);
        fn("tdcyScale", tdcyScale); fn("rollScale", rollScale); fn("roll2PoleMix", roll2PoleMix);
        fn("sprdBase", sprdBase); fn("sprdSpan", sprdSpan); fn("bloomGain", bloomGain);
        fn("gApC", gApC); fn("gApB", gApB); fn("inDrive", inDrive); fn("outGain", outGain);
        fn("midDipDb", midDipDb); fn("airShelfDb", airShelfDb);
        fn("plateSizeBase", plateSizeBase); fn("plateSizeSpan", plateSizeSpan); fn("plateRollScale", plateRollScale);
        fn("plateEarlyGain", plateEarlyGain); fn("plateSprdBase", plateSprdBase); fn("plateSprdSpan", plateSprdSpan); fn("plateOutGain", plateOutGain);
        fn("ambSizeQ8", ambSizeQ8); fn("ambRtimQ8", ambRtimQ8); fn("ambTdcyQ8", ambTdcyQ8);
        fn("ambTailMixQ8", ambTailMixQ8); fn("ambReflMixQ8", ambReflMixQ8); fn("ambRollScale", ambRollScale);
    }
    bool setByName (const std::string& k, float v) { bool ok = false; forEachParam ([&](const std::string& n, float& r) { if (n == k) { r = v; ok = true; } }); return ok; }
    void saveToFile (const std::string& p = "/home/rasmus/lexicon300/tank_config.txt") { std::ofstream f (p); if (f) forEachParam ([&](const std::string& n, float& r) { f << n << " " << r << "\n"; }); }
    void loadFromFile (const std::string& p = "/home/rasmus/lexicon300/tank_config.txt") { std::ifstream f (p); std::string k; float v = 0.0f; while (f >> k >> v) setByName (k, v); }
    std::string toJson() { std::ostringstream ss; ss << "{"; bool first = true; forEachParam ([&](const std::string& n, float& r) { if (!first) ss << ","; first = false; ss << "\"" << n << "\":" << r; }); ss << "}"; return ss.str(); }
};

class RandomHallEngine {
public:
    struct Params {
        float sizeM, rtimS, bassMult, tdcyHz, shpeV, sprdV, diffP, spinP, wandUs, rollHz, xovrHz, pdlyMs, rlvlDb, shlfDb, mixV, inLvlDb;
        bool link, killDry;
        float dly1Ms, lvl1Db, dly2Ms, lvl2Db, dly3Ms, lvl3Db, fbk3Pct, dly4Ms, lvl4Db, fbk4Pct; bool concertMode = false;
        float ddlyMs = 0.0f;
    };
    std::string getDiagJson() const { return "{}"; }
    void prepare (double sampleRate) {
        HallTankConfig::global().loadFromFile();
        fs = std::max (8000.0, sampleRate);
        const float sr = static_cast<float> (fs);
        preDelayL.resize (static_cast<int> (sr * 1.05f) + 64); preDelayR.resize (static_cast<int> (sr * 1.05f) + 64);
        echo1.resize (static_cast<int> (sr * 2.05f) + 64); echo2.resize (static_cast<int> (sr * 2.05f) + 64);
        echo3.resize (static_cast<int> (sr * 2.05f) + 64); echo4.resize (static_cast<int> (sr * 2.05f) + 64);
        for (size_t i = 0; i < 4; ++i) { inDiffL[i].resize (1024); inDiffR[i].resize (1024); }
        for (size_t b = 0; b < 2; ++b) {
            apC[b].resize (8192); outAp[b].resize (1024); apB[b].resize (8192); apA[b].resize (8192);
            dC[b].resize (32768); dB[b].resize (32768); dA[b].resize (32768); outAp2[b].resize (1024);
            lp1[b] = lp2[b] = lp3[b] = low[b] = cfb[b] = dcX[b] = dcY[b] = 0.0f;
        }
        modSub.reset(); shlfL = shlfR = roll1L = roll1R = roll2L = roll2R = 0.0f;
        aaL1 = aaL2 = aaL3 = aaR1 = aaR2 = aaR3 = inPrevL = inPrevR = outLpL = outLpR = 0.0f;
        outHistL.fill (0.0f); outHistR.fill (0.0f); mcPhase = 0.0;
    }
    void process (float* ch0, float* ch1, const float* read1, int numSamples, int totalOutCh, const Params& p, float& outPeakL, float& outPeakR) {
        static constexpr std::array<uint16_t, 51> kRomDiff {{
            3, 1545, 2830, 4372, 5657, 7198, 8483, 9768, 11053, 12338, 13367, 14651, 15936, 16964, 17992, 19021, 20305,
            21333, 22360, 23132, 24160, 25188, 25959, 26987, 27758, 28785, 29556, 30328, 31099, 31870, 32641, 33412, 34182,
            34953, 35468, 36238, 37009, 37523, 38294, 38808, 39323, 40093, 40607, 41121, 41635, 42406, 42920, 43434, 43948, 44205, 44544
        }};
        static constexpr std::array<uint16_t, 100> kRomCurve {{
            1, 515, 1029, 1543, 2057, 2571, 3085, 3599, 4113, 4627, 5141, 5655, 6169, 6683, 7197, 7711, 8225, 8738, 8996, 9510,
            10024, 10538, 11052, 11566, 12080, 12594, 12851, 13365, 13879, 14393, 14907, 15164, 15678, 16192, 16706, 16963, 17477,
            17991, 18248, 18762, 19275, 19533, 20047, 20304, 20818, 21075, 21589, 21846, 22360, 22617, 23131, 23388, 23901, 24159,
            24416, 24929, 25186, 25444, 25701, 26214, 26471, 26728, 26986, 27243, 27500, 27757, 28014, 28271, 28528, 28785, 29042,
            29298, 29555, 29812, 30069, 30070, 30326, 30583, 30584, 30840, 31097, 31098, 31354, 31355, 31611, 31612, 31868, 31869,
            32125, 32125, 32126, 32382, 32382, 32382, 32383, 32639, 32639, 32639, 32639, 32639
        }};
        auto lookupDiff = [&](float pct) {
            const float f = juce::jlimit (0.0f, 50.0f, pct * 0.5f);
            const size_t i0 = static_cast<size_t> (f), i1 = std::min<size_t> (50, i0 + 1);
            const float frac = f - static_cast<float> (i0);
            return ((1.0f - frac) * kRomDiff[i0] + frac * kRomDiff[i1]) / 65536.0f;
        };
        auto lookupCurve = [&](float v255) {
            const float f = juce::jlimit (0.0f, 99.0f, (v255 / 255.0f) * 99.0f);
            const size_t i0 = static_cast<size_t> (f), i1 = std::min<size_t> (99, i0 + 1);
            const float frac = f - static_cast<float> (i0);
            return ((1.0f - frac) * kRomCurve[i0] + frac * kRomCurve[i1]) / 32639.0f;
        };
        const auto& cfg = HallTankConfig::global();
        const double hostFs = std::max (8000.0, fs);
        constexpr double kLexMasterClock = 29761.0;
        const double mcStep = 1.0;
        const float cAntiAlias = 1.0f - std::exp (-6.28318530718f * 13400.0f / static_cast<float> (hostFs));
        const float sr = static_cast<float>(hostFs), lex = sr / 29761.0f, twoPi = 6.28318530718f, invSr = 1.0f / sr;
        const float inGain = juce::Decibels::decibelsToGain (p.inLvlDb);
        const float effRtim = p.link ? juce::jlimit (0.05f, 60.49f, p.rtimS * (0.65f + 0.35f * (p.sizeM / 37.1f))) : juce::jmax (0.05f, p.rtimS);
        const float sizeScale = juce::jlimit (0.15f, 1.50f, p.sizeM / 37.1f) * (1024.0f / 256.0f) * lex * (p.concertMode ? 1.12f : 1.0f);
        const float diffNorm = juce::jlimit (0.0f, 1.0f, lookupDiff (p.diffP) * (360.0f / 256.0f));
        const float shpeNorm = lookupCurve (p.shpeV), rawSprd = lookupCurve (p.sprdV);
        const float sprdNorm = p.link ? juce::jlimit (0.0f, 1.0f, rawSprd * (0.60f + 0.40f * (p.sizeM / 37.1f))) : rawSprd;
        const float wandNorm = juce::jlimit (0.0f, 1.0f, p.wandUs / 37100.0f);
        const float xovrCoeff = 1.0f - std::exp (-twoPi * juce::jlimit (40.0f, 4000.0f, p.xovrHz) * invSr);
        const float a_d = std::exp (-twoPi * juce::jlimit (400.0f, sr * 0.45f, p.tdcyHz * cfg.tdcyScale) * invSr);
        const float rollCoeff = 1.0f - std::exp (-twoPi * juce::jlimit (100.0f, sr * 0.48f, p.rollHz * cfg.rollScale) * invSr);
        const float shlfCoeff = 1.0f - std::exp (-twoPi * 2400.0f * invSr);
        const float shlfAtt = (p.shlfDb <= -47.5f) ? 1.0f : (1.0f - juce::Decibels::decibelsToGain (juce::jlimit (-48.0f, 0.0f, p.shlfDb)));
        const float rlvlGain = (p.rlvlDb <= -47.5f) ? 0.0f : juce::Decibels::decibelsToGain (juce::jlimit (-48.0f, 12.0f, p.rlvlDb));
        const float loopSec = ((215.0f + 285.0f + 228.0f + 372.0f + 129.0f + 601.0f + 338.0f + 428.0f + 226.0f + 477.0f + 117.0f + 766.0f) * 0.5f) * sizeScale / sr;
        const float effDcy = std::max (0.08f, effRtim);
        const float gDecay = std::min (0.985f, std::pow (10.0f, (-3.0f * loopSec) / effDcy));
        const float gDecayLow = std::min (0.990f, std::pow (10.0f, (-3.0f * loopSec) / std::max (0.08f, effDcy * p.bassMult)));
        const float pdlySamp = juce::jlimit (1.0f, sr * 0.60f, p.pdlyMs * 0.001f * sr);
        const float d1Samp = juce::jlimit (1.0f, sr * 0.60f, p.dly1Ms * 0.001f * sr), d2Samp = juce::jlimit (1.0f, sr * 0.60f, p.dly2Ms * 0.001f * sr);
        const float d3Samp = juce::jlimit (1.0f, sr * 2.50f, p.dly3Ms * 0.001f * sr), d4Samp = juce::jlimit (1.0f, sr * 2.50f, p.dly4Ms * 0.001f * sr);
        const float g1 = p.lvl1Db <= -95.0f ? 0.0f : juce::Decibels::decibelsToGain (p.lvl1Db), g2 = p.lvl2Db <= -95.0f ? 0.0f : juce::Decibels::decibelsToGain (p.lvl2Db);
        const float g3 = p.lvl3Db <= -95.0f ? 0.0f : juce::Decibels::decibelsToGain (p.lvl3Db), g4 = p.lvl4Db <= -95.0f ? 0.0f : juce::Decibels::decibelsToGain (p.lvl4Db);
        const float fbk3 = juce::jlimit (-0.95f, 0.95f, p.fbk3Pct * 0.01f), fbk4 = juce::jlimit (-0.95f, 0.95f, p.fbk4Pct * 0.01f);
        static constexpr std::array<std::array<float, 4>, 2> kInD {{ {{ 45.0f, 74.0f, 156.0f, 241.0f }}, {{ 39.0f, 61.0f, 169.0f, 259.0f }} }};
        static constexpr std::array<float, 4> kInG {{ 0.625f, -0.750f, -0.658f, 0.687f }};
        static constexpr std::array<float, 2> kApC {{ 215.0f, 338.0f }}, kDC {{ 285.0f, 428.0f }};
        static constexpr std::array<float, 2> kApB {{ 228.0f, 226.0f }}, kDB {{ 372.0f, 477.0f }};
        static constexpr std::array<float, 2> kApA {{ 129.0f, 117.0f }}, kDA {{ 601.0f, 766.0f }};
        static constexpr std::array<std::array<float, 5>, 2> kTA {{ {{ 336.0f, 601.0f, 154.0f, 456.0f, 744.0f }}, {{ 412.0f, 766.0f, 205.0f, 567.0f, 944.0f }} }};
        static constexpr std::array<std::array<float, 5>, 2> kTB {{ {{ 65.0f, 372.0f, 833.0f, 218.0f, 616.0f }}, {{ 77.0f, 477.0f, 784.0f, 255.0f, 614.0f }} }};
        static constexpr std::array<std::array<float, 5>, 2> kTC {{ {{ 271.0f, 639.0f, 11.0f, 460.0f, 728.0f }}, {{ 243.0f, 605.0f, 77.0f, 428.0f, 752.0f }} }};
        static constexpr std::array<std::array<float, 5>, 2> kSA {{ {{ 1.0f, -1.0f, 1.0f, -1.0f, 1.0f }}, {{ -1.0f, 1.0f, -1.0f, 1.0f, -1.0f }} }};
        static constexpr std::array<std::array<float, 5>, 2> kSB {{ {{ 1.0f, -1.0f, 1.0f, -1.0f, 1.0f }}, {{ 1.0f, -1.0f, 1.0f, 1.0f, -1.0f }} }};
        static constexpr std::array<std::array<float, 5>, 2> kSC {{ {{ -1.0f, 1.0f, 1.0f, -1.0f, 1.0f }}, {{ 1.0f, -1.0f, -1.0f, 1.0f, 1.0f }} }};
        auto hermite4 = [](const std::array<float, 4>& y, float t) -> float {
            const float c0 = y[1], c1 = 0.5f * (y[2] - y[0]);
            const float c2 = y[0] - 2.5f * y[1] + 2.0f * y[2] - 0.5f * y[3];
            const float c3 = 0.5f * (y[3] - y[0]) + 1.5f * (y[1] - y[2]);
            return ((c3 * t + c2) * t + c1) * t + c0;
        };
        for (int n = 0; n < numSamples; ++n) {
            const float hostDryL = ch0[n], hostDryR = read1[n];
            aaL1 += cAntiAlias * (hostDryL - aaL1); aaL2 += cAntiAlias * (aaL1 - aaL2); aaL3 += cAntiAlias * (aaL2 - aaL3);
            aaR1 += cAntiAlias * (hostDryR - aaR1); aaR2 += cAntiAlias * (aaR1 - aaR2); aaR3 += cAntiAlias * (aaR2 - aaR3);
            mcPhase += mcStep;
            while (mcPhase >= 1.0) {
                mcPhase -= 1.0;
                const float frac = juce::jlimit (0.0f, 1.0f, static_cast<float> (mcPhase / mcStep));
                const float dryL = inPrevL + (aaL3 - inPrevL) * (1.0f - frac);
                const float dryR = inPrevR + (aaR3 - inPrevR) * (1.0f - frac);
                float dL = dryL * inGain * 0.5f, dR = dryR * inGain * 0.5f;
                for (size_t i = 0; i < 4; ++i) {
                    const float ddlyAdd = p.ddlyMs * 0.001f * sr * (0.15f + 0.10f * static_cast<float> (i));
                    const float g = kInG[i] * diffNorm;
                    const float rL = inDiffL[i].readLinear (kInD[0][i] * lex + ddlyAdd), vL = dL - g * rL; inDiffL[i].push (vL); dL = rL + g * vL;
                    const float rR = inDiffR[i].readLinear (kInD[1][i] * lex + ddlyAdd), vR = dR - g * rR; inDiffR[i].push (vR); dR = rR + g * vR;
                }
                preDelayL.push (dL); preDelayR.push (dR);
                const float pdL = preDelayL.readLinear (pdlySamp), pdR = preDelayR.readLinear (pdlySamp);
                const float inE_L = dryL * inGain, inE_R = dryR * inGain;
                const float e1 = echo1.readLinear (d1Samp); echo1.push (inE_L); const float e2 = echo2.readLinear (d2Samp); echo2.push (inE_R);
                const float e3 = echo3.readLinear (d3Samp); echo3.push (inE_L + e3 * fbk3); const float e4 = echo4.readLinear (d4Samp); echo4.push (inE_R + e4 * fbk4);
                const float echoL = (e1 * g1 * 0.24f + e3 * g3 * 0.82f), echoR = (e2 * g2 * 0.24f + e4 * g4 * 0.82f);
                const auto modOut = modSub.tickMasterClock (p.spinP, p.wandUs, cfg.spinDepth, cfg.wandScale, cfg.spinHzMult, hostFs);
                const float spMask = std::max (0.0f, 1.0f - 0.75f * wandNorm);
                const float m0 = modOut.wandDelaySampL + (modOut.spinGainL - 1.0f) * (1024.0f / 256.0f) * lex * spMask;
                const float m1 = modOut.wandDelaySampR + (modOut.spinGainR - 1.0f) * (1024.0f / 256.0f) * lex * spMask;
                const std::array<float, 2> wd {{ modOut.wandDelaySampL, modOut.wandDelaySampR }};
                const std::array<float, 2> sp {{ (modOut.spinGainL - 1.0f) * 4.0f * lex, (modOut.spinGainR - 1.0f) * 4.0f * lex }};
                const std::array<float, 2> fb {{ 0.70710678f * (cfb[0] + cfb[1]), 0.70710678f * (cfb[0] - cfb[1]) }};
                const std::array<float, 2> pd {{ pdL, pdR }};
                std::array<float, 2> earlyOut {{ 0.0f, 0.0f }}, tailOut {{ 0.0f, 0.0f }};
                const float tapScale = sizeScale * ((144.0f + 112.0f * sprdNorm) / 256.0f);
                for (size_t b = 0; b < 2; ++b) {
                    float fbs = fb[b];
                    low[b] += xovrCoeff * (fbs - low[b]);
                    fbs = low[b] * gDecayLow + (fbs - low[b]) * gDecay;
                    const float u = pd[b] + fbs;
                    const float rC = apC[b].readLinear (kApC[b] * sizeScale), vC = u + 0.50f * rC;
                    apC[b].push (vC); dC[b].push (rC - 0.50f * vC);
                    const float yC = dC[b].readLinear (kDC[b] * sizeScale + sp[b] + wd[b]);
                    lp1[b] = (1.0f - a_d) * yC + a_d * lp1[b];
                    const float rB = apB[b].readLinear (kApB[b] * sizeScale), vB = lp1[b] + 0.50f * rB;
                    apB[b].push (vB); dB[b].push (rB - 0.50f * vB);
                    const float yB = dB[b].readLinear (kDB[b] * sizeScale + wd[b] * 0.65f);
                    lp2[b] = (1.0f - a_d) * yB + a_d * lp2[b];
                    const float rA = apA[b].readLinear (kApA[b] * sizeScale), vA = lp2[b] - 0.59f * rA;
                    apA[b].push (vA); dA[b].push (rA + 0.59f * vA);
                    const float yA = dA[b].readLinear (kDA[b] * sizeScale - wd[b] * 0.45f);
                    lp3[b] = (1.0f - a_d) * yA + a_d * lp3[b];
                    const float dc = lp3[b] - dcX[b] + 0.9988f * dcY[b]; dcX[b] = lp3[b]; dcY[b] = dc;
                    cfb[b] = dc;
                    float sEarly = 0.0f, sTail = 0.0f;
                    for (size_t k = 0; k < 5; ++k) {
                        sEarly += kSC[b][k] * dC[b].readLinear (std::max(kTC[b][k] * tapScale * 0.25f, kTC[b][k] * tapScale + wd[b]));
                        sEarly += 0.65f * kSB[b][k] * dB[b].readLinear (std::max(kTB[b][k] * tapScale * 0.25f, kTB[b][k] * tapScale - wd[b]));
                        sTail  += 0.35f * kSB[b][k] * dB[b].readLinear (std::max(kTB[b][k] * tapScale * 0.25f, kTB[b][k] * tapScale - wd[b]));
                        sTail  += kSA[b][k] * dA[b].readLinear (std::max(kTA[b][k] * tapScale * 0.25f, kTA[b][k] * tapScale + wd[b]));
                    }
                    earlyOut[b] = sEarly * 0.25f; tailOut[b] = sTail * 0.25f;
                }
                const float mtScale = juce::jlimit (0.15f, 1.50f, p.sizeM / 37.1f) * lex;
                const float mtL = -0.58f * preDelayL.readLinear (pdlySamp + 455.0f * mtScale) + 0.52f * preDelayR.readLinear (pdlySamp + 741.0f * mtScale) + 0.46f * preDelayL.readLinear (pdlySamp + 1196.0f * mtScale) - 0.40f * preDelayR.readLinear (pdlySamp + 2559.0f * mtScale);
                const float mtR = -0.58f * preDelayR.readLinear (pdlySamp + 479.0f * mtScale) + 0.52f * preDelayL.readLinear (pdlySamp + 773.0f * mtScale) + 0.46f * preDelayR.readLinear (pdlySamp + 1250.0f * mtScale) - 0.40f * preDelayL.readLinear (pdlySamp + 3309.0f * mtScale);
                earlyOut[0] += mtL; earlyOut[1] += mtR;
                const float earlyG = (320.0f - 272.0f * shpeNorm) / 256.0f, tailG = (160.0f + 224.0f * shpeNorm) / 256.0f;
                const float eMid = 0.5f * (earlyOut[0] + earlyOut[1]) * earlyG, eSide = 0.5f * (earlyOut[0] - earlyOut[1]) * earlyG * (1.00f + 0.50f * sprdNorm);
                const float tMid = 0.5f * (tailOut[0] + tailOut[1]) * tailG, tSide = 0.5f * (tailOut[0] - tailOut[1]) * tailG * (cfg.sprdBase + cfg.sprdSpan * sprdNorm);
                const float rawL = (eMid + eSide) + (tMid + tSide), rawR = (eMid - eSide) + (tMid - tSide);
                const float spinMask = (1.0f - 0.75f * wandNorm) * (88.0f / 256.0f);
                const float sA = (modOut.spinGainL - 1.0f) * spinMask, sB = (modOut.spinGainR - 1.0f) * spinMask;
                const float tL = (rawL * (1.0f + sA) + rawR * sB) * cfg.bloomGain, tR = (rawR * (1.0f - sA) - rawL * sB) * cfg.bloomGain;
                shlfL += shlfCoeff * (tL - shlfL); shlfR += shlfCoeff * (tR - shlfR);
                const float revL = (tL - shlfAtt * (tL - shlfL)) * rlvlGain, revR = (tR - shlfAtt * (tR - shlfR)) * rlvlGain;
                roll1L += rollCoeff * (revL - roll1L); roll1R += rollCoeff * (revR - roll1R);
                const float tickWetL = roll1L * cfg.outGain * (512.0f / 256.0f) + echoL, tickWetR = roll1R * cfg.outGain * (512.0f / 256.0f) + echoR;
                outHistL[0] = outHistL[1]; outHistL[1] = outHistL[2]; outHistL[2] = outHistL[3]; outHistL[3] = tickWetL;
                outHistR[0] = outHistR[1]; outHistR[1] = outHistR[2]; outHistR[2] = outHistR[3]; outHistR[3] = tickWetR;
                inPrevL = aaL3; inPrevR = aaR3;
            }
            const float hFrac = static_cast<float> (mcPhase);
            const float rawWetL = outHistL[2] + (outHistL[3] - outHistL[2]) * hFrac;
            const float rawWetR = outHistR[2] + (outHistR[3] - outHistR[2]) * hFrac;
            outLpL += cAntiAlias * (rawWetL - outLpL); outLpR += cAntiAlias * (rawWetR - outLpR);
            const float wetL = outLpL, wetR = outLpR;
            const float dryMix = p.killDry ? 0.0f : (1.0f - p.mixV), wetMix = p.killDry ? 1.0f : p.mixV;
            const float oL = hostDryL * dryMix + wetL * wetMix, oR = hostDryR * dryMix + wetR * wetMix;
            ch0[n] = oL; if (totalOutCh > 1) ch1[n] = oR;
            outPeakL = std::max (outPeakL, std::abs (oL)); outPeakR = std::max (outPeakR, std::abs (oR));
        }
    }
private:
    struct DelayLine {
        std::vector<float> buf; size_t idx = 0;
        void resize (int n) { buf.assign (static_cast<size_t> (std::max (8, n)), 0.0f); idx = 0; }
        inline void push (float v) { buf[idx] = v; if (++idx >= buf.size()) idx = 0; }
        inline float readLinear (float d) const {
            const float maxD = static_cast<float> (buf.size() - 5);
            const float dc = juce::jlimit (2.0f, maxD, d);
            const int i0 = static_cast<int> (dc); const float f = dc - static_cast<float> (i0);
            const size_t sz = buf.size();
            const size_t p0 = (idx + sz - 1 - static_cast<size_t> (i0)) % sz;
            const size_t pm1 = (p0 + 1) % sz, p1 = (p0 + sz - 1) % sz, p2 = (p0 + sz - 2) % sz;
            const float y0 = buf[pm1], y1 = buf[p0], y2 = buf[p1], y3 = buf[p2];
            return (((0.5f * (y3 - y0) + 1.5f * (y1 - y2)) * f + (y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3)) * f + 0.5f * (y2 - y0)) * f + y1;
        }
    };
    double fs = 48000.0, mcPhase = 0.0;
    float aaL1 = 0.0f, aaL2 = 0.0f, aaL3 = 0.0f, aaR1 = 0.0f, aaR2 = 0.0f, aaR3 = 0.0f, inPrevL = 0.0f, inPrevR = 0.0f, outLpL = 0.0f, outLpR = 0.0f;
    std::array<float, 4> outHistL {{}}, outHistR {{}};
    DelayLine preDelayL, preDelayR, echo1, echo2, echo3, echo4;
    std::array<DelayLine, 4> inDiffL, inDiffR;
    std::array<DelayLine, 2> apC, apB, apA, dC, dB, dA, outAp, outAp2;
    std::array<float, 2> lp1 {{}}, lp2 {{}}, lp3 {{}}, low {{}}, cfb {{}}, dcX {{}}, dcY {{}};
    LexiconModSubroutine modSub;
    float shlfL = 0.0f, shlfR = 0.0f, roll1L = 0.0f, roll1R = 0.0f, roll2L = 0.0f, roll2R = 0.0f;
};
