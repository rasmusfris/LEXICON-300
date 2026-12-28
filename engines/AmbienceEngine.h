#pragma once
#include "RandomHallEngine.h"

class AmbienceEngine : public RandomHallEngine {
public:
    void prepare (double sampleRate) {
        RandomHallEngine::prepare (sampleRate);
        fsAmb = std::max (8000.0, sampleRate);
        const int maxSamp = static_cast<int> (fsAmb * 1.50) + 64;
        wallBufL.assign (static_cast<size_t> (maxSamp), 0.0f);
        wallBufR.assign (static_cast<size_t> (maxSamp), 0.0f);
        dryScratchL.assign (8192, 0.0f);
        dryScratchR.assign (8192, 0.0f);
        reflBufL.assign (8192, 0.0f);
        reflBufR.assign (8192, 0.0f);
        wPos = 0;
        wallShlfL = wallShlfR = wallLpL = wallLpR = tailLpL = tailLpR = wallFbL = wallFbR = 0.0f;
        ambModSub.reset();
        const int ap1Len = std::max (16, static_cast<int> (fsAmb * 0.0103));
        const int ap2Len = std::max (16, static_cast<int> (fsAmb * 0.0121));
        const int ap3Len = std::max (16, static_cast<int> (fsAmb * 0.0156));
        romAp1L.assign (static_cast<size_t> (ap1Len + 1024), 0.0f); romAp1R.assign (static_cast<size_t> (ap1Len + 1043), 0.0f);
        romAp2L.assign (static_cast<size_t> (ap2Len + 1024), 0.0f); romAp2R.assign (static_cast<size_t> (ap2Len + 1047), 0.0f);
        romAp3L.assign (static_cast<size_t> (ap3Len + 1024), 0.0f); romAp3R.assign (static_cast<size_t> (ap3Len + 1053), 0.0f);
        ap1BaseL = static_cast<float> (ap1Len); ap1BaseR = static_cast<float> (ap1Len + 19);
        ap2BaseL = static_cast<float> (ap2Len); ap2BaseR = static_cast<float> (ap2Len + 23);
        ap3BaseL = static_cast<float> (ap3Len); ap3BaseR = static_cast<float> (ap3Len + 29);
        ap1PosL = ap1PosR = ap2PosL = ap2PosR = ap3PosL = ap3PosR = 0;
    }

    void process (float* ch0, float* ch1, const float* read1, int numSamples, int totalOutCh, Params p, float& outPeakL, float& outPeakR) {
        const size_t nSamp = static_cast<size_t> (numSamples);
        if (nSamp > dryScratchL.size()) {
            dryScratchL.resize (nSamp); dryScratchR.resize (nSamp);
            reflBufL.resize (nSamp);    reflBufR.resize (nSamp);
        }
        for (int n = 0; n < numSamples; ++n) {
            dryScratchL[static_cast<size_t> (n)] = ch0[n];
            dryScratchR[static_cast<size_t> (n)] = read1[n];
        }
        if (wallBufL.empty()) return;

        const float sr = static_cast<float> (fsAmb), twoPi = 6.28318530718f, invSr = 1.0f / sr;
        const float inGain = juce::Decibels::decibelsToGain (p.inLvlDb);
        const float basePdlyMs = std::max (0.0f, p.pdlyMs);
        const float baseDdlyMs = std::max (0.0f, p.ddlyMs);
        const float rawTdcyHz = p.tdcyHz;

        const float shlfCoeff = 1.0f - std::exp (-twoPi * 3600.0f * invSr);
        const float shlfAtt = 1.0f - juce::Decibels::decibelsToGain (juce::jlimit (-24.0f, 0.0f, p.shlfDb));
        const float airHz = juce::jlimit (600.0f, sr * 0.48f, p.rollHz * HallTankConfig::global().ambRollScale);
        const float rollCoeff = 1.0f - std::exp (-twoPi * airHz * invSr);
        const float tailLpHz = juce::jlimit (1000.0f, sr * 0.45f, rawTdcyHz * 0.45f);
        const float tailLpCoeff = 1.0f - std::exp (-twoPi * tailLpHz * invSr);

        const int sz = static_cast<int> (wallBufL.size());
        auto readTap = [&](const std::vector<float>& buf, float delayMs) -> float {
            const float d = juce::jlimit (1.0f, static_cast<float> (sz - 2), delayMs * 0.001f * sr);
            float r = static_cast<float> (wPos) - d;
            if (r < 0.0f) r += static_cast<float> (sz);
            const int i1 = static_cast<int> (r) % sz;
            const int i2 = (i1 + 1) % sz;
            const float f = r - std::floor (r);
            return buf[static_cast<size_t> (i1)] * (1.0f - f) + buf[static_cast<size_t> (i2)] * f;
        };

        // 1. U22 v3.50 mikrocode (0x1652E + 0x1676E): Modulerede parallelle ROM-allpasser (SPIN + WAND) + 7 taps
        auto runModAp = [](std::vector<float>& buf, int& pos, float x, float g, float delaySamp) -> float {
            const int bsz = static_cast<int> (buf.size());
            const float dClamped = juce::jlimit (2.0f, static_cast<float> (bsz - 3), delaySamp);
            float r = static_cast<float> (pos) - dClamped;
            if (r < 0.0f) r += static_cast<float> (bsz);
            const int i1 = static_cast<int> (r) % bsz;
            const int i2 = (i1 + 1) % bsz;
            const float frac = r - std::floor (r);
            const float d = buf[static_cast<size_t> (i1)] * (1.0f - frac) + buf[static_cast<size_t> (i2)] * frac;
            const float v = x - g * d;
            buf[static_cast<size_t> (pos)] = v;
            if (++pos >= bsz) pos = 0;
            return d + g * v;
        };

        const auto& cfg = HallTankConfig::global();
        const float srRatio = sr / 29761.0f;
        for (int n = 0; n < numSamples; ++n) {
            const auto modOut = ambModSub.tickMasterClock (p.spinP, p.wandUs, cfg.spinDepth, cfg.wandScale, cfg.spinHzMult);
            const float mod1L = (modOut.wandDelaySampL + (modOut.spinGainL - 1.0f) * 6.0f) * srRatio;
            const float mod2L = (modOut.wandDelaySampL * 0.85f + (modOut.spinGainR - 1.0f) * 5.0f) * srRatio;
            const float mod1R = (modOut.wandDelaySampR + (modOut.spinGainR - 1.0f) * 6.0f) * srRatio;
            const float mod2R = (modOut.wandDelaySampR * 0.85f - (modOut.spinGainL - 1.0f) * 5.0f) * srRatio;
            const float driftL = 0.0f, driftR = 0.0f;

            // Skarpe u-diffunderede 7 taps + -0.25000f stejl kryds-feedback for hurtigere, mere brat stop på rum-bunden
            wallBufL[static_cast<size_t> (wPos)] = dryScratchL[static_cast<size_t> (n)] - 0.25000f * wallFbR;
            wallBufR[static_cast<size_t> (wPos)] = dryScratchR[static_cast<size_t> (n)] - 0.25000f * wallFbL;

            // UC[18..41] + Blok 2 (0x1676E): 7 taps med eksakte normaliserede ROM-offsets fra U22_300L_v3.50.bin
            const float spanMs = std::max (45.0f, p.sizeM * 2.40f);
            const float rawReflL = 0.16370f * readTap (wallBufL, baseDdlyMs + spanMs * 0.000f)
                                 + 0.19519f * readTap (wallBufR, baseDdlyMs + spanMs * 0.133f)
                                 + 0.21081f * readTap (wallBufL, baseDdlyMs + spanMs * 0.221f)
                                 + 0.21863f * readTap (wallBufR, baseDdlyMs + spanMs * 0.235f)
                                 + 0.22644f * readTap (wallBufL, baseDdlyMs + spanMs * 0.749f)
                                 + 0.24988f * readTap (wallBufR, baseDdlyMs + spanMs * 0.874f)
                                 + 0.13269f * readTap (wallBufL, baseDdlyMs + spanMs * 1.000f);
            const float rawReflR = 0.17190f * readTap (wallBufR, baseDdlyMs + spanMs * 0.000f)
                                 + 0.19530f * readTap (wallBufL, baseDdlyMs + spanMs * 0.120f)
                                 + 0.21090f * readTap (wallBufR, baseDdlyMs + spanMs * 0.233f)
                                 + 0.21880f * readTap (wallBufL, baseDdlyMs + spanMs * 0.348f)
                                 + 0.24220f * readTap (wallBufR, baseDdlyMs + spanMs * 0.874f)
                                 + 0.24220f * readTap (wallBufL, baseDdlyMs + spanMs * 0.937f)
                                 + 0.24220f * readTap (wallBufR, baseDdlyMs + spanMs * 1.000f);

            // Blok 2's 15-taps parabel-tank (U22_300L_v3.50.bin @ 0x16948..0x16970, ROM-forhold 2403/972 = 2.47x større spænd)
            const float paraSpanMs = spanMs * (632.0f / 256.0f);
            const float paraL = 0.13269f * readTap (wallBufL, baseDdlyMs + paraSpanMs * 0.000f)
                              + 0.18738f * readTap (wallBufR, baseDdlyMs + paraSpanMs * 0.161f)
                              + 0.21081f * readTap (wallBufL, baseDdlyMs + paraSpanMs * 0.337f)
                              + 0.24988f * readTap (wallBufR, baseDdlyMs + paraSpanMs * 0.514f)
                              + 0.24988f * readTap (wallBufL, baseDdlyMs + paraSpanMs * 0.669f)
                              + 0.21863f * readTap (wallBufR, baseDdlyMs + paraSpanMs * 0.846f)
                              + 0.13269f * readTap (wallBufL, baseDdlyMs + paraSpanMs * 1.000f);
            const float paraR = 0.17956f * readTap (wallBufR, baseDdlyMs + paraSpanMs * 0.000f)
                              + 0.18750f * readTap (wallBufL, baseDdlyMs + paraSpanMs * 0.145f)
                              + 0.21880f * readTap (wallBufR, baseDdlyMs + paraSpanMs * 0.267f)
                              + 0.24220f * readTap (wallBufL, baseDdlyMs + paraSpanMs * 0.420f)
                              + 0.24220f * readTap (wallBufR, baseDdlyMs + paraSpanMs * 0.573f)
                              + 0.21880f * readTap (wallBufL, baseDdlyMs + paraSpanMs * 0.751f)
                              + 0.18750f * readTap (wallBufR, baseDdlyMs + paraSpanMs * 0.871f)
                              + 0.12500f * readTap (wallBufL, baseDdlyMs + paraSpanMs * 1.000f);

            // Parallel 3-trins ROM-allpass rum-bund (-0.65793f @ 0x165FA, +0.68689f @ 0x165FE, -0.75168f @ 0x1683A) med ROM SPIN + WAND modulation
            float apRoomL = runModAp (romAp1L, ap1PosL, paraL,   -0.65793f, ap1BaseL + mod1L + driftL);
            apRoomL       = runModAp (romAp2L, ap2PosL, apRoomL,  0.68689f, ap2BaseL + mod2L - driftL);
            apRoomL       = runModAp (romAp3L, ap3PosL, apRoomL, -0.75168f, ap3BaseL + mod1L - driftL);
            float apRoomR = runModAp (romAp1R, ap1PosR, paraR,   -0.65793f, ap1BaseR + mod1R + driftR);
            apRoomR       = runModAp (romAp2R, ap2PosR, apRoomR,  0.68689f, ap2BaseR + mod2R - driftR);
            apRoomR       = runModAp (romAp3R, ap3PosR, apRoomR, -0.75168f, ap3BaseR + mod1R - driftR);
            wallFbL = apRoomL;
            wallFbR = apRoomR;

            const float reflL = rawReflL * 0.87488f + apRoomL * 0.49988f;
            const float reflR = rawReflR * 0.87488f + apRoomR * 0.49988f;

            wallShlfL += shlfCoeff * (reflL - wallShlfL);
            wallShlfR += shlfCoeff * (reflR - wallShlfR);
            const float eqL = reflL - shlfAtt * (reflL - wallShlfL);
            const float eqR = reflR - shlfAtt * (reflR - wallShlfR);
            wallLpL += rollCoeff * (eqL - wallLpL);
            wallLpR += rollCoeff * (eqR - wallLpR);

            reflBufL[static_cast<size_t> (n)] = wallLpL * inGain;
            reflBufR[static_cast<size_t> (n)] = wallLpR * inGain;
            ch0[n] = reflL;
            if (totalOutCh > 1) ch1[n] = reflR;

            if (++wPos >= sz) wPos = 0;
        }

        // 2. Rumklangstanken fødes serielt fra refleksionen (RLVL regulerer kun tanken)
        const float origMix = p.mixV;
        const float origDryG = p.killDry ? 0.0f : (1.0f - origMix);
        p.concertMode = false;
        p.sprdV = 210.0f;
        p.shpeV = juce::jlimit (0.0f, 145.0f, (p.diffP - 45.0f) * 2.68f * juce::jlimit (0.0f, 1.0f, (p.rtimS - 0.60f) / 1.40f));
        p.sizeM *= HallTankConfig::global().ambSizeQ8;
        p.rtimS *= HallTankConfig::global().ambRtimQ8;
        if (p.link) p.rtimS = juce::jlimit (0.05f, 60.49f, p.rtimS * (0.65f + 0.35f * (p.sizeM / 29.3f)));
        p.tdcyHz *= HallTankConfig::global().ambTdcyQ8;
        p.pdlyMs = basePdlyMs;
        p.ddlyMs = 0.0f;
        p.killDry = true;
        p.mixV = 1.0f;
        RandomHallEngine::process (ch0, ch1, (totalOutCh > 1) ? ch1 : ch0, numSamples, totalOutCh, p, outPeakL, outPeakR);

        // 3. Samlet udgang: direkte u-diffunderet refleksion + serielt fødet rumklangshale
        for (int n = 0; n < numSamples; ++n) {
            tailLpL += tailLpCoeff * (ch0[n] - tailLpL);
            const float rawTailR = (totalOutCh > 1) ? ch1[n] : ch0[n];
            tailLpR += tailLpCoeff * (rawTailR - tailLpR);

            const float ambWetL = tailLpL * HallTankConfig::global().ambTailMixQ8 + reflBufL[static_cast<size_t> (n)] * HallTankConfig::global().ambReflMixQ8;
            const float ambWetR = tailLpR * HallTankConfig::global().ambTailMixQ8 + reflBufR[static_cast<size_t> (n)] * HallTankConfig::global().ambReflMixQ8;
            ch0[n] = dryScratchL[static_cast<size_t> (n)] * origDryG + ambWetL * origMix;
            if (totalOutCh > 1) ch1[n] = dryScratchR[static_cast<size_t> (n)] * origDryG + ambWetR * origMix;
            outPeakL = juce::jmax (outPeakL, std::abs (ambWetL));
            if (totalOutCh > 1) outPeakR = juce::jmax (outPeakR, std::abs (ambWetR));
        }
    }

private:
    LexiconModSubroutine ambModSub;
    std::vector<float> romAp1L, romAp1R, romAp2L, romAp2R, romAp3L, romAp3R;
    float ap1BaseL = 480.0f, ap1BaseR = 499.0f, ap2BaseL = 560.0f, ap2BaseR = 583.0f, ap3BaseL = 720.0f, ap3BaseR = 749.0f;
    int ap1PosL = 0, ap1PosR = 0, ap2PosL = 0, ap2PosR = 0, ap3PosL = 0, ap3PosR = 0;
    double fsAmb = 44100.0;
    std::vector<float> wallBufL, wallBufR, dryScratchL, dryScratchR, reflBufL, reflBufR;
    int wPos = 0;
    float wallShlfL = 0.0f, wallShlfR = 0.0f, wallLpL = 0.0f, wallLpR = 0.0f, tailLpL = 0.0f, tailLpR = 0.0f, wallFbL = 0.0f, wallFbR = 0.0f;
};
