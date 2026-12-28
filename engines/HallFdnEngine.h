#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Lexicon300Modulator.h"
#include "LexiconModSubroutine.h"
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <sstream>

struct HallTankConfig {
    float spinHzMult = 0.106f, spinSamples = 6.5f, wandScale = 1.60f, sinWanderMix = 0.65f;
    float tdcyScale = 1.00f, rollScale = 1.00f, roll2PoleMix = 0.10f;
    float sprdBase = 0.42f, sprdSpan = 0.95f, bloomGain = 17.50f;
    float gApC = 0.66f, gApB = 0.68f, inDrive = 1.00f, outGain = 0.84f;
    float midDipDb = -3.0f, airShelfDb = 6.5f, spinDepth = 0.58f;
    static HallTankConfig& global() { static HallTankConfig c; return c; }
    void resetDefaults() { *this = HallTankConfig{}; }
    template <typename Fn> void forEachParam (Fn&& fn) {
        fn("spinHzMult", spinHzMult); fn("spinSamples", spinSamples); fn("wandScale", wandScale); fn("sinWanderMix", sinWanderMix); fn("spinDepth", spinDepth);
        fn("tdcyScale", tdcyScale); fn("rollScale", rollScale); fn("roll2PoleMix", roll2PoleMix);
        fn("sprdBase", sprdBase); fn("sprdSpan", sprdSpan); fn("bloomGain", bloomGain);
        fn("gApC", gApC); fn("gApB", gApB); fn("inDrive", inDrive); fn("outGain", outGain);
        fn("midDipDb", midDipDb); fn("airShelfDb", airShelfDb);
    }
    bool setByName (const std::string& k, float v) { bool ok = false; forEachParam ([&](const std::string& n, float& r) { if (n == k) { r = v; ok = true; } }); return ok; }
    void saveToFile (const std::string& p = "/home/rasmus/lexicon300/tank_config.txt") { std::ofstream f (p); if (f) forEachParam ([&](const std::string& n, float& r) { f << n << " " << r << "\n"; }); }
    void loadFromFile (const std::string& p = "/home/rasmus/lexicon300/tank_config.txt") { std::ifstream f (p); std::string k; float v = 0.0f; while (f >> k >> v) setByName (k, v); }
    std::string toJson() { std::ostringstream ss; ss << "{"; bool first = true; forEachParam ([&](const std::string& n, float& r) { if (!first) ss << ","; first = false; ss << "\"" << n << "\":" << r; }); ss << "}"; return ss.str(); }
};

class HallFdnEngine {
public:
    using Params = RandomHallEngine::Params;
    void prepare (double sampleRate) {
        HallTankConfig::global().loadFromFile();
        fs = std::max (8000.0, sampleRate);
        const float sr = static_cast<float> (fs);
        preDelayL.resize (static_cast<int> (sr * 1.05f) + 64); preDelayR.resize (static_cast<int> (sr * 1.05f) + 64);
        echo1.resize (static_cast<int> (sr * 2.05f) + 64); echo2.resize (static_cast<int> (sr * 2.05f) + 64);
        echo3.resize (static_cast<int> (sr * 2.05f) + 64); echo4.resize (static_cast<int> (sr * 2.05f) + 64);
        static constexpr std::array<float, 4> kInL {{ 149.0f, 223.0f, 389.0f, 577.0f }}, kInR {{ 157.0f, 239.0f, 409.0f, 601.0f }};
        for (size_t i = 0; i < 4; ++i) {
            inBaseL.at(i) = kInL.at(i); inBaseR.at(i) = kInR.at(i);
            inDiffL.at(i).resize (static_cast<int> (inBaseL.at(i) * 2.5f) + 64);
            inDiffR.at(i).resize (static_cast<int> (inBaseR.at(i) * 2.5f) + 64);
        }
        for (size_t k = 0; k < 8; ++k) {
            fdnDel.at(k).resize (8192);
            fdnAp.at(k).resize (2048);
            st.at(k) = lp.at(k) = hp.at(k) = dcX.at(k) = dcY.at(k) = 0.0f;
        }
        modSub.reset();
        shlfL = shlfR = roll1L = roll1R = roll2L = roll2R = midLpL = midLpR = midBpL = midBpR = airLpL = airLpR = 0.0f;
        mcPhase = 0.0; aaL1 = aaL2 = aaL3 = aaR1 = aaR2 = aaR3 = inPrevL = inPrevR = 0.0f;
        hL0 = hL1 = hL2 = hL3 = hR0 = hR1 = hR2 = hR3 = recL1 = recL2 = recR1 = recR2 = 0.0f;
    }
    void process (float* ch0, float* ch1, const float* read1, int numSamples, int totalOutCh, const Params& p, float& outPeakL, float& outPeakR) {
        const auto& cfg = HallTankConfig::global();
        const double hostFs = std::max (8000.0, fs), mcStep = 29761.0 / hostFs;
        const float cAntiAlias = 1.0f - std::exp (-6.28318530718f * 12800.0f / static_cast<float> (hostFs));
        const float sr = 29761.0f, twoPi = 6.28318530718f, invSr = 1.0f / 29761.0f;
        const float inGain = juce::Decibels::decibelsToGain (p.inLvlDb);
        const float earlySize = juce::jlimit (0.04f, 1.50f, RandomHallEngine::lookupSizeScale (p.sizeM));
        const float sizeScale = std::max (0.08f, earlySize);
        const float effRtim = juce::jmax (0.04f, p.rtimS);
        const float diffNorm = juce::jlimit (0.0f, 1.0f, p.diffP / 99.0f);
        const float shpeNorm = juce::jlimit (0.0f, 1.0f, p.shpeV / 255.0f);
        const float sprdNorm = juce::jlimit (0.0f, 1.0f, p.sprdV / 250.0f);
        const float diffScale = 0.28f + 0.72f * diffNorm, energyNorm = 1.0f / (1.0f + 0.25f * diffNorm);
        const float xovrCoeff = 1.0f - std::exp (-twoPi * juce::jlimit (40.0f, 4000.0f, p.xovrHz) * invSr);
        const float tdcyCoeff = 1.0f - std::exp (-twoPi * juce::jlimit (400.0f, sr * 0.45f, p.tdcyHz * cfg.tdcyScale) * invSr);
        const float rollCoeff = 1.0f - std::exp (-twoPi * juce::jlimit (100.0f, sr * 0.48f, p.rollHz * cfg.rollScale) * invSr);
        const float shlfCoeff = 1.0f - std::exp (-twoPi * 2400.0f * invSr);
        const float shlfAtt = (p.shlfDb <= -47.5f) ? 1.0f : (1.0f - juce::Decibels::decibelsToGain (juce::jlimit (-48.0f, 0.0f, p.shlfDb)));
        const float rlvlGain = (p.rlvlDb <= -47.5f) ? 0.0f : juce::Decibels::decibelsToGain (juce::jlimit (-48.0f, 12.0f, p.rlvlDb));
        static constexpr std::array<float, 8> kLen {{ 677.0f, 811.0f, 953.0f, 1103.0f, 1259.0f, 1427.0f, 1559.0f, 1699.0f }};
        static constexpr std::array<float, 8> kApLen {{ 211.0f, 257.0f, 307.0f, 359.0f, 409.0f, 463.0f, 521.0f, 577.0f }};
        const float effDcy = (effRtim < 0.35f) ? std::max (0.06f, effRtim * 0.52f) : std::max (0.15f, effRtim);
        const float bassEffDcy = std::max (0.08f, effDcy * juce::jlimit (0.20f, 4.00f, p.bassMult));
        const float preInGain = juce::jlimit (0.04f, 0.36f, 0.16f / std::sqrt (std::max (0.35f, effRtim * 0.5f)));
