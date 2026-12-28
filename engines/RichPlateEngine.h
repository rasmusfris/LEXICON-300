#pragma once
// ContemPlate300 v8.1.3 - Dedicated Rich Plate Engine (algoIdx == 0)
// Unlocked from legacy shared placeholder DSP and rebuilt as an authentic
// 2-tank cross-coupled Figure-8 Lexicon Plate topology.
#include <juce_audio_processors/juce_audio_processors.h>
#include "LexiconModSubroutine.h"
#include <vector>
#include <array>
#include <cmath>
#include "RandomHallEngine.h"

class RichPlateEngine {
public:
    using Params = RandomHallEngine::Params;
    void prepare (double sampleRate) {
        fs = std::max (8000.0, sampleRate);
        constexpr float sr = 29761.0f, lex = 1.0f;
        preDelayL.resize (static_cast<int> (sr * 1.05f) + 64); preDelayR.resize (static_cast<int> (sr * 1.05f) + 64);
        echo1.resize (static_cast<int> (sr * 2.05f) + 64); echo2.resize (static_cast<int> (sr * 2.05f) + 64);
        echo3.resize (static_cast<int> (sr * 2.85f) + 64); echo4.resize (static_cast<int> (sr * 2.85f) + 64);
        echo5.resize (static_cast<int> (sr * 2.85f) + 64); echo6.resize (static_cast<int> (sr * 2.85f) + 64);
        static constexpr std::array<float, 4> kInL {{ 142.0f, 107.0f, 379.0f, 277.0f }}, kInR {{ 149.0f, 113.0f, 397.0f, 293.0f }};
        for (size_t i = 0; i < 4; ++i) {
            inBaseL[i] = kInL[i] * lex; inBaseR[i] = kInR[i] * lex;
            inDiffL[i].resize (static_cast<int> (inBaseL[i] * 2.5f) + 64); inDiffR[i].resize (static_cast<int> (inBaseR[i] * 2.5f) + 64);
        }
        static constexpr std::array<float, 2> kAp1 {{ 672.0f, 908.0f }}, kDel1 {{ 4453.0f, 4217.0f }}, kAp2 {{ 1800.0f, 2656.0f }}, kDel2 {{ 3720.0f, 3163.0f }};
        for (size_t t = 0; t < 2; ++t) {
            baseAp1[t] = kAp1[t] * lex; baseDel1[t] = kDel1[t] * lex; baseAp2[t] = kAp2[t] * lex; baseDel2[t] = kDel2[t] * lex;
            ap1[t].resize (static_cast<int> (baseAp1[t] * 2.2f) + 128); del1[t].resize (static_cast<int> (baseDel1[t] * 2.2f) + 128);
            ap2[t].resize (static_cast<int> (baseAp2[t] * 2.2f) + 128); del2[t].resize (static_cast<int> (baseDel2[t] * 2.2f) + 128);
            crossState[t] = dampLow[t] = dampHigh[t] = dcX[t] = dcY[t] = 0.0f; modSub.reset();
        }
        inRollL = inRollR = airPreL = airPreR = bodyL = bodyR = shlfStateL = shlfStateR = 0.0f;
    }
    void process (float* ch0, float* ch1, const float* read1, int numSamples, int totalOutCh,
                  const Params& p, float fdb1Pct, float fdb2Pct,
                  float dly5Ms, float lvl5Db, float fdb5Pct,
                  float dly6Ms, float lvl6Db, float fdb6Pct,
                  float& outPeakL, float& outPeakR) {
        const auto& cfg = HallTankConfig::global();
        const double hostFs = std::max (8000.0, fs), mcStep = 29761.0 / hostFs;
        const float cAA = 1.0f - std::exp (-6.2831853f * 13400.0f / static_cast<float> (hostFs));
        constexpr float sr = 29761.0f, ms = 29.761f, lex = 1.0f;
        const float twoPi = juce::MathConstants<float>::twoPi, invSr = 1.0f / sr;
        const float inGain = juce::Decibels::decibelsToGain (p.inLvlDb);
        const float sizeNorm  = juce::jlimit (0.0f, 1.0f, (p.sizeM - 4.0f) / 35.4f);
        const float sizeScale = cfg.plateSizeBase + cfg.plateSizeSpan * sizeNorm;
        const float effRtim = p.link ? juce::jlimit (0.05f, 60.49f, p.rtimS * (0.65f + 0.35f * (p.sizeM / 29.8f))) : juce::jmax (0.05f, p.rtimS);
        const float diffNorm = juce::jlimit (0.0f, 1.0f, p.diffP / 99.0f), shpeNorm = juce::jlimit (0.0f, 1.0f, p.shpeV / 255.0f);
        const float rawSprd = juce::jlimit (0.0f, 1.0f, p.sprdV / 250.0f);
        const float sprdNorm = p.link ? juce::jlimit (0.0f, 1.0f, rawSprd * (0.60f + 0.40f * (p.sizeM / 29.8f))) : rawSprd;
        const float spinNorm = juce::jlimit (0.0f, 1.0f, p.spinP / 48.0f);

        const float rollCoeff = 1.0f - std::exp (-twoPi * juce::jlimit (100.0f, sr * 0.48f, p.rollHz * cfg.plateRollScale) * invSr);
        const float xovrCoeff = 1.0f - std::exp (-twoPi * juce::jlimit (80.0f, sr * 0.40f, p.xovrHz) * invSr);
        const float tdcyNorm  = juce::jlimit (0.0f, 1.0f, (p.tdcyHz - 500.0f) / 20700.0f);
        const float hfDamp    = 0.003f + 0.03f * (1.0f - tdcyNorm) * (1.0f - tdcyNorm);
        const float shlfCoeff = 1.0f - std::exp (-twoPi * 4200.0f * invSr), bodyCoeff = 1.0f - std::exp (-twoPi * 240.0f * invSr), randCoeff = 1.0f - std::exp (-twoPi * 3.1f * invSr);

        const float pdlySamp = juce::jlimit (1.0f, sr * 1.00f, p.pdlyMs * ms);
        const float d1Samp = juce::jlimit (1.0f, sr * 2.00f, p.dly1Ms * ms), d2Samp = juce::jlimit (1.0f, sr * 2.00f, p.dly2Ms * ms);
        const float d3Samp = juce::jlimit (1.0f, sr * 2.80f, p.dly3Ms * ms), d4Samp = juce::jlimit (1.0f, sr * 2.80f, p.dly4Ms * ms);
        const float d5Samp = juce::jlimit (1.0f, sr * 2.80f, dly5Ms * ms),   d6Samp = juce::jlimit (1.0f, sr * 2.80f, dly6Ms * ms);

        auto lvG = [](float db) { return db <= -47.5f ? 0.0f : juce::Decibels::decibelsToGain (juce::jlimit (-24.0f, 0.0f, db)); };
        const float g1 = (p.dly1Ms <= 0.5f) ? 0.0f : lvG (p.lvl1Db), g2 = (p.dly2Ms <= 0.5f) ? 0.0f : lvG (p.lvl2Db);
        const float g3 = (p.dly3Ms <= 0.5f) ? 0.0f : lvG (p.lvl3Db), g4 = (p.dly4Ms <= 0.5f) ? 0.0f : lvG (p.lvl4Db);
        const float g5 = (dly5Ms <= 0.5f)   ? 0.0f : lvG (lvl5Db),   g6 = (dly6Ms <= 0.5f)   ? 0.0f : lvG (lvl6Db);
        const float fdb1 = juce::jlimit (-0.60f, 0.60f, fdb1Pct * 0.01f), fdb2 = juce::jlimit (-0.60f, 0.60f, fdb2Pct * 0.01f);
        const float fdb5 = juce::jlimit (-0.93f, 0.93f, fdb5Pct * 0.01f), fdb6 = juce::jlimit (-0.93f, 0.93f, fdb6Pct * 0.01f);

        const float halfLoopSec   = juce::jmax (0.045f, 0.5f * (baseDel1[0] + baseDel2[0] + baseDel1[1] + baseDel2[1]) * 1.14f * sizeScale * invSr);
        const float decayGain     = (p.rtimS <= 0.005f) ? 0.0f : juce::jmin (0.9985f, std::pow (10.0f, -3.0f * halfLoopSec / effRtim));
        const float bassDecayGain = (p.rtimS <= 0.005f) ? 0.0f : juce::jmin (0.9990f, std::pow (10.0f, -3.0f * halfLoopSec / juce::jmax (0.08f, effRtim * std::pow (p.bassMult, 0.55f))));
        const float bassRatio     = (decayGain > 1e-5f) ? (bassDecayGain / decayGain) : 1.0f;
        const float rlvlGain = (p.rlvlDb <= -47.9f) ? 0.0f : juce::Decibels::decibelsToGain (p.rlvlDb);
        const float shlfAtt  = (p.shlfDb <= -47.5f) ? 1.0f : (1.0f - juce::Decibels::decibelsToGain (juce::jlimit (-48.0f, 0.0f, p.shlfDb)));

        static constexpr std::array<float, 4> kInGains {{ 0.74f, 0.74f, 0.65f, 0.65f }};
        const float modApCoeff = -0.72f, decApCoeff = 0.64f * (0.25f + 0.75f * diffNorm);
        const float tapL_b1_1 = 266.0f * lex * sizeScale, tapL_b1_2 = 2974.0f * lex * sizeScale, tapL_ap2b = 1913.0f * lex * sizeScale;
        const float tapL_b2_1 = 1996.0f * lex * sizeScale, tapL_a1_1 = 1990.0f * lex * sizeScale, tapL_ap2a = 187.0f * lex * sizeScale, tapL_a2_1 = 1066.0f * lex * sizeScale;
        const float tapR_a1_1 = 353.0f * lex * sizeScale, tapR_a1_2 = 3627.0f * lex * sizeScale, tapR_ap2a = 1228.0f * lex * sizeScale;
        const float tapR_a2_1 = 2673.0f * lex * sizeScale, tapR_b1_1 = 2111.0f * lex * sizeScale, tapR_ap2b = 335.0f * lex * sizeScale, tapR_b2_1 = 121.0f * lex * sizeScale;
        const float lateWeight = juce::jlimit (0.32f, 0.80f, 0.78f + 0.18f * shpeNorm), earlyWeight = 0.98f - lateWeight;
        for (int n = 0; n < numSamples; ++n) {
            const float hostDryL = ch0[n], hostDryR = read1[n];
            aaL1 += cAA * (hostDryL - aaL1); aaL2 += cAA * (aaL1 - aaL2); aaL3 += cAA * (aaL2 - aaL3);
            aaR1 += cAA * (hostDryR - aaR1); aaR2 += cAA * (aaR1 - aaR2); aaR3 += cAA * (aaR2 - aaR3);
            mcPhase += mcStep;
            while (mcPhase >= 1.0) {
                mcPhase -= 1.0;
                const float dryL = aaL3, dryR = aaR3, inL = dryL * inGain, inR = dryR * inGain;
            inRollL += rollCoeff * (inL - inRollL); inRollR += rollCoeff * (inR - inRollR);
            const float airCoeff = 1.0f - std::exp (-twoPi * 7200.0f * invSr);
            airPreL += airCoeff * (inRollL - airPreL); airPreR += airCoeff * (inRollR - airPreR);
            const float spkL = inRollL + 0.90f * (inRollL - airPreL), spkR = inRollR + 0.90f * (inRollR - airPreR);
            preDelayL.push (spkL); preDelayR.push (spkR);
            float dL = preDelayL.readLinear (pdlySamp), dR = preDelayR.readLinear (pdlySamp);
            for (size_t i = 0; i < 4; ++i) {
                const float g = kInGains[i] * diffNorm;
                const float rL = inDiffL[i].readLinear (inBaseL[i] * (0.75f + 0.25f * sizeScale));
                const float rR = inDiffR[i].readLinear (inBaseR[i] * (0.75f + 0.25f * sizeScale));
                const float vL = dL + g * rL, vR = dR + g * rR;
                inDiffL[i].push (vL); inDiffR[i].push (vR);
                dL = rL - g * vL; dR = rR - g * vR;
            }
            const float e1Tap = echo1.readLinear (d1Samp), e2Tap = echo2.readLinear (d2Samp);
            echo1.push (inRollL + e1Tap * fdb1); echo2.push (inRollR + e2Tap * fdb2);
            const float preE1 = e1Tap * std::abs (fdb1) * 0.85f, preE2 = e2Tap * std::abs (fdb2) * 0.85f;
            const std::array<float, 2> branchIn {{ (dL + preE1) * 0.06f + (dR + preE2) * 0.22f + crossState[1], (dR + preE2) * 0.06f + (dL + preE1) * 0.22f + crossState[0] }};
            const auto modOut = modSub.tickMasterClock (p.spinP, p.wandUs, cfg.spinDepth, cfg.wandScale, cfg.spinHzMult);
            for (size_t t = 0; t < 2; ++t) {
                const float modSamp = (t == 0 ? modOut.wandDelaySampL : modOut.wandDelaySampR);
                float x = branchIn[t];
                const float ap1R = ap1[t].readLinear (baseAp1[t] * sizeScale), ap1V = x + modApCoeff * ap1R;
                ap1[t].push (ap1V); x = ap1R - modApCoeff * ap1V;
                del1[t].push (x); x = del1[t].readLinear (baseDel1[t] * sizeScale + modSamp);
                dampLow[t] += xovrCoeff * (x - dampLow[t]);
                dampHigh[t] += (1.0f - hfDamp) * ((x - dampLow[t]) - dampHigh[t]);
                x = (dampLow[t] * bassRatio + dampHigh[t]) * decayGain;
                const float ap2R = ap2[t].readLinear (baseAp2[t] * sizeScale), ap2V = x - decApCoeff * ap2R;
                ap2[t].push (ap2V); x = ap2R + decApCoeff * ap2V;
                del2[t].push (x);
                const float end2 = del2[t].readLinear (baseDel2[t] * sizeScale + modSamp * 0.85f), dc = end2 - dcX[t] + 0.9988f * dcY[t];
                dcX[t] = end2; dcY[t] = dc; crossState[t] = std::tanh (dc * 0.90f) / 0.90f;
            }
            const float earlyL = cfg.plateEarlyGain * del1[1].readLinear (tapL_b1_1) + 1.35f * ap1[1].readLinear (140.0f * lex * sizeScale) + del1[1].readLinear (tapL_b1_2) - ap2[1].readLinear (tapL_ap2b);
            const float lateL  = del2[1].readLinear (tapL_b2_1) - del1[0].readLinear (tapL_a1_1) - ap2[0].readLinear (tapL_ap2a) - del2[0].readLinear (tapL_a2_1);
            const float rawL   = (earlyL * earlyWeight + lateL * lateWeight) * cfg.plateOutGain;
            const float earlyR = cfg.plateEarlyGain * del1[0].readLinear (tapR_a1_1) + 1.35f * ap1[0].readLinear (165.0f * lex * sizeScale) + del1[0].readLinear (tapR_a1_2) - ap2[0].readLinear (tapR_ap2a);
            const float lateR  = del2[0].readLinear (tapR_a2_1) - del1[1].readLinear (tapR_b1_1) - ap2[1].readLinear (tapR_ap2b) - del2[1].readLinear (tapR_b2_1);
            const float rawR   = (earlyR * earlyWeight + lateR * lateWeight) * cfg.plateOutGain;
            const float sA = modOut.spinGainL - 1.0f, sB = modOut.spinGainR - 1.0f;
            const float modRawL = rawL * (1.0f + sA) + rawR * sB, modRawR = rawR * (1.0f - sA) - rawL * sB;
            const float mid = 0.5f * (modRawL + modRawR), side = 0.5f * (modRawL - modRawR) * (cfg.plateSprdBase + cfg.plateSprdSpan * sprdNorm);
            bodyL += bodyCoeff * (mid - bodyL); bodyR += bodyCoeff * (side - bodyR);
            const float fullMid = mid, fullSide = side;
            const float tankL = (fullMid + fullSide) * 6.40f, tankR = (fullMid - fullSide) * 6.40f;
            const float e3Tap = echo3.readLinear (d3Samp), e4Tap = echo4.readLinear (d4Samp);
            echo3.push (inRollL); echo4.push (inRollR);
            const float e5Tap = echo5.readLinear (d5Samp), e6Tap = echo6.readLinear (d6Samp);
            echo5.push (tankL + e5Tap * fdb5); echo6.push (tankR + e6Tap * fdb6);
            const float echoL = (e3Tap * g3 * (p.dly3Ms > 25.0f ? 0.68f : 0.06f) + e5Tap * g5 * 0.68f + e1Tap * g1 * 0.06f), echoR = (e4Tap * g4 * (p.dly4Ms > 25.0f ? 0.68f : 0.06f) + e6Tap * g6 * 0.68f + e2Tap * g2 * 0.06f);
            shlfStateL += shlfCoeff * (tankL - shlfStateL); shlfStateR += shlfCoeff * (tankR - shlfStateR);
            lastWetL = (tankL - shlfAtt * (tankL - shlfStateL)) * rlvlGain + echoL;
                lastWetR = (tankR - shlfAtt * (tankR - shlfStateR)) * rlvlGain + echoR;
            }
            recL1 += cAA * (lastWetL - recL1); recL2 += cAA * (recL1 - recL2);
            recR1 += cAA * (lastWetR - recR1); recR2 += cAA * (recR1 - recR2);
            const float wetL = recL2, wetR = recR2, dryG = p.killDry ? 0.0f : (1.0f - p.mixV);
            ch0[n] = hostDryL * dryG + wetL * p.mixV; if (totalOutCh > 1) ch1[n] = hostDryR * dryG + wetR * p.mixV;
            outPeakL = juce::jmax (outPeakL, std::abs (wetL)); outPeakR = juce::jmax (outPeakR, std::abs (wetR));
        }
    }
private:
    struct DelayLine {
        std::vector<float> buffer; int writePos = 0;
        void resize (int sz) { buffer.assign (static_cast<size_t> (sz), 0.0f); writePos = 0; }
        void push (float x) { buffer[static_cast<size_t> (writePos)] = x; if (++writePos >= static_cast<int> (buffer.size())) writePos = 0; }
        float readLinear (float d) const {
            const int sz = static_cast<int> (buffer.size()); if (sz <= 2) return 0.0f;
            const float cl = juce::jlimit (1.0f, static_cast<float> (sz - 2), d);
            float r = static_cast<float> (writePos) - cl; if (r < 0.0f) r += static_cast<float> (sz);
            const int i1 = static_cast<int> (r) % sz, i2 = (i1 + 1) % sz; const float f = r - std::floor (r);
            return buffer[static_cast<size_t> (i1)] * (1.0f - f) + buffer[static_cast<size_t> (i2)] * f;
        }
    };
    double fs = 44100.0; DelayLine preDelayL, preDelayR, echo1, echo2, echo3, echo4, echo5, echo6;
    std::array<DelayLine, 4> inDiffL, inDiffR; std::array<float, 4> inBaseL {}, inBaseR {};
    std::array<DelayLine, 2> ap1, del1, ap2, del2; std::array<float, 2> baseAp1 {}, baseDel1 {}, baseAp2 {}, baseDel2 {};
    std::array<float, 2> crossState {}, dampLow {}, dampHigh {}, dcX {}, dcY {};
    LexiconModSubroutine modSub; double mcPhase = 0.0;
    float aaL1=0, aaL2=0, aaL3=0, aaR1=0, aaR2=0, aaR3=0;
    float recL1=0, recL2=0, recR1=0, recR2=0, lastWetL=0, lastWetR=0;
    std::array<uint32_t, 2> rng {{ 0x31415926u, 0x27182818u }};
    float inRollL = 0.0f, inRollR = 0.0f, airPreL = 0.0f, airPreR = 0.0f, bodyL = 0.0f, bodyR = 0.0f, shlfStateL = 0.0f, shlfStateR = 0.0f;
};
