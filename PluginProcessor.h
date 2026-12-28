#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <array>
#include <atomic>
#include <cmath>
#include "engines/RichPlateEngine.h"
#include "engines/RandomHallEngine.h"
#include "engines/AmbienceEngine.h"

class ContemPlate300AudioProcessor : public juce::AudioProcessor,
                                     private juce::AudioProcessorValueTreeState::Listener,
                                     private juce::Timer {
public:
    ContemPlate300AudioProcessor();
    ~ContemPlate300AudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ContemPlate300"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 42.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void refreshPresetList();
    void saveUserPreset (const juce::String& presetName);
    juce::File getUserPresetsFolder() const;
    void syncAllMidiOut();

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<bool> mixLocked { false };
    std::atomic<int> activeAlgo { 0 };
    std::atomic<float> outLevelL { 0.0f };
    std::atomic<float> outLevelR { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void timerCallback() override;

    static constexpr int numMidiParams = 30;
    static constexpr std::array<const char*, numMidiParams> kMidiParamIDs {{
        "pdly", "size", "rtim", "bass", "tdcy", "shpe",
        "diff", "rand", "roll", "xovr", "sprd", "mix", "killdry", "link",
        "rlvl", "dly1", "fdb1", "dly2", "fdb2",
        "dly3", "lvl3", "dly4", "lvl4", "dly5",
        "lvl5", "fdb5", "dly6", "lvl6", "fdb6", "algo"
    }};
    static constexpr std::array<int, numMidiParams> kMidiCCNumbers {{
        14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27,
        28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43
    }};

    std::atomic<bool> receivingMidi { false };
    std::array<std::atomic<int>, numMidiParams> pendingMidiOutCC {};
    std::array<std::atomic<int>, numMidiParams> lastSentMidiCC {};
    std::array<std::atomic<juce::int64>, numMidiParams> midiLockoutUntilMs {};
    juce::CriticalSection midiQueueLock;
    juce::MidiBuffer safeOutgoingMidi;

    struct DelayLine {
        std::vector<float> buffer;
        int writePos = 0;
        void resize (int size) { buffer.assign (static_cast<size_t> (size), 0.0f); writePos = 0; }
        void push (float x) {
            buffer[static_cast<size_t> (writePos)] = x;
            if (++writePos >= static_cast<int> (buffer.size())) writePos = 0;
        }
        float readLinear (float delaySamples) const {
            const int size = static_cast<int> (buffer.size());
            if (size <= 2) return 0.0f;
            const float clamped = juce::jlimit (1.0f, static_cast<float> (size - 2), delaySamples);
            float r = static_cast<float> (writePos) - clamped;
            if (r < 0.0f) r += static_cast<float> (size);
            const int i1 = static_cast<int> (r) % size;
            const int i2 = (i1 + 1) % size;
            const float frac = r - std::floor (r);
            return buffer[static_cast<size_t> (i1)] * (1.0f - frac) + buffer[static_cast<size_t> (i2)] * frac;
        }
    };

    double fs = 44100.0;
    RichPlateEngine richPlateEngine;
    public:
    juce::String getRandomHallDiagJson() const { return juce::String (randomHallEngine.getDiagJson()); }
private:
    RandomHallEngine randomHallEngine;
    AmbienceEngine ambienceEngine;
    int currentPresetIndex = 0;
    std::vector<juce::File> userPresetFiles;

    DelayLine preDelayL, preDelayR;
    DelayLine echoLine1, echoLine2, echoLine3, echoLine4, echoLine5, echoLine6;

    static constexpr int numInputDiff = 4;
    std::array<DelayLine, numInputDiff> inDiffL, inDiffR;
    std::array<float, numInputDiff> inDiffBaseL {}, inDiffBaseR {};

    static constexpr int numTanks = 4;
    std::array<DelayLine, numTanks> tankAp1, tankDel1, tankAp2, tankDel2;
    std::array<float, numTanks> baseAp1 {}, baseDel1 {}, baseAp2 {}, baseDel2 {};
    std::array<float, numTanks> tankState {}, dampLow {}, dampHigh {}, dcX {}, dcY {};
    std::array<uint32_t, numTanks> rngState {{ 0x12345678u, 0x9ABCDEF0u, 0x0F1E2D3Cu, 0x4B5A6978u }};
    std::array<float, numTanks> randTarget {}, randSmooth {}, lfoPhase {};

    float inRollStateL = 0.0f, inRollStateR = 0.0f;
    float preEmphStateL = 0.0f, preEmphStateR = 0.0f;
    float deEmphStateL = 0.0f, deEmphStateR = 0.0f;
    float shapeEnvL = 0.0f, shapeEnvR = 0.0f;
    float lexLpStateL = 0.0f, lexLpStateR = 0.0f;

    std::atomic<float>* pSize    = nullptr;
    std::atomic<float>* pRtim    = nullptr;
    std::atomic<float>* pBass    = nullptr;
    std::atomic<float>* pTdcy    = nullptr;
    std::atomic<float>* pShpe    = nullptr;
    std::atomic<float>* pSprd    = nullptr;
    std::atomic<float>* pDiff    = nullptr;
    std::atomic<float>* pRand    = nullptr;
    std::atomic<float>* pWand    = nullptr;
    std::atomic<float>* pRoll    = nullptr;
    std::atomic<float>* pXovr    = nullptr;
    std::atomic<float>* pPdly    = nullptr;
    std::atomic<float>* pRlvl    = nullptr;
    std::atomic<float>* pShlf    = nullptr;
    std::atomic<float>* pMix     = nullptr;
    std::atomic<float>* pInlvl   = nullptr;
    std::atomic<float>* pLink    = nullptr;
    std::atomic<float>* pKilldry = nullptr;
    std::atomic<float>* pDly1    = nullptr;
    std::atomic<float>* pLvl1    = nullptr;
    std::atomic<float>* pFdb1    = nullptr;
    std::atomic<float>* pDly2    = nullptr;
    std::atomic<float>* pLvl2    = nullptr;
    std::atomic<float>* pFdb2    = nullptr;
    std::atomic<float>* pDly3    = nullptr;
    std::atomic<float>* pLvl3    = nullptr;
    std::atomic<float>* pDly4    = nullptr;
    std::atomic<float>* pLvl4    = nullptr;
    std::atomic<float>* pDly5    = nullptr;
    std::atomic<float>* pLvl5    = nullptr;
    std::atomic<float>* pFdb5    = nullptr;
    std::atomic<float>* pDly6    = nullptr;
    std::atomic<float>* pLvl6    = nullptr;
    std::atomic<float>* pFdb6    = nullptr;

    juce::SmoothedValue<float> smoothSize, smoothRtim, smoothBass, smoothTdcy,
                               smoothShpe, smoothSprd, smoothDiff, smoothRand,
                               smoothRlvl, smoothMix;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContemPlate300AudioProcessor)
};



