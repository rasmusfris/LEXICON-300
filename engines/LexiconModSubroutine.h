#pragma once
#include <array>
#include <cstdint>
#include <cmath>
#include <algorithm>

// 1:1 Lexicon 300 Modulations-subrutine v9.6.87 (U22/U23 SUB_038F28 + SUB_039400)
class LexiconModSubroutine {
public:
    static constexpr double kMasterClockHz = 29761.0;
    static constexpr double kInvMasterClock = 1.0 / kMasterClockHz;

    // ROM-tabel 0x0005294E (U22+0x1294E, 201 bytes kvartbølge-kurve)
    static constexpr std::array<uint8_t, 201> kWaveQuarter {{
        0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,34,35,36,37,38,
        39,40,41,42,43,44,45,46,47,48,49,50,50,51,52,53,54,55,56,57,58,59,59,60,61,62,63,64,65,66,66,67,68,69,70,71,71,72,73,74,
        75,75,76,77,78,79,79,80,81,82,82,83,84,85,85,86,87,88,88,89,90,91,91,92,93,93,94,95,95,96,97,97,98,98,99,100,100,101,102,102,
        103,103,104,104,105,106,106,107,107,108,108,109,109,110,110,111,111,112,112,113,113,114,114,114,115,115,116,116,117,117,117,118,118,118,119,119,119,120,120,120,
        121,121,121,122,122,122,122,123,123,123,123,124,124,124,124,125,125,125,125,125,125,126,126,126,126,126,126,126,126,127,127,127,127,127,127,127,127,127,127,127,127
    }};
    // ROM-tabel 0x00052A18 & 0x00052A38 (32 bytes random-sekvens A & B)
    static constexpr std::array<uint8_t, 32> kRandSeqA {{ 0,19,81,98,88,62,46,94,127,85,101,106,17,52,18,120,13,50,74,41,109,9,15,28,43,86,117,54,126,112,48,7 }};
    static constexpr std::array<uint8_t, 32> kRandSeqB {{ 71,67,1,84,90,12,70,118,91,29,64,93,124,31,122,33,73,30,22,69,11,104,56,24,38,79,114,7,34,5,99,121 }};

    struct Output {
        float spinGainL = 1.0f;
        float spinGainR = 1.0f;
        float wandDelaySampL = 0.0f;
        float wandDelaySampR = 0.0f;
    };

    void reset() {
        phase800 = 0.0; wandPhase800 = 0.0; rndTimer = 0.0;
        idxA0 = 0; idxB0 = 0; idxA1 = 11; idxB1 = 17;
        target0 = evalXorNorm(idxA0, idxB0); target1 = evalXorNorm(idxA1, idxB1);
        s1_0 = target0; s1_1 = target1;
    }

    static float lookupWave800(double pos) {
        while (pos >= 800.0) pos -= 800.0;
        while (pos < 0.0) pos += 800.0;
        const int idx = static_cast<int>(pos);
        const float frac = static_cast<float>(pos - static_cast<double>(idx));
        auto at = [](int i) -> float {
            const size_t u = static_cast<size_t>(i % 800);
            const int v = (u < 200) ? kWaveQuarter[u] : (u < 400) ? kWaveQuarter[400 - u] : (u < 600) ? -static_cast<int>(kWaveQuarter[u - 400]) : -static_cast<int>(kWaveQuarter[800 - u]);
            return static_cast<float>(v) / 127.0f;
        };
        return at(idx) + (at(idx + 1) - at(idx)) * frac;
    }

    Output tickMasterClock(float spinVal, float wandUs, float fixedSpinDepth = 0.375f, float wandScale = 1.0f, float spinHzMult = 0.2734375f, double hostFs = 29761.0) {
        const double invFs = 1.0 / std::max(8000.0, hostFs);
        Output out;
        if (spinVal <= 0.0f) return out;

        // 1. SPIN (SUB_038F28 @ 0x03905C): 800-punkts kvartbølge i 0° / 90° kvadratur
        const double u = std::max(0.0, static_cast<double>(spinVal)) / 48.0; const double u2 = u * u; const double spinHz = (48.0 * ((46.0 / 256.0) * u + (210.0 / 256.0) * u2 * u2 * u)) * static_cast<double>(spinHzMult);
        phase800 += spinHz * 800.0 * kInvMasterClock;
        if (phase800 >= 800.0) phase800 -= 800.0;
        out.spinGainL = 1.0f + fixedSpinDepth * lookupWave800(phase800);
        out.spinGainR = 1.0f + fixedSpinDepth * lookupWave800(phase800 + 200.0);

        // 2. WAND (SUB_038F28 @ 0x039158 + SUB_039400 @ 0x039436): 1-polet ROM-slew paa fuld 0..127 XOR-sekvens
        if (wandUs <= 0.0f) return out;
        rndTimer += 16.0 * invFs;
        if (rndTimer >= 1.0) {
            rndTimer -= 1.0;
            idxA0 = static_cast<uint8_t>((idxA0 + 1) % 31); idxB0 = static_cast<uint8_t>((idxB0 + 1) & 31);
            idxA1 = static_cast<uint8_t>((idxA1 + 1) % 31); idxB1 = static_cast<uint8_t>((idxB1 + 1) & 31);
            target0 = evalXorNorm(idxA0, idxB0); target1 = evalXorNorm(idxA1, idxB1);
        }
        const float cWander = static_cast<float>(1.0 - std::exp(-6.28318530718 * 1.15 * invFs));
        s1_0 += cWander * (target0 - s1_0);
        s1_1 += cWander * (target1 - s1_1);
        const float spinEnv = static_cast<float>(std::min(1.5, std::max(0.0, static_cast<double>(spinVal)) / 38.0));
        const float halfPeakSamples = (std::max(0.0f, wandUs) * 1.0e-6f * static_cast<float>(kMasterClockHz)) * 0.50f * wandScale * spinEnv;
        out.wandDelaySampL = (s1_0 * 2.2f) * halfPeakSamples;
        out.wandDelaySampR = (s1_1 * 2.2f) * halfPeakSamples;
        return out;
    }

private:
    static float evalXorNorm(uint8_t a, uint8_t b) {
        return (static_cast<float>((kRandSeqB[b & 31] ^ kRandSeqA[a % 31]) & 0x7F) - 63.5f) / 63.5f;
    }
    double phase800 = 0.0, wandPhase800 = 0.0, rndTimer = 0.0;
    uint8_t idxA0 = 0, idxB0 = 0, idxA1 = 11, idxB1 = 17;
    float target0 = 0.0f, target1 = 0.0f, s1_0 = 0.0f, s1_1 = 0.0f, s2_0 = 0.0f, s2_1 = 0.0f;
};
