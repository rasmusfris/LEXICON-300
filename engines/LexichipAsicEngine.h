#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include "Lexicon300Modulator.h"

class LexichipAsicEngine {
public:
    struct DiagSnapshot {
        float tank1RmsL = 0.0f, tank1RmsR = 0.0f;
        float tank2RmsL = 0.0f, tank2RmsR = 0.0f;
        float tank3RmsL = 0.0f, tank3RmsR = 0.0f;
        float lastOutL = 0.0f, lastOutR = 0.0f;
        double lastStepRatio = 0.0;
        float lastRtimScale = 0.0f, lastDiffScale = 0.0f, lastDampAlpha = 0.0f;
        float lastModL = 0.0f, lastModR = 0.0f;
    };
    DiagSnapshot getDiag() const {
        DiagSnapshot d;
        auto segRms = [&](size_t b, uint32_t start, uint32_t len) {
            if (dram[b].size() < start + len) return 0.0f;
            double s = 0.0;
            for (uint32_t i = 0; i < len; ++i) { double v = dram[b][start + i]; s += v * v; }
            return static_cast<float> (std::sqrt (s / std::max (1u, len)));
        };
        d.tank1RmsL = segRms (0, 2000u, 851u); d.tank1RmsR = segRms (1, 2000u, 851u);
        d.tank2RmsL = segRms (0, 12000u, 851u); d.tank2RmsR = segRms (1, 12000u, 851u);
        d.tank3RmsL = segRms (0, 22000u, 851u); d.tank3RmsR = segRms (1, 22000u, 851u);
        d.lastOutL = currOut[0]; d.lastOutR = currOut[1];
        d.lastStepRatio = lastStepRatio;
        d.lastRtimScale = lastRtimScale; d.lastDiffScale = lastDiffScale; d.lastDampAlpha = lastDampAlpha;
        d.lastModL = lastModL; d.lastModR = lastModR;
        return d;
    }

    struct Step {
        uint16_t op;
        float k;
        uint16_t addr;
    };

    void prepare (double hostSampleRate) {
        fsHost = std::max (8000.0, hostSampleRate);
        dram[0].assign (65536, 0.0f);
        dram[1].assign (65536, 0.0f);
        reset();
    }

    void reset() {
        for (size_t b = 0; b < 2; ++b) {
            std::fill (dram[b].begin(), dram[b].end(), 0.0f);
            regs[b].fill (0.0f);
            lpState[b] = 0.0f; fbLpState[b] = 0.0f; fbPrev[b] = 0.0f; fbDcState[b] = 0.0f;
            hpX[b] = hpY[b] = 0.0f;
        }
        crossA = { 0.0f, 0.0f };
        crossB = { 0.0f, 0.0f };
        ptr = 0;
        phaseAccum = 1.0;
        inLpL = inLpR = 0.0f;
        prevOut = { 0.0f, 0.0f };
        currOut = { 0.0f, 0.0f };
        lfo.reset (0, 0, 0.0f);
    }

    // Kører 1 ægte 29.761 kHz Lexichip-sample (96 mikro-instruktioner i Bank 0 og Bank 1)
    inline void tickAsic29k (float inL, float inR, float sizeScale, float rtimScale, float diffScale,
                             float dampAlpha, float spinHz, float spinDepth, float wandDepth,
                             float sprdNorm, float& outL, float& outR) {
        static constexpr std::array<float, 16> kRegScale {
            2.0f, 1.0f, 1.0f, 4.0f, 1.0f, 2.0f, 1.0f, 1.0f,
            2.0f, 2.0f, 1.0f, 8.0f, 2.0f, 1.0f, 1.0f, 8.0f
        };

        static constexpr std::array<std::array<Step, 96>, 2> kProg {{
            {{
        { 0x6039u, 0.054687500f, 0u },
        { 0x7B18u, 0.031219482f, 0u },
        { 0x303Bu, 0.179687500f, 0u },
        { 0x7F01u, 0.007781982f, 0u },
        { 0x6320u, 0.156250000f, 59465u },
        { 0x7837u, 0.023406982f, 58000u },
        { 0x6B00u, 0.124359131f, 0u },
        { 0x7021u, 0.432617188f, 145u },
        { 0x7F37u, 0.070281982f, 59464u },
        { 0x6720u, -0.837890625f, 0u },
        { 0x7B00u, 0.031219482f, 100u },
        { 0x6037u, 0.432250977f, 774u },
        { 0x7B1Au, 0.070281982f, 0u },
        { 0x6520u, 0.161376953f, 0u },
        { 0x7B00u, 0.031219482f, 700u },
        { 0x6B37u, 0.100585938f, 58000u },
        { 0x7F00u, 0.038543701f, 0u },
        { 0x6320u, 0.156738281f, 60001u },
        { 0x7B00u, 0.023406982f, 60000u },
        { 0x7F00u, 0.038208008f, 60001u },
        { 0x6B37u, 0.100646973f, 7u },
        { 0x7F00u, 0.038513184f, 0u },
        { 0x6020u, 0.181640625f, 2129u },
        { 0x7B37u, 0.070281982f, 6u },
        { 0x6720u, -0.589843750f, 0u },
        { 0x7B00u, 0.031219482f, 2000u },
        { 0x6000u, 0.060546875f, 12850u },
        { 0x7920u, 0.031219482f, 12850u },
        { 0x7337u, 0.171875000f, 2129u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7F00u, 0.038391113f, 60001u },
        { 0x6000u, 0.181640625f, 22215u },
        { 0x7B20u, 0.070281982f, 22001u },
        { 0x6720u, 0.410156250f, 22000u },
        { 0x7B00u, 0.031219482f, 22001u },
        { 0x6000u, 0.182617188f, 22285u },
        { 0x7B20u, 0.070281982f, 22000u },
        { 0x6720u, 0.410156250f, 22215u },
        { 0x7B00u, 0.031219482f, 22000u },
        { 0x6000u, 0.060546875f, 2850u },
        { 0x7920u, 0.031219482f, 2850u },
        { 0x7337u, 0.171875000f, 17190u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7F00u, 0.038085938f, 9u },
        { 0x7F00u, 0.038330078f, 60001u },
        { 0x6B37u, 0.100646973f, 5u },
        { 0x7F00u, 0.038513184f, 0u },
        { 0x6020u, 0.181640625f, 12228u },
        { 0x7B37u, 0.070281982f, 4u },
        { 0x6720u, 0.410156250f, 0u },
        { 0x7B00u, 0.031219482f, 12000u },
        { 0x6337u, 0.038085938f, 9u },
        { 0x7B20u, 0.007781982f, 0u },
        { 0x7337u, 0.172851562f, 12228u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x6320u, 0.035644531f, 2336u },
        { 0x7B00u, 0.007781982f, 8u },
        { 0x7337u, 0.156494141f, 2601u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7337u, 0.160644531f, 12065u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7337u, 0.158935547f, 12372u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7F00u, 0.038269043f, 12833u },
        { 0x7F00u, 0.038330078f, 22271u },
        { 0x7F00u, 0.038269043f, 22639u },
        { 0x633Au, 0.035644531f, 2154u },
        { 0x7B00u, 0.007781982f, 0u },
        { 0x7337u, 0.158935547f, 2456u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7F00u, 0.038269043f, 2744u },
        { 0x7F00u, 0.038330078f, 12218u },
        { 0x7F00u, 0.038269043f, 12616u },
        { 0x7F00u, 0.038330078f, 22011u },
        { 0x7F00u, 0.038330078f, 22460u },
        { 0x7F1Au, 0.038269043f, 22728u },
        { 0x7C37u, 0.061767578f, 0u },
        { 0x7F00u, 0.061767578f, 0u },
        { 0x7F00u, 0.038146973f, 60001u },
        { 0x6000u, 0.054687500f, 22728u },
        { 0x7937u, 0.031219482f, 22728u },
        { 0x7037u, 0.171875000f, 0u },
        { 0x7F01u, 0.007781982f, 0u },
        { 0x6B00u, 0.100585938f, 59464u },
        { 0x7F3Au, 0.038085938f, 60000u },
        { 0x7337u, 0.183563232f, 0u },
        { 0x7F37u, 0.070281982f, 0u },
        { 0x6737u, 0.037109375f, 0u },
        { 0x7C00u, 0.007781982f, 0u },
        { 0x7337u, 0.157226562f, 11u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x6D20u, 0.061523438f, 58000u },
        { 0x6337u, 0.050781250f, 10u },
        { 0x7B37u, 0.023406982f, 0u },
        { 0x7300u, 0.160156250f, 0u },
        { 0x7D19u, 0.507781982f, 60000u }
            }},
            {{
        { 0x6039u, 0.054687500f, 0u },
        { 0x7B18u, 0.031219482f, 0u },
        { 0x303Bu, 0.179687500f, 0u },
        { 0x7F01u, 0.007781982f, 0u },
        { 0x6320u, 0.156250000f, 59465u },
        { 0x7837u, 0.023406982f, 58000u },
        { 0x6B00u, 0.124359131f, 0u },
        { 0x7021u, 0.432250977f, 139u },
        { 0x7D37u, 0.070281982f, 59464u },
        { 0x6720u, -0.838623047f, 0u },
        { 0x7B00u, 0.031219482f, 100u },
        { 0x6037u, 0.432250977f, 761u },
        { 0x7B1Au, 0.070281982f, 0u },
        { 0x6520u, 0.161376953f, 0u },
        { 0x7B00u, 0.031219482f, 700u },
        { 0x6B37u, 0.100585938f, 58000u },
        { 0x7F00u, 0.038543701f, 0u },
        { 0x6320u, 0.157226562f, 60001u },
        { 0x7B00u, 0.023406982f, 60000u },
        { 0x7F00u, 0.038208008f, 60001u },
        { 0x6B37u, 0.100646973f, 7u },
        { 0x7F00u, 0.038513184f, 0u },
        { 0x6020u, 0.181640625f, 2117u },
        { 0x7B37u, 0.070281982f, 6u },
        { 0x6720u, -0.589843750f, 0u },
        { 0x7B00u, 0.031219482f, 2000u },
        { 0x6000u, 0.060546875f, 12850u },
        { 0x7920u, 0.031219482f, 12850u },
        { 0x7337u, 0.171875000f, 2117u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7F00u, 0.038391113f, 60001u },
        { 0x6000u, 0.181640625f, 22338u },
        { 0x7B20u, 0.070281982f, 22001u },
        { 0x6720u, 0.410156250f, 22000u },
        { 0x7B00u, 0.031219482f, 22001u },
        { 0x6000u, 0.180664062f, 22428u },
        { 0x7B20u, 0.070281982f, 22000u },
        { 0x6720u, 0.410156250f, 22338u },
        { 0x7B00u, 0.031219482f, 22000u },
        { 0x6000u, 0.060546875f, 2972u },
        { 0x7920u, 0.031219482f, 2972u },
        { 0x7337u, 0.171875000f, 22428u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7F00u, 0.038085938f, 9u },
        { 0x7F00u, 0.038330078f, 60001u },
        { 0x6B37u, 0.100646973f, 5u },
        { 0x7F00u, 0.038513184f, 0u },
        { 0x6020u, 0.181640625f, 12226u },
        { 0x7B37u, 0.070281982f, 4u },
        { 0x6720u, 0.410156250f, 0u },
        { 0x7B00u, 0.031219482f, 12000u },
        { 0x6337u, 0.038085938f, 9u },
        { 0x7B20u, 0.007781982f, 0u },
        { 0x6337u, 0.172851562f, 12226u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x6320u, 0.035644531f, 2412u },
        { 0x7B00u, 0.007781982f, 8u },
        { 0x7337u, 0.158935547f, 2766u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7F00u, 0.038330078f, 12077u },
        { 0x7F00u, 0.038330078f, 12477u },
        { 0x7F00u, 0.038269043f, 12784u },
        { 0x7F00u, 0.038330078f, 22243u },
        { 0x7F00u, 0.038269043f, 22605u },
        { 0x633Au, 0.035644531f, 2205u },
        { 0x7B00u, 0.007781982f, 0u },
        { 0x7337u, 0.156494141f, 2567u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7F00u, 0.038269043f, 2944u },
        { 0x7337u, 0.160644531f, 12255u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7337u, 0.159179688f, 12614u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x7F00u, 0.038330078f, 22077u },
        { 0x7F00u, 0.038330078f, 22428u },
        { 0x7F1Au, 0.038269043f, 22752u },
        { 0x7C37u, 0.061767578f, 0u },
        { 0x7F00u, 0.061767578f, 0u },
        { 0x7F00u, 0.038146973f, 60001u },
        { 0x6000u, 0.054687500f, 22850u },
        { 0x7937u, 0.031219482f, 22850u },
        { 0x7037u, 0.171875000f, 0u },
        { 0x7F01u, 0.007781982f, 0u },
        { 0x6B00u, 0.100585938f, 59464u },
        { 0x7F3Au, 0.038085938f, 60001u },
        { 0x7337u, 0.183563232f, 0u },
        { 0x7F37u, 0.070281982f, 0u },
        { 0x6737u, 0.037109375f, 0u },
        { 0x7C00u, 0.007781982f, 0u },
        { 0x7337u, 0.157226562f, 11u },
        { 0x7F00u, 0.007781982f, 0u },
        { 0x6D20u, 0.061523438f, 58000u },
        { 0x6337u, 0.050781250f, 10u },
        { 0x7B37u, 0.023406982f, 0u },
        { 0x7300u, 0.160156250f, 0u },
        { 0x7D19u, 0.507781982f, 60000u }
            }}
        }};

        float waveSin = 0.0f, wandMod = 0.0f;
        lfo.tick (spinHz, 0.00035f, 1.0f / 29761.0f, waveSin, wandMod);
        const float p1 = std::asin (std::min (1.0f, std::max (-1.0f, waveSin)));
        const float waveCos = std::cos (p1);
        const float modBank[2] = {
            spinDepth * waveSin + wandDepth * wandMod,
            spinDepth * waveCos - wandDepth * wandMod
        };
        lastModL = modBank[0]; lastModR = modBank[1];

        const float adcIn[2] = { inL, inR };
        float rawOut[2] = { 0.0f, 0.0f };

        for (size_t b = 0; b < 2; ++b) {
            float acc = 0.0f;
            float tapSum = 0.0f;
            std::array<float, 100> pipe {};
            const auto& prog = kProg[b];
            const float m = modBank[b];

            for (size_t step = 0; step < 96; ++step) {
                const uint16_t op = prog[step].op;
                float k = prog[step].k;
                const uint16_t aRaw = prog[step].addr;

                const uint16_t alu = (op >> 12) & 0xFu;
                const uint16_t reg = (op >> 8) & 0xFu;
                const uint16_t we  = (op >> 5) & 1u;
                const uint16_t prt = op & 0x1Fu;

                // Parameter-kobling direkte på ASIC-instruktionerne
                if (step == 8u) {
                    k *= rtimScale;
                } else if (step == 86u) {
                    k *= rtimScale;
                } else if (reg == 0u && (step == 22u || step == 31u || step == 35u || step == 47u)) {
                    k *= std::min (1.16f, 0.88f + 0.30f * rtimScale);
                } else if (step == 91u) {
                    k *= 13.8f * rtimScale;
                } else if (reg == 7u && (step == 9u || step == 24u || step == 33u || step == 37u || step == 49u)) {
                    k *= diffScale;
                }

                const float sz = std::max (0.30f, std::min (1.25f, sizeScale));
                const uint32_t effAddr = (aRaw >= 16u && aRaw < 58000u) ? static_cast<uint32_t> (aRaw * sz) : aRaw;

                if (we != 0u) {
                    if (prt == 0x00u || prt == 0x01u) {
                        dram[b][(ptr + effAddr) & 0xFFFFu] = acc;
                    } else if (prt == 0x17u) {
                        regs[b][reg] = acc;
                    } else if (prt == 0x1Au) {
                        crossA[b] = acc;
                    } else if (prt == 0x1Bu) {
                        crossB[b] = acc;
                    } else if (prt == 0x19u) {
                        rawOut[b] = acc;
                    }
                }

                // 3-trins DRAM-pipeline med fraktionel LFO-interpolation på modulerede tank-taps
                const uint32_t offP = (prt == 0x01u) ? 0xFFFFu : 0u;
                if (aRaw > 100u && aRaw < 58000u && (spinDepth > 0.0f || wandDepth > 0.0f)) {
                    const float fAddr = static_cast<float> (effAddr + offP) + m;
                    const int i0 = static_cast<int> (std::floor (fAddr));
                    const float frac = fAddr - static_cast<float> (i0);
                    const float s0 = dram[b][(ptr + static_cast<uint32_t> (i0)) & 0xFFFFu];
                    const float s1 = dram[b][(ptr + static_cast<uint32_t> (i0 + 1)) & 0xFFFFu];
                    pipe[step + 3] = s0 * (1.0f - frac) + s1 * frac;
                } else {
                    pipe[step + 3] = dram[b][(ptr + effAddr + offP) & 0xFFFFu];
                }

                float src = 0.0f;
                if (prt == 0x18u) {
                    src = adcIn[b];
                } else if (prt == 0x19u) {
                    src = regs[b][reg];
                    rawOut[b] = tapSum * (b == 0u ? 16.5f : 26.0f);
                } else if (prt == 0x1Au) {
                    src = crossA[1u - b];
                } else if (prt == 0x1Bu) {
                    src = crossB[1u - b];
                } else if (prt == 0x17u && we == 0u) {
                    src = regs[b][reg];
                } else {
                    src = pipe[step];
                }

                const float prod = (k * kRegScale[reg]) * src;
                if (alu == 0x6u) acc = prod;
                else if (alu == 0x7u) acc += prod;
                if ((reg == 3u && prt == 0x17u && we != 0u &&
                    (step == 41u || step == 57u || step == 59u || step == 61u || step == 68u)) ||
                    (reg == 15u && prt == 0x00u && we == 0u &&
                    ((step >= 63u && step <= 65u) || (step >= 70u && step <= 75u)))) {
                    tapSum += prod;
                }
            }

            // R13/R15 intern tank-recirkulation i U22-tankene (2000..2850, 12000..12850, 22000..22850)
            const float rtSec = std::max (0.18f, std::min (16.0f, 0.95f * rtimScale));
            const float tankLen = std::max (120.0f, 850.0f * std::max (0.30f, std::min (1.25f, sizeScale)));
            const float gTank = std::min (0.968f, 0.94f * std::pow (10.0f, -3.0f * tankLen / (29761.0f * rtSec)));
            const float lpFb = std::max (0.48f, std::min (0.985f, 0.52f + 0.46f * dampAlpha));
            const float fbSig = lpFb * (regs[b][13] + regs[b][15] + 0.35f * tapSum) + (1.0f - lpFb) * fbLpState[b];
            fbLpState[b] = fbSig;
            const float fbDc = fbSig - fbPrev[b] + 0.995f * fbDcState[b]; fbPrev[b] = fbSig; fbDcState[b] = fbDc;
            const float fbInject = std::tanh (fbDc * gTank * 0.18f);
            dram[b][(ptr + static_cast<uint32_t> (2000.0f * std::max (0.30f, std::min (1.25f, sizeScale)))) & 0xFFFFu] += fbInject;
            dram[b][(ptr + static_cast<uint32_t> (12000.0f * std::max (0.30f, std::min (1.25f, sizeScale)))) & 0xFFFFu] -= fbInject;
            dram[b][(ptr + static_cast<uint32_t> (22000.0f * std::max (0.30f, std::min (1.25f, sizeScale)))) & 0xFFFFu] += fbInject * 0.85f;
            // DC-block på intern tank-feedback (R13/R15) så DC aldrig drifter
            // TDCY højfrekvens-dæmpning + DC-block på tank-udgangen
            lpState[b] = (1.0f - dampAlpha) * rawOut[b] + dampAlpha * lpState[b];
            const float dc = lpState[b] - hpX[b] + 0.9985f * hpY[b];
            hpX[b] = lpState[b];
            hpY[b] = dc;
            rawOut[b] = std::tanh (dc * 1.00f) * 0.72f;
        }

        ptr = (ptr - 1u) & 0xFFFFu;

        // SPRD stereo-bredde (0 = mono, >=128 = fuld ortogonal L/R stereo)
        const float cross = 0.50f * std::min (1.0f, std::max (0.0f, 1.0f - sprdNorm));
        outL = rawOut[0] * (1.0f - cross) + rawOut[1] * cross;
        outR = rawOut[1] * (1.0f - cross) + rawOut[0] * cross;
    }

    // Resampler automatisk mellem 29.761 kHz ASIC-rate og host sample rate (f.eks. 48 kHz)
    inline void processSample (float inL, float inR, float sizeScale, float rtimScale, float diffScale,
                               float dampAlpha, float spinHz, float spinDepth, float wandDepth,
                               float sprdNorm, float& outL, float& outR) {
        // Anti-aliasing 1-polet LP (~12.5 kHz) før 29.761 kHz ASIC-clock (eliminerer sample-hold skrat)
        inLpL = 0.62f * inL + 0.38f * inLpL;
        inLpR = 0.62f * inR + 0.38f * inLpR;
        lastRtimScale = rtimScale; lastDiffScale = diffScale; lastDampAlpha = dampAlpha;
        const double stepRatio = 29761.0 / fsHost;
        lastStepRatio = stepRatio;
        phaseAccum += stepRatio;
        while (phaseAccum >= 1.0) {
            phaseAccum -= 1.0;
            prevOut = currOut;
            tickAsic29k (inLpL * 0.90f, inLpR * 0.90f, sizeScale, rtimScale, diffScale, dampAlpha, spinHz, spinDepth, wandDepth, sprdNorm, currOut[0], currOut[1]);
        }
        const float frac = static_cast<float> (phaseAccum);
        outL = prevOut[0] * (1.0f - frac) + currOut[0] * frac;
        outR = prevOut[1] * (1.0f - frac) + currOut[1] * frac;
    }

private:
    double fsHost = 48000.0;
    double phaseAccum = 1.0;
    double lastStepRatio = 0.0;
    float lastRtimScale = 0.0f, lastDiffScale = 0.0f, lastDampAlpha = 0.0f, lastModL = 0.0f, lastModR = 0.0f;
    float inLpL = 0.0f;
    float inLpR = 0.0f;
    std::array<std::vector<float>, 2> dram;
    std::array<std::array<float, 16>, 2> regs {};
    std::array<float, 2> crossA { 0.0f, 0.0f }, crossB { 0.0f, 0.0f };
    std::array<float, 2> lpState { 0.0f, 0.0f }, fbLpState { 0.0f, 0.0f }, fbPrev { 0.0f, 0.0f }, fbDcState { 0.0f, 0.0f }, hpX { 0.0f, 0.0f }, hpY { 0.0f, 0.0f };
    std::array<float, 2> prevOut { 0.0f, 0.0f }, currOut { 0.0f, 0.0f };
    uint32_t ptr = 0;
    Lexicon300Modulator lfo;
};
