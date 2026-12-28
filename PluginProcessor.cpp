#include "PluginProcessor.h"
#include "PluginEditor.h"

struct RichPlatePreset { const char* name; int algo; float rtim, shpe, sprd, size, roll, pdly, bass, xovr, tdcy, diff, rand, wand, shlf, ddly, rlvl, dly1, fdb1, lvl1, dly2, fdb2, lvl2, dly3, fdb3, lvl3, dly4, fdb4, lvl4, dly5, lvl5, fdb5, dly6, lvl6, fdb6, mix; bool link; };
static constexpr std::array<RichPlatePreset, 33> kPresets {{
    { "P101 LARGE HALL", 1, 2.00f, 120.0f, 157.0f, 37.1f, 6961.0f, 0.0f, 1.20f, 200.0f, 7112.0f, 65.0f, 38.0f, 10100.0f, 0.0f, 0.0f, 0.0f, 14.0f, 0.0f, -48.0f, 20.0f, 0.0f, -48.0f, 40.0f, 0.0f, -48.0f, 48.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, false },
    { "P102 MEDIUM HALL", 1, 1.70f, 100.0f, 97.0f, 29.3f, 6300.0f, 0.0f, 1.20f, 200.0f, 4400.0f, 68.0f, 33.0f, 8016.0f, -6.0f, 0.0f, 0.0f, 14.0f, 0.0f, -48.0f, 20.0f, 0.0f, -48.0f, 40.0f, 0.0f, -48.0f, 48.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P103 SMALL HALL", 1, 1.10f, 70.0f, 64.0f, 23.6f, 7500.0f, 0.0f, 1.20f, 200.0f, 5500.0f, 65.0f, 28.0f, 6762.0f, -6.0f, 0.0f, 0.0f, 8.0f, 0.0f, -48.0f, 18.0f, 0.0f, -48.0f, 44.0f, 0.0f, -48.0f, 34.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P104 CHURCH", 1, 4.00f, 82.0f, 226.0f, 38.8f, 4000.0f, 36.0f, 1.50f, 900.0f, 2900.0f, 70.0f, 40.0f, 10100.0f, 0.0f, 0.0f, 0.0f, 32.0f, 0.0f, -8.0f, 26.0f, 0.0f, -7.0f, 374.0f, 12.0f, -14.0f, 462.0f, 12.0f, -18.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P105 ROOMS", 1, 0.70f, 52.0f, 82.0f, 19.1f, 6600.0f, 0.0f, 1.20f, 500.0f, 3600.0f, 65.0f, 38.0f, 6258.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, -12.0f, 20.0f, 0.0f, -10.0f, 40.0f, 0.0f, -48.0f, 48.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P106 REHURSALROOM", 1, 1.30f, 124.0f, 65.0f, 15.2f, 5100.0f, 0.0f, 0.40f, 2400.0f, 4400.0f, 98.0f, 0.0f, 0.0f, 0.0f, 0.0f, -4.0f, 56.0f, 0.0f, -48.0f, 60.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -10.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P107 CHAMBER", 1, 1.30f, 67.0f, 95.0f, 25.3f, 3400.0f, 2.0f, 1.50f, 400.0f, 4400.0f, 79.0f, 34.0f, 6258.0f, 0.0f, 0.0f, 0.0f, 8.0f, 0.0f, -7.0f, 20.0f, 0.0f, -7.0f, 40.0f, 0.0f, -48.0f, 48.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P108 LIVEDRUMROOM", 1, 1.00f, 168.0f, 11.0f, 18.6f, 8200.0f, 0.0f, 0.80f, 265.0f, 7500.0f, 18.0f, 34.0f, 11348.0f, 0.0f, 0.0f, 0.0f, 14.0f, 0.0f, -48.0f, 20.0f, 0.0f, -48.0f, 40.0f, 0.0f, -48.0f, 48.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P109 STUDIO A", 1, 0.50f, 95.0f, 120.0f, 24.8f, 4600.0f, 14.0f, 1.20f, 1000.0f, 5500.0f, 86.0f, 25.0f, 4914.0f, 0.0f, 0.0f, 0.0f, 18.0f, 0.0f, -6.0f, 6.0f, 0.0f, -8.0f, 38.0f, 0.0f, -48.0f, 20.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P110 STUDIO B", 1, 0.60f, 75.0f, 87.0f, 16.9f, 5500.0f, 4.0f, 1.20f, 1000.0f, 4400.0f, 57.0f, 34.0f, 2562.0f, 0.0f, 0.0f, -2.0f, 18.0f, 0.0f, -10.0f, 12.0f, 0.0f, -10.0f, 14.0f, 0.0f, -48.0f, 28.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P111 BRICK WALL", 1, 0.24f, 255.0f, 16.0f, 27.0f, 10100.0f, 6.0f, 3.00f, 1900.0f, 15900.0f, 31.0f, 45.0f, 210.0f, 0.0f, 0.0f, 0.0f, 38.0f, 0.0f, -3.0f, 66.0f, 0.0f, -3.0f, 50.0f, 0.0f, -3.0f, 64.0f, 0.0f, -3.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, false },
    { "P112 DEEP END", 1, 2.40f, 141.0f, 137.0f, 29.3f, 4000.0f, 20.0f, 2.00f, 500.0f, 4400.0f, 67.0f, 37.0f, 5922.0f, 0.0f, 0.0f, 0.0f, 76.0f, 0.0f, -1.0f, 50.0f, 0.0f, -2.0f, 612.0f, 18.0f, -14.0f, 600.0f, 18.0f, -14.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, false },
    { "P113 OIL TANKER", 1, 1.60f, 141.0f, 108.0f, 12.4f, 2900.0f, 14.0f, 2.00f, 500.0f, 4400.0f, 92.0f, 33.0f, 1890.0f, 0.0f, 0.0f, 0.0f, 28.0f, 0.0f, -1.0f, 12.0f, 0.0f, -2.0f, 62.0f, 12.0f, -3.0f, 54.0f, 12.0f, -3.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, false },
    { "P114 SYNTH HALL", 1, 3.70f, 0.0f, 0.0f, 22.0f, 4800.0f, 0.0f, 0.60f, 400.0f, 5500.0f, 99.0f, 30.0f, 147.0f, 0.0f, 0.0f, 0.0f, 12.0f, 0.0f, -48.0f, 16.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P115 DANCE HALL", 1, 1.40f, 135.0f, 129.0f, 20.3f, 8500.0f, 44.0f, 1.20f, 1400.0f, 7500.0f, 98.0f, 18.0f, 4410.0f, 0.0f, 0.0f, 0.0f, 6.0f, 0.0f, -4.0f, 22.0f, 0.0f, -4.0f, 40.0f, 0.0f, -48.0f, 48.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P116 AMBIENCE", 4, 2.00f, 0.0f, 0.0f, 29.3f, 5000.0f, 0.0f, 1.00f, 400.0f, 5000.0f, 75.0f, 30.0f, 7098.0f, 0.0f, 0.0f, -14.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P117 IN A ROOM", 4, 0.90f, 0.0f, 0.0f, 9.0f, 5000.0f, 7.3f, 1.00f, 400.0f, 5000.0f, 79.0f, 15.0f, 63.0f, 0.0f, 0.0f, -7.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P118 STAIRWELL", 4, 3.52f, 0.0f, 0.0f, 25.9f, 4400.0f, 23.6f, 1.00f, 400.0f, 20000.0f, 99.0f, 0.0f, 0.0f, 0.0f, 0.0f, -4.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P119 HANGAR", 4, 6.42f, 0.0f, 0.0f, 37.7f, 5500.0f, 26.1f, 1.00f, 400.0f, 5000.0f, 34.0f, 33.0f, 7434.0f, 0.0f, 56.5f, -8.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P120 MARBLEFOYER", 4, 2.90f, 0.0f, 0.0f, 19.7f, 5000.0f, 0.0f, 1.00f, 400.0f, 5000.0f, 63.0f, 26.0f, 2730.0f, 0.0f, 17.5f, -7.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P121 EARLY REFLECT", 4, 0.30f, 0.0f, 0.0f, 8.5f, 5000.0f, 0.1f, 1.00f, 400.0f, 5000.0f, 59.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P122 LECTURE HALL", 4, 1.10f, 0.0f, 0.0f, 24.8f, 5000.0f, 27.7f, 1.00f, 400.0f, 5000.0f, 32.0f, 34.0f, 9450.0f, 0.0f, 0.0f, -12.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P123 CAR INTERIOR", 4, 0.30f, 0.0f, 0.0f, 4.5f, 5000.0f, 0.0f, 1.00f, 400.0f, 5000.0f, 0.0f, 18.0f, 1008.0f, 0.0f, 0.0f, -6.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P124 SCORE STAGE", 4, 2.10f, 0.0f, 0.0f, 20.3f, 5000.0f, 9.6f, 1.00f, 400.0f, 5000.0f, 94.0f, 9.0f, 6426.0f, 0.0f, 0.0f, -4.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P125 GATE IT!!", 4, 0.15f, 0.0f, 0.0f, 14.1f, 5000.0f, 0.0f, 1.00f, 400.0f, 5000.0f, 59.0f, 33.0f, 6426.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P126 RICH PLATE", 0, 1.70f, 16.0f, 31.0f, 24.2f, 14200.0f, 0.0f, 1.00f, 800.0f, 12800.0f, 99.0f, 82.0f, 0.0f, 0.0f, 0.0f, 0.0f, 500.0f, 0.0f, -48.0f, 500.0f, 0.0f, -48.0f, 30.0f, 0.0f, -48.0f, 38.0f, 0.0f, -48.0f, 74.0f, -48.0f, 0.0f, 250.0f, -48.0f, 0.0f, 1.00f, true },
    { "P127 GLOSSY PLATE", 0, 1.80f, 24.0f, 20.0f, 20.3f, 26500.0f, 0.0f, 0.60f, 200.0f, 21200.0f, 99.0f, 64.0f, 0.0f, 0.0f, 0.0f, 0.0f, 90.0f, 0.0f, -48.0f, 92.0f, 0.0f, -48.0f, 30.0f, 0.0f, 0.0f, 20.0f, 0.0f, 0.0f, 8.0f, -3.0f, 0.0f, 16.0f, -3.0f, 0.0f, 1.00f, true },
    { "P128 WARM PLATE", 0, 1.20f, 115.0f, 74.0f, 18.6f, 7500.0f, 0.0f, 1.20f, 2500.0f, 8900.0f, 83.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 90.0f, 0.0f, -48.0f, 92.0f, 0.0f, -48.0f, 30.0f, 0.0f, -48.0f, 20.0f, 0.0f, -48.0f, 8.0f, -48.0f, 0.0f, 16.0f, -48.0f, 0.0f, 1.00f, true },
    { "P129 PERC PLATE", 0, 1.10f, 15.0f, 29.0f, 16.3f, 8500.0f, 0.0f, 0.80f, 1400.0f, 10600.0f, 87.0f, 77.0f, 0.0f, 0.0f, 0.0f, 0.0f, 90.0f, 0.0f, -48.0f, 92.0f, 0.0f, -48.0f, 18.0f, 0.0f, -4.0f, 8.0f, 0.0f, -4.0f, 8.0f, -48.0f, 0.0f, 16.0f, -48.0f, 0.0f, 1.00f, true },
    { "P130 CONTEM-PLATE", 0, 1.70f, 22.0f, 50.0f, 29.8f, 9700.0f, 0.0f, 0.80f, 600.0f, 8900.0f, 99.0f, 22.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 6.0f, 0.0f, -8.0f, 22.0f, 0.0f, -6.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 0.0f, 1.00f, true },
    { "P131 EKO PLATE", 0, 1.50f, 0.0f, 0.0f, 28.7f, 8500.0f, 10.0f, 1.00f, 1000.0f, 6300.0f, 67.0f, 46.0f, 0.0f, 0.0f, 0.0f, -4.0f, 660.0f, 43.0f, -48.0f, 628.0f, -37.0f, -48.0f, 30.0f, 0.0f, -4.0f, 34.0f, 0.0f, -4.0f, 54.0f, -4.0f, 25.0f, 28.0f, -4.0f, 25.0f, 1.00f, true },
    { "P132 BRIGHT PLATE", 0, 1.30f, 0.0f, 0.0f, 23.1f, 10600.0f, 0.0f, 1.00f, 1000.0f, 12800.0f, 88.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -48.0f, 0.0f, 0.0f, -48.0f, 2.0f, 0.0f, -2.0f, 14.0f, 0.0f, -2.0f, 14.0f, -2.0f, 0.0f, 2.0f, -2.0f, 0.0f, 1.00f, true },
    { "P133 ROUND PLATE", 0, 0.70f, 0.0f, 0.0f, 27.6f, 15000.0f, 0.0f, 2.00f, 3600.0f, 5500.0f, 99.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 582.0f, 0.0f, -48.0f, 592.0f, 0.0f, -48.0f, 30.0f, 0.0f, -48.0f, 38.0f, 0.0f, -48.0f, 18.0f, -3.0f, 0.0f, 10.0f, -3.0f, 0.0f, 1.00f, true }
}};

ContemPlate300AudioProcessor::ContemPlate300AudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout()) {
    for (int i = 0; i < numMidiParams; ++i) {
        const size_t idx = static_cast<size_t> (i);
        pendingMidiOutCC[idx].store (-1);
        lastSentMidiCC[idx].store (-1);
        midiLockoutUntilMs[idx].store (0);
        apvts.addParameterListener (kMidiParamIDs[idx], this);
    }
    apvts.addParameterListener ("algo", this);
    refreshPresetList();
    startTimerHz (30);
}

ContemPlate300AudioProcessor::~ContemPlate300AudioProcessor() {
    stopTimer();
    apvts.removeParameterListener ("algo", this);
    for (int i = 0; i < numMidiParams; ++i)
        apvts.removeParameterListener (kMidiParamIDs[static_cast<size_t> (i)], this);
}

void ContemPlate300AudioProcessor::parameterChanged (const juce::String& parameterID, float newValue) {
    if (parameterID == "algo") {
        if (! receivingMidi.load())
            activeAlgo.store (juce::jlimit (0, 2, static_cast<int> (std::lround (newValue))));
        return;
    }
    if (receivingMidi.load()) return;
    static float lastLinkSize = -1.0f;
    if (parameterID == "size") {
        const bool isLinked = apvts.getRawParameterValue ("link") && apvts.getRawParameterValue ("link")->load() > 0.5f;
        if (isLinked && lastLinkSize > 1.0f && newValue > 1.0f && std::abs (newValue - lastLinkSize) > 0.01f) {
            if (auto* rtimP = apvts.getParameter ("rtim")) {
                const float curRtim = apvts.getRawParameterValue ("rtim")->load();
                const float nextRtim = juce::jlimit (0.08f, 60.49f, curRtim * (newValue / lastLinkSize));
                receivingMidi.store (true);
                rtimP->setValueNotifyingHost (rtimP->convertTo0to1 (nextRtim));
                receivingMidi.store (false);
            }
        }
        lastLinkSize = newValue;
    } else if (parameterID == "link" && newValue > 0.5f) {
        if (auto* sz = apvts.getRawParameterValue ("size")) lastLinkSize = sz->load();
    }
    const auto now = juce::Time::currentTimeMillis();
    for (int i = 0; i < numMidiParams; ++i) {
        const size_t idx = static_cast<size_t> (i);
        if (parameterID == kMidiParamIDs[idx]) {
            if (now < midiLockoutUntilMs[idx].load()) return;
            if (auto* param = apvts.getParameter (parameterID)) {
                const int ccVal = juce::jlimit (0, 127, static_cast<int> (std::round (param->convertTo0to1 (newValue) * 127.0f)));
                if (ccVal != lastSentMidiCC[idx].load()) pendingMidiOutCC[idx].store (ccVal);
            }
            break;
        }
    }
}

void ContemPlate300AudioProcessor::timerCallback() {
    const auto now = juce::Time::currentTimeMillis();
    juce::MidiBuffer batch;
    for (int i = 0; i < numMidiParams; ++i) {
        const size_t idx = static_cast<size_t> (i);
        if (now < midiLockoutUntilMs[idx].load()) { pendingMidiOutCC[idx].store (-1); continue; }
        const int outVal = pendingMidiOutCC[idx].exchange (-1);
        if (outVal >= 0 && outVal != lastSentMidiCC[idx].load()) {
            lastSentMidiCC[idx].store (outVal);
            batch.addEvent (juce::MidiMessage::controllerEvent (1, kMidiCCNumbers[idx], outVal), 0);
        }
    }
    if (! batch.isEmpty()) {
        const juce::ScopedLock sl (midiQueueLock);
        safeOutgoingMidi.addEvents (batch, 0, -1, 0);
    }
}
void ContemPlate300AudioProcessor::syncAllMidiOut() {
    for (int i = 0; i < numMidiParams; ++i) {
        const size_t idx = static_cast<size_t> (i);
        if (auto* param = apvts.getParameter (kMidiParamIDs[idx])) {
            const int ccVal = juce::jlimit (0, 127, static_cast<int> (std::round (param->getValue() * 127.0f)));
            midiLockoutUntilMs[idx].store (0);
            lastSentMidiCC[idx].store (-1);
            pendingMidiOutCC[idx].store (ccVal);
        }
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout ContemPlate300AudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("rtim", "RTIM", juce::NormalisableRange<float> (0.02f, 60.49f, 0.01f, 0.42f), 2.15f, "s"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("shpe", "SHPE", juce::NormalisableRange<float> (0.0f, 255.0f, 1.0f), 110.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("sprd", "SPRD", juce::NormalisableRange<float> (0.0f, 250.0f, 1.0f), 128.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("size", "SIZE", juce::NormalisableRange<float> (4.0f, 39.4f, 0.1f), 28.0f, "m"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("roll", "ROLL", juce::NormalisableRange<float> (100.0f, 26500.0f, 10.0f, 0.40f), 18500.0f, "Hz"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("pdly", "PDLY", juce::NormalisableRange<float> (0.0f, 1000.0f, 1.0f, 0.55f), 32.0f, "ms"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("bass", "BASS", juce::NormalisableRange<float> (0.20f, 4.00f, 0.01f, 0.65f), 0.95f, "x"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("xovr", "XOVR", juce::NormalisableRange<float> (100.0f, 26500.0f, 10.0f, 0.35f), 260.0f, "Hz"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("tdcy", "TDCY", juce::NormalisableRange<float> (500.0f, 21200.0f, 10.0f, 0.45f), 10800.0f, "Hz"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("diff", "DIFF", juce::NormalisableRange<float> (0.0f, 99.0f, 1.0f), 84.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("rand", "RAND", juce::NormalisableRange<float> (0.0f, 48.0f, 1.0f), 38.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("mix",  "MIX",  juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.00f));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("link", "LINK", true));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("killdry", "KILL DRY", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("inlvl", "IN LVL", juce::NormalisableRange<float> (-24.0f, 24.0f, 0.5f), 0.0f, juce::AudioParameterFloatAttributes().withAutomatable (false)));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("wand", "WAND", juce::NormalisableRange<float> (0.0f, 37100.0f, 1.0f), 6258.0f, "u"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("shlf", "SHLF", juce::NormalisableRange<float> (-48.0f, 0.0f, 0.5f), 0.0f, "dB"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("ddly", "DDLY", juce::NormalisableRange<float> (0.0f, 500.0f, 0.5f), 0.0f, "ms"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lvl1", "LVL1", juce::NormalisableRange<float> (-48.0f, 0.0f, [](float,float,float v){int i=int(std::lround(v*49.0f));return i<=0?-48.0f:-24.0f+0.5f*(i-1);}, [](float,float,float v){return v<=-36.0f?0.0f:(1.0f+std::round((juce::jlimit(-24.0f,0.0f,v)+24.0f)*2.0f))/49.0f;}, [](float,float,float v){return v<=-36.0f?-48.0f:std::round(juce::jlimit(-24.0f,0.0f,v)*2.0f)*0.5f;}), -48.0f, "dB"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lvl2", "LVL2", juce::NormalisableRange<float> (-48.0f, 0.0f, [](float,float,float v){int i=int(std::lround(v*49.0f));return i<=0?-48.0f:-24.0f+0.5f*(i-1);}, [](float,float,float v){return v<=-36.0f?0.0f:(1.0f+std::round((juce::jlimit(-24.0f,0.0f,v)+24.0f)*2.0f))/49.0f;}, [](float,float,float v){return v<=-36.0f?-48.0f:std::round(juce::jlimit(-24.0f,0.0f,v)*2.0f)*0.5f;}), -48.0f, "dB"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("rlvl", "RLVL", juce::NormalisableRange<float> (-48.0f, 0.0f, 0.5f), 0.0f, "dB"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("dly1", "DLY1", juce::NormalisableRange<float> (0.0f, 1000.0f, 1.0f, 0.55f), 46.0f, "ms"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("fdb1", "FDB1", juce::NormalisableRange<float> (-60.0f, 60.0f, 1.0f), 15.0f, "%"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("dly2", "DLY2", juce::NormalisableRange<float> (0.0f, 1000.0f, 1.0f, 0.55f), 62.0f, "ms"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("fdb2", "FDB2", juce::NormalisableRange<float> (-60.0f, 60.0f, 1.0f), -15.0f, "%"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("dly3", "DLY3", juce::NormalisableRange<float> (0.0f, 2800.0f, 1.0f, 0.55f), 84.0f, "ms"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("fdb3", "FDB3", juce::NormalisableRange<float> (-93.0f, 93.0f, 1.0f), 0.0f, "%"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lvl3", "LVL3", juce::NormalisableRange<float> (-48.0f, 0.0f, [](float,float,float v){int i=int(std::lround(v*49.0f));return i<=0?-48.0f:-24.0f+0.5f*(i-1);}, [](float,float,float v){return v<=-36.0f?0.0f:(1.0f+std::round((juce::jlimit(-24.0f,0.0f,v)+24.0f)*2.0f))/49.0f;}, [](float,float,float v){return v<=-36.0f?-48.0f:std::round(juce::jlimit(-24.0f,0.0f,v)*2.0f)*0.5f;}), -14.0f, "dB"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("dly4", "DLY4", juce::NormalisableRange<float> (0.0f, 2800.0f, 1.0f, 0.55f), 112.0f, "ms"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("fdb4", "FDB4", juce::NormalisableRange<float> (-93.0f, 93.0f, 1.0f), 0.0f, "%"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lvl4", "LVL4", juce::NormalisableRange<float> (-48.0f, 0.0f, [](float,float,float v){int i=int(std::lround(v*49.0f));return i<=0?-48.0f:-24.0f+0.5f*(i-1);}, [](float,float,float v){return v<=-36.0f?0.0f:(1.0f+std::round((juce::jlimit(-24.0f,0.0f,v)+24.0f)*2.0f))/49.0f;}, [](float,float,float v){return v<=-36.0f?-48.0f:std::round(juce::jlimit(-24.0f,0.0f,v)*2.0f)*0.5f;}), -15.0f, "dB"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("dly5", "DLY5", juce::NormalisableRange<float> (0.0f, 2800.0f, 1.0f, 0.55f), 165.0f, "ms"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lvl5", "LVL5", juce::NormalisableRange<float> (-48.0f, 0.0f, [](float,float,float v){int i=int(std::lround(v*49.0f));return i<=0?-48.0f:-24.0f+0.5f*(i-1);}, [](float,float,float v){return v<=-36.0f?0.0f:(1.0f+std::round((juce::jlimit(-24.0f,0.0f,v)+24.0f)*2.0f))/49.0f;}, [](float,float,float v){return v<=-36.0f?-48.0f:std::round(juce::jlimit(-24.0f,0.0f,v)*2.0f)*0.5f;}), -20.0f, "dB"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("fdb5", "FDB5", juce::NormalisableRange<float> (-93.0f, 93.0f, 1.0f), 10.0f, "%"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("dly6", "DLY6", juce::NormalisableRange<float> (0.0f, 2800.0f, 1.0f, 0.55f), 210.0f, "ms"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lvl6", "LVL6", juce::NormalisableRange<float> (-48.0f, 0.0f, [](float,float,float v){int i=int(std::lround(v*49.0f));return i<=0?-48.0f:-24.0f+0.5f*(i-1);}, [](float,float,float v){return v<=-36.0f?0.0f:(1.0f+std::round((juce::jlimit(-24.0f,0.0f,v)+24.0f)*2.0f))/49.0f;}, [](float,float,float v){return v<=-36.0f?-48.0f:std::round(juce::jlimit(-24.0f,0.0f,v)*2.0f)*0.5f;}), -21.0f, "dB"));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("fdb6", "FDB6", juce::NormalisableRange<float> (-93.0f, 93.0f, 1.0f), -10.0f, "%"));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("algo","ALGO",juce::StringArray{"RICH PLATE","RANDOM HALL","AMBIENCE"},0));
    return { p.begin(), p.end() };
}
int ContemPlate300AudioProcessor::getNumPrograms() { return static_cast<int> (kPresets.size() + userPresetFiles.size()); }
int ContemPlate300AudioProcessor::getCurrentProgram() { return currentPresetIndex; }
const juce::String ContemPlate300AudioProcessor::getProgramName (int index) {
    if (index < 0 || index >= getNumPrograms()) return {};
    if (index < static_cast<int> (kPresets.size())) return kPresets[static_cast<size_t> (index)].name;
    return userPresetFiles[static_cast<size_t> (index - static_cast<int> (kPresets.size()))].getFileNameWithoutExtension();
}

juce::File ContemPlate300AudioProcessor::getUserPresetsFolder() const {
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("ContemPlate300").getChildFile ("Presets");
    if (! dir.exists()) dir.createDirectory();
    return dir;
}

void ContemPlate300AudioProcessor::refreshPresetList() {
    userPresetFiles.clear();
    auto folder = getUserPresetsFolder();
    auto files = folder.findChildFiles (juce::File::findFiles, false, "*.xml");
    files.sort();
    for (auto& f : files) userPresetFiles.push_back (f);
}

void ContemPlate300AudioProcessor::saveUserPreset (const juce::String& presetName) {
    const auto safeName = juce::File::createLegalFileName (presetName.trim());
    if (safeName.isEmpty()) return;
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) {
        auto file = getUserPresetsFolder().getChildFile (safeName + ".xml");
        xml->writeTo (file);
        apvts.addParameterListener ("algo", this);
    refreshPresetList();
        for (size_t i = 0; i < userPresetFiles.size(); ++i)
            if (userPresetFiles[i] == file) { currentPresetIndex = static_cast<int> (kPresets.size() + i); break; }
        updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
    }
}

void ContemPlate300AudioProcessor::setCurrentProgram (int index) {
    if (index < 0 || index >= getNumPrograms()) return;
    receivingMidi.store (true);
    currentPresetIndex = index;
    const float lockedMixNorm = (mixLocked.load() && apvts.getParameter ("mix") != nullptr)
                                ? apvts.getParameter ("mix")->getValue() : -1.0f;
    if (index < static_cast<int> (kPresets.size())) {
        const auto& p = kPresets[static_cast<size_t> (index)];
                auto setVal = [this] (const char* id, float val) { apvts.getParameterAsValue (id).setValue (val); if (auto* pm = apvts.getParameter (id)) pm->setValueNotifyingHost (pm->convertTo0to1 (val)); };
        const int mappedAlgo = (p.algo == 0) ? 0 : (p.algo == 4 ? 2 : 1); apvts.getParameterAsValue ("algo").setValue (mappedAlgo); if (auto* pm = apvts.getParameter ("algo")) pm->setValueNotifyingHost (mappedAlgo / 2.0f);
        setVal ("rtim", p.rtim); setVal ("shpe", p.shpe); setVal ("sprd", p.sprd); setVal ("size", p.size);
        setVal ("tdcy", p.tdcy); setVal ("pdly", p.pdly); setVal ("bass", p.bass); setVal ("roll", p.roll);
        setVal ("xovr", p.xovr); setVal ("diff", p.diff); setVal ("rand", p.rand); setVal ("wand", p.wand);
        setVal ("rlvl", p.rlvl); setVal ("shlf", p.shlf); setVal ("ddly", p.ddly);
        setVal ("dly1", p.dly1); setVal ("lvl1", p.lvl1); setVal ("fdb1", p.fdb1);
        setVal ("dly2", p.dly2); setVal ("lvl2", p.lvl2); setVal ("fdb2", p.fdb2);
        setVal ("dly3", p.dly3); setVal ("fdb3", p.fdb3); setVal ("lvl3", p.lvl3); setVal ("dly4", p.dly4); setVal ("fdb4", p.fdb4); setVal ("lvl4", p.lvl4);
        setVal ("dly5", p.dly5); setVal ("lvl5", p.lvl5); setVal ("fdb5", p.fdb5);
        setVal ("dly6", p.dly6); setVal ("lvl6", p.lvl6); setVal ("fdb6", p.fdb6);
        setVal ("mix", p.mix);   setVal ("link", p.link ? 1.0f : 0.0f);
        activeAlgo.store ((p.algo == 0) ? 0 : (p.algo == 4 ? 2 : 1));
    } else {
        const auto& f = userPresetFiles[static_cast<size_t> (index - static_cast<int> (kPresets.size()))];
        if (auto xml = juce::XmlDocument::parse (f))
            if (xml->hasTagName (apvts.state.getType())) {
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
                if (auto* rawA = apvts.getRawParameterValue ("algo"))
                    activeAlgo.store (juce::jlimit (0, 2, static_cast<int> (std::lround (rawA->load()))));
            }
    }
    if (lockedMixNorm >= 0.0f)
        if (auto* mp = apvts.getParameter ("mix"))
            mp->setValueNotifyingHost (lockedMixNorm);
    auto snapS = [this] (juce::SmoothedValue<float>& s, const char* id) {
        if (auto* p = apvts.getRawParameterValue (id)) s.setCurrentAndTargetValue (p->load());
    };
    snapS (smoothSize, "size"); snapS (smoothRtim, "rtim");
    snapS (smoothBass, "bass"); snapS (smoothTdcy, "tdcy");
    snapS (smoothShpe, "shpe"); snapS (smoothSprd, "sprd");
    snapS (smoothDiff, "diff"); snapS (smoothRand, "rand");
    snapS (smoothRlvl, "rlvl"); snapS (smoothMix,  "mix");
    receivingMidi.store (false);
    syncAllMidiOut();
    updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
}

void ContemPlate300AudioProcessor::getStateInformation (juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) {
        for (auto* child : xml->getChildIterator()) {
            if (child->getStringAttribute ("id") == "inlvl") {
                xml->removeChildElement (child, true);
                break;
            }
        }
        xml->setAttribute ("presetIndex", currentPresetIndex);
        xml->setAttribute ("presetName", getProgramName (currentPresetIndex));
        copyXmlToBinary (*xml, destData);
    }
}

void ContemPlate300AudioProcessor::setStateInformation (const void* data, int sizeInBytes) {
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType())) {
            const float keepInLvl = apvts.getRawParameterValue ("inlvl") ? apvts.getRawParameterValue ("inlvl")->load() : 0.0f;
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            if (auto* pIn = apvts.getParameter ("inlvl"))
                pIn->setValueNotifyingHost (pIn->convertTo0to1 (keepInLvl));
            if (auto* rawA = apvts.getRawParameterValue ("algo"))
                activeAlgo.store (juce::jlimit (0, 2, static_cast<int> (std::lround (rawA->load()))));
            const auto savedName = xml->getStringAttribute ("presetName");
            int matchedIdx = -1;
            if (savedName.isNotEmpty()) {
                for (int i = 0; i < getNumPrograms(); ++i)
                    if (getProgramName (i) == savedName) { matchedIdx = i; break; }
            }
            if (matchedIdx < 0 && xml->hasAttribute ("presetIndex")) {
                const int idx = xml->getIntAttribute ("presetIndex", currentPresetIndex);
                if (idx >= 0 && idx < getNumPrograms()) matchedIdx = idx;
            }
            if (matchedIdx >= 0) currentPresetIndex = matchedIdx;
            syncAllMidiOut();
            updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
        }
}
void ContemPlate300AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock) {
    juce::ignoreUnused (samplesPerBlock);
    fs = std::max (8000.0, sampleRate);
    richPlateEngine.prepare(fs); randomHallEngine.prepare(fs); ambienceEngine.prepare(fs);
    const float sr = static_cast<float> (fs);
    const float lexScale = sr / 29761.0f;

    preDelayL.resize (static_cast<int> (sr * 1.05f) + 64);
    preDelayR.resize (static_cast<int> (sr * 1.05f) + 64);
    echoLine1.resize (static_cast<int> (sr * 2.05f) + 64);
    echoLine2.resize (static_cast<int> (sr * 2.05f) + 64);
    echoLine3.resize (static_cast<int> (sr * 1.05f) + 64);
    echoLine4.resize (static_cast<int> (sr * 1.05f) + 64);
    echoLine5.resize (static_cast<int> (sr * 2.85f) + 64);
    echoLine6.resize (static_cast<int> (sr * 2.85f) + 64);

    static constexpr std::array<float, numInputDiff> kInDiffL {{ 173.0f, 257.0f, 443.0f, 659.0f }};
    static constexpr std::array<float, numInputDiff> kInDiffR {{ 181.0f, 271.0f, 461.0f, 677.0f }};
    for (int i = 0; i < numInputDiff; ++i) {
        const size_t idx = static_cast<size_t> (i);
        inDiffBaseL[idx] = kInDiffL[idx] * lexScale;
        inDiffBaseR[idx] = kInDiffR[idx] * lexScale;
        inDiffL[idx].resize (static_cast<int> (inDiffBaseL[idx] * 2.5f) + 64);
        inDiffR[idx].resize (static_cast<int> (inDiffBaseR[idx] * 2.5f) + 64);
    }

    static constexpr std::array<float, numTanks> kAp1  {{  673.0f,  829.0f,  977.0f, 1151.0f }};
    static constexpr std::array<float, numTanks> kDel1 {{ 4457.0f, 4813.0f, 5231.0f, 5647.0f }};
    static constexpr std::array<float, numTanks> kAp2  {{ 1789.0f, 2069.0f, 2383.0f, 2693.0f }};
    static constexpr std::array<float, numTanks> kDel2 {{ 3371.0f, 3691.0f, 4027.0f, 4397.0f }};

    for (int t = 0; t < numTanks; ++t) {
        const size_t idx = static_cast<size_t> (t);
        baseAp1[idx]  = kAp1[idx]  * lexScale;
        baseDel1[idx] = kDel1[idx] * lexScale;
        baseAp2[idx]  = kAp2[idx]  * lexScale;
        baseDel2[idx] = kDel2[idx] * lexScale;

        tankAp1[idx].resize  (static_cast<int> (baseAp1[idx]  * 2.2f) + 128);
        tankDel1[idx].resize (static_cast<int> (baseDel1[idx] * 2.2f) + 128);
        tankAp2[idx].resize  (static_cast<int> (baseAp2[idx]  * 2.2f) + 128);
        tankDel2[idx].resize (static_cast<int> (baseDel2[idx] * 2.2f) + 128);

        tankState[idx] = 0.0f;
        dampLow[idx] = dampHigh[idx] = 0.0f;
        dcX[idx] = dcY[idx] = 0.0f;
        randTarget[idx] = randSmooth[idx] = 0.0f;
        lfoPhase[idx] = 0.23f * static_cast<float> (t);
    }

    inRollStateL = inRollStateR = 0.0f;
    preEmphStateL = preEmphStateR = 0.0f;
    deEmphStateL = deEmphStateR = 0.0f;
    shapeEnvL = shapeEnvR = 0.0f;

    const double rampSec = 0.025;
    smoothSize.reset (fs, rampSec); smoothRtim.reset (fs, rampSec);
    smoothBass.reset (fs, rampSec); smoothTdcy.reset (fs, rampSec);
    smoothShpe.reset (fs, rampSec); smoothSprd.reset (fs, rampSec);
    smoothDiff.reset (fs, rampSec); smoothRand.reset (fs, rampSec);
    smoothRlvl.reset (fs, rampSec); smoothMix.reset (fs, rampSec);

    smoothSize.setCurrentAndTargetValue (apvts.getRawParameterValue ("size")->load());
    smoothRtim.setCurrentAndTargetValue (apvts.getRawParameterValue ("rtim")->load());
    smoothBass.setCurrentAndTargetValue (apvts.getRawParameterValue ("bass")->load());
    smoothTdcy.setCurrentAndTargetValue (apvts.getRawParameterValue ("tdcy")->load());
    smoothShpe.setCurrentAndTargetValue (apvts.getRawParameterValue ("shpe")->load());
    smoothSprd.setCurrentAndTargetValue (apvts.getRawParameterValue ("sprd")->load());
    smoothDiff.setCurrentAndTargetValue (apvts.getRawParameterValue ("diff")->load());
    smoothRand.setCurrentAndTargetValue (apvts.getRawParameterValue ("rand")->load());
    smoothRlvl.setCurrentAndTargetValue (apvts.getRawParameterValue ("rlvl")->load());
    smoothMix.setCurrentAndTargetValue  (apvts.getRawParameterValue ("mix")->load());
}
void ContemPlate300AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int totalInputChannels = getTotalNumInputChannels();
    const int totalOutputChannels = getTotalNumOutputChannels();

    for (int ch = totalInputChannels; ch < totalOutputChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    if (! midiMessages.isEmpty()) {
        const auto now = juce::Time::currentTimeMillis();
        receivingMidi.store (true);
        for (const auto metadata : midiMessages) {
            const auto msg = metadata.getMessage();
            if (msg.isController()) {
                const int ccNum = msg.getControllerNumber();
                const int ccVal = msg.getControllerValue();
                for (int i = 0; i < numMidiParams; ++i) {
                    const size_t idx = static_cast<size_t> (i);
                    if (kMidiCCNumbers[idx] == ccNum) {
                        midiLockoutUntilMs[idx].store (now + 180);
                        lastSentMidiCC[idx].store (ccVal);
                        pendingMidiOutCC[idx].store (-1);
                        if (auto* p = apvts.getParameter (kMidiParamIDs[idx]))
                            p->setValueNotifyingHost (static_cast<float> (ccVal) / 127.0f);
                        break;
                    }
                }
            }
        }
        receivingMidi.store (false);
    }

    midiMessages.clear();
    {
        const juce::ScopedLock sl (midiQueueLock);
        if (! safeOutgoingMidi.isEmpty()) {
            midiMessages.addEvents (safeOutgoingMidi, 0, numSamples, 0);
            safeOutgoingMidi.clear();
        }
    }

    if (numSamples == 0 || totalOutputChannels == 0) return;
    int aIdx = activeAlgo.load(); if (aIdx >= 0 && aIdx <= 2) {
        auto gv=[&](const char* id,float d){auto* v=apvts.getRawParameterValue(id);return v?v->load():d;};
        if (aIdx == 0) {
            RichPlateEngine::Params rp{gv("size",29.8f),gv("rtim",1.7f),gv("bass",0.8f),gv("tdcy",8900.0f),gv("shpe",22.0f),gv("sprd",50.0f),gv("diff",99.0f),gv("rand",22.0f),gv("wand",0.0f),gv("roll",9700.0f),gv("xovr",600.0f),gv("pdly",0.0f),gv("rlvl",0.0f),gv("shlf",0.0f),gv("mix",1.0f),gv("inlvl",0.0f),gv("link",1.0f)>0.5f,gv("killdry",0.0f)>0.5f,gv("dly1",0.0f),gv("lvl1",-48.0f),gv("dly2",0.0f),gv("lvl2",-48.0f),gv("dly3",6.0f),gv("lvl3",-8.0f),gv("fdb3",0.0f),gv("dly4",22.0f),gv("lvl4",-6.0f),gv("fdb4",0.0f),false,gv("ddly",0.0f)};
            float pL=0.0f,pR=0.0f; auto* c0=buffer.getWritePointer(0); auto* c1=totalOutputChannels>1?buffer.getWritePointer(1):c0; const float* r1=totalInputChannels>1?buffer.getReadPointer(1):c0;
            richPlateEngine.process(c0,c1,r1,numSamples,totalOutputChannels,rp,gv("fdb1",0.0f),gv("fdb2",0.0f),gv("dly5",0.0f),gv("lvl5",-48.0f),gv("fdb5",0.0f),gv("dly6",0.0f),gv("lvl6",-48.0f),gv("fdb6",0.0f),pL,pR);
            outLevelL.store(pL); outLevelR.store(pR); return;
        }
        if (aIdx == 1 || aIdx == 2) {
        auto gv=[&](const char* id,float d){auto* v=apvts.getRawParameterValue(id);return v?v->load():d;};
        RandomHallEngine::Params rp{gv("size",37.1f),gv("rtim",2.0f),gv("bass",1.2f),gv("tdcy",7112.0f),gv("shpe",120.0f),gv("sprd",157.0f),gv("diff",65.0f),gv("rand",38.0f),gv("wand",10100.0f),gv("roll",6961.0f),gv("xovr",200.0f),gv("pdly",0.0f),gv("rlvl",0.0f),gv("shlf",-6.0f),gv("mix",1.0f),gv("inlvl",0.0f),gv("link",1.0f)>0.5f,gv("killdry",0.0f)>0.5f,gv("dly1",0.0f),gv("lvl1",-48.0f),gv("dly2",0.0f),gv("lvl2",-48.0f),gv("dly3",0.0f),gv("lvl3",-48.0f),gv("fdb3",0.0f),gv("dly4",0.0f),gv("lvl4",-48.0f),gv("fdb4",0.0f),false,gv("ddly",0.0f)};
        float pL=0.0f,pR=0.0f; auto* c0=buffer.getWritePointer(0); auto* c1=totalOutputChannels>1?buffer.getWritePointer(1):c0; const float* r1=totalInputChannels>1?buffer.getReadPointer(1):c0;
        if(aIdx==1)randomHallEngine.process(c0,c1,r1,numSamples,totalOutputChannels,rp,pL,pR);else ambienceEngine.process(c0,c1,r1,numSamples,totalOutputChannels,rp,pL,pR);
        outLevelL.store(pL); outLevelR.store(pR); return;
    }
    }

    smoothSize.setTargetValue (apvts.getRawParameterValue ("size")->load());
    smoothRtim.setTargetValue (apvts.getRawParameterValue ("rtim")->load());
    smoothBass.setTargetValue (apvts.getRawParameterValue ("bass")->load());
    smoothTdcy.setTargetValue (apvts.getRawParameterValue ("tdcy")->load());
    smoothShpe.setTargetValue (apvts.getRawParameterValue ("shpe")->load());
    smoothSprd.setTargetValue (apvts.getRawParameterValue ("sprd")->load());
    smoothDiff.setTargetValue (apvts.getRawParameterValue ("diff")->load());
    smoothRand.setTargetValue (apvts.getRawParameterValue ("rand")->load());
    smoothRlvl.setTargetValue (apvts.getRawParameterValue ("rlvl")->load());
    smoothMix.setTargetValue  (apvts.getRawParameterValue ("mix")->load());

    const float rollHz = apvts.getRawParameterValue ("roll")->load();
    const float pdlyMs = apvts.getRawParameterValue ("pdly")->load();
    const float xovrHz = apvts.getRawParameterValue ("xovr")->load();
    const bool link    = apvts.getRawParameterValue ("link")->load() > 0.5f;
    const bool killDry = apvts.getRawParameterValue ("killdry")->load() > 0.5f;

    const float dly1Ms = apvts.getRawParameterValue ("dly1")->load();
    const float fdb1   = juce::jlimit (-0.60f, 0.60f, apvts.getRawParameterValue ("fdb1")->load() * 0.01f);
    const float dly2Ms = apvts.getRawParameterValue ("dly2")->load();
    const float fdb2   = juce::jlimit (-0.60f, 0.60f, apvts.getRawParameterValue ("fdb2")->load() * 0.01f);
    const float dly3Ms = apvts.getRawParameterValue ("dly3")->load();
    const float lvl3   = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("lvl3")->load());
    const float dly4Ms = apvts.getRawParameterValue ("dly4")->load();
    const float lvl4   = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("lvl4")->load());
    const float dly5Ms = apvts.getRawParameterValue ("dly5")->load();
    const float lvl5   = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("lvl5")->load());
    const float fdb5   = juce::jlimit (-0.93f, 0.93f, apvts.getRawParameterValue ("fdb5")->load() * 0.01f);
    const float dly6Ms = apvts.getRawParameterValue ("dly6")->load();
    const float lvl6   = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("lvl6")->load());
    const float fdb6   = juce::jlimit (-0.93f, 0.93f, apvts.getRawParameterValue ("fdb6")->load() * 0.01f);

    const float sr = static_cast<float> (fs);
    const float msToSamples = sr * 0.001f;
    const float lexScale = sr / 29761.0f;
    const float twoPi = juce::MathConstants<float>::twoPi;
    const float invSr = 1.0f / sr;

    const float rollCoeff = 1.0f - std::exp (-twoPi * juce::jlimit (100.0f, sr * 0.48f, rollHz) * invSr);
    const float xovrCoeff = 1.0f - std::exp (-twoPi * juce::jlimit (80.0f, sr * 0.40f, xovrHz) * invSr);
    const float airShelfCoeff = 1.0f - std::exp (-twoPi * 6800.0f * invSr);
    const float randFilterCoeff = 1.0f - std::exp (-twoPi * 2.8f * invSr);
    const float pdlySamp  = juce::jlimit (1.0f, sr * 1.00f, pdlyMs * msToSamples);

    const float d1Samp = juce::jlimit (1.0f, sr * 2.00f, dly1Ms * msToSamples);
    const float d2Samp = juce::jlimit (1.0f, sr * 2.00f, dly2Ms * msToSamples);
    const float d3Samp = juce::jlimit (1.0f, sr * 2.80f, dly3Ms * msToSamples);
    const float d4Samp = juce::jlimit (1.0f, sr * 2.80f, dly4Ms * msToSamples);
    const float d5Samp = juce::jlimit (1.0f, sr * 2.80f, dly5Ms * msToSamples);
    const float d6Samp = juce::jlimit (1.0f, sr * 2.80f, dly6Ms * msToSamples);

    auto* ch0 = buffer.getWritePointer (0);
    auto* ch1 = totalOutputChannels > 1 ? buffer.getWritePointer (1) : ch0;
    const float* read1 = totalInputChannels > 1 ? buffer.getReadPointer (1) : ch0;

    float peakL = 0.0f, peakR = 0.0f;
    for (int n = 0; n < numSamples; ++n) {
        const float sizeM    = smoothSize.getNextValue();
        const float rtimS    = smoothRtim.getNextValue();
        const float bassMult = smoothBass.getNextValue();
        const float tdcyHz   = smoothTdcy.getNextValue();
        const float shpeV    = smoothShpe.getNextValue();
        const float sprdV    = smoothSprd.getNextValue();
        const float diffP    = smoothDiff.getNextValue();
        const float randP    = smoothRand.getNextValue();
        const float rlvlDb   = smoothRlvl.getNextValue();
        const float mixV     = smoothMix.getNextValue();

        const float dryL = ch0[n];
        const float dryR = read1[n];
        const float inGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("inlvl") ? apvts.getRawParameterValue ("inlvl")->load() : 0.0f);
        const float inSigL = dryL * inGain, inSigR = dryR * inGain;

        const int algoIdx = juce::jlimit (0, 2, activeAlgo.load()); static constexpr float kTS[6]={1.0f,1.48f,1.36f,0.72f,0.44f,0.76f},kMM[6]={1.0f,2.35f,1.15f,0.85f,0.65f,0.90f},kID[6]={1.0f,0.92f,0.88f,1.08f,0.78f,1.05f},kEM[6]={0.42f,0.48f,0.56f,0.50f,0.74f,0.52f};
        const float sizeNorm  = juce::jlimit (0.0f, 1.0f, (sizeM - 4.0f) / 35.4f);
        const float sizeScale = (0.36f + 0.92f * std::pow (sizeNorm, 0.82f)) * kTS[algoIdx];
        const float effRtimS  = algoIdx == 1 ? rtimS : (link ? juce::jlimit (0.02f, 60.49f, rtimS * (sizeM / 28.0f)) : rtimS);
        const float shpeNorm  = juce::jlimit (0.0f, 1.0f, shpeV / 255.0f);
        const float rawSprd   = juce::jlimit (0.0f, 1.0f, sprdV / 250.0f);
        const float sprdNorm  = link ? juce::jlimit (0.0f, 1.0f, rawSprd * (0.55f + 0.45f * (sizeM / 28.0f))) : rawSprd;
        const float diffScale = juce::jlimit (0.0f, 1.0f, (diffP / 99.0f) * kID[algoIdx]);
        static constexpr std::array<float, numInputDiff> kInApGains {{ 0.72f, 0.72f, 0.62f, 0.62f }};
        float airInL = inSigL, airInR = inSigR, dL = inSigL, dR = inSigR;
        if (algoIdx != 1) {
            inRollStateL += rollCoeff * (inSigL - inRollStateL); inRollStateR += rollCoeff * (inSigR - inRollStateR);
            preEmphStateL += airShelfCoeff * (inRollStateL - preEmphStateL); preEmphStateR += airShelfCoeff * (inRollStateR - preEmphStateR);
            airInL = inRollStateL + 0.62f * (inRollStateL - preEmphStateL); airInR = inRollStateR + 0.62f * (inRollStateR - preEmphStateR);
            preDelayL.push (airInL); preDelayR.push (airInR);
            dL = preDelayL.readLinear (pdlySamp); dR = preDelayR.readLinear (pdlySamp);
        }
        for (int i = 0; i < numInputDiff; ++i) {
            const size_t idx = static_cast<size_t> (i);
            const float g = kInApGains[idx] * diffScale;
            const float rL = inDiffL[idx].readLinear (inDiffBaseL[idx] * (0.65f + 0.35f * sizeScale));
            const float rR = inDiffR[idx].readLinear (inDiffBaseR[idx] * (0.65f + 0.35f * sizeScale));
            const float vL = dL + g * rL, vR = dR + g * rR;
            inDiffL[idx].push (vL); inDiffR[idx].push (vR);
            dL = rL - g * vL; dR = rR - g * vR;
        }
        float injL = dL, injR = dR;
        if (algoIdx == 1) {
            preDelayL.push (dL); preDelayR.push (dR);
            injL = preDelayL.readLinear (pdlySamp); injR = preDelayR.readLinear (pdlySamp);
        } else {
            const float attackMs = 1.5f + (15.0f + 165.0f * sprdNorm) * std::pow (shpeNorm, 1.35f);
            const float envCoeff = 1.0f - std::exp (-1000.0f / (attackMs * sr));
            shapeEnvL += envCoeff * (dL - shapeEnvL); shapeEnvR += envCoeff * (dR - shapeEnvR);
            const float envBlend = shpeNorm * (0.35f + 0.55f * sprdNorm);
            injL = dL * (1.0f - envBlend) + shapeEnvL * envBlend; injR = dR * (1.0f - envBlend) + shapeEnvR * envBlend;
        }
        const float avgLoopSamples = ((baseDel1[0] + baseDel2[0]) + (baseDel1[1] + baseDel2[1])
                                    + (baseDel1[2] + baseDel2[2]) + (baseDel1[3] + baseDel2[3])) * 0.25f * sizeScale;
        const float loopSec = juce::jmax (0.045f, avgLoopSamples * invSr);
        const float decayGain = juce::jmin (0.9988f, std::pow (10.0f, -3.0f * loopSec / juce::jmax (0.15f, effRtimS)));
        const float bassDecayGain = juce::jmin (0.9992f, std::pow (10.0f, -3.0f * loopSec / juce::jmax (0.08f, effRtimS * bassMult)));
        const float bassRatio = (decayGain > 1e-5f) ? (bassDecayGain / decayGain) : 1.0f;

        const float tdcyNorm = juce::jlimit (0.0f, 1.0f, (tdcyHz - 500.0f) / 20700.0f);
        const float hfDamp = 0.004f + 0.56f * std::pow (1.0f - tdcyNorm, 1.85f);
        const float dampApCoeff = 0.68f * diffScale;
        const float modApCoeff  = 0.68f;
        const float randNorm    = randP * 0.01f;
        const float s0 = tankState[0], s1 = tankState[1], s2 = tankState[2], s3 = tankState[3];
        std::array<float, numTanks> fbIn {{
            0.5f * ( s0 + s1 + s2 + s3),
            0.5f * ( s0 - s1 + s2 - s3),
            0.5f * ( s0 + s1 - s2 - s3),
            0.5f * (-s0 + s1 + s2 - s3) }}; if(algoIdx==5){fbIn={0.7071f*(s0+s2),0.7071f*(s1+s3),0.7071f*(s0-s2),0.7071f*(s1-s3)};}
        const std::array<float, numTanks> extIn {{
            injL * 0.85f + injR * 0.15f,
            injR * 0.85f + injL * 0.15f,
            injL * 0.65f - injR * 0.35f,
            injR * 0.65f - injL * 0.35f
        }};

        std::array<float, numTanks> midTap {}, lateTap {};

        for (int t = 0; t < numTanks; ++t) {
            const size_t idx = static_cast<size_t> (t);

            rngState[idx] = rngState[idx] * 1664525u + 1013904223u;
            if ((rngState[idx] & 0x7FFu) == 0u)
                randTarget[idx] = (static_cast<float> (rngState[idx] >> 8) / 8388608.0f) - 1.0f;
            randSmooth[idx] += randFilterCoeff * (randTarget[idx] - randSmooth[idx]);

            lfoPhase[idx] += (0.29f + 0.11f * static_cast<float> (t) + 0.55f * randNorm) * invSr;
            if (lfoPhase[idx] >= 1.0f) lfoPhase[idx] -= 1.0f;
            const float wandN = apvts.getRawParameterValue ("wand") ? (apvts.getRawParameterValue ("wand")->load() / 37100.0f) : 0.0f;
            const float modVal = (0.55f * randSmooth[idx] + 0.45f * std::sin (twoPi * lfoPhase[idx])) * (randNorm + 0.18f * wandN) * 14.0f * kMM[algoIdx] * lexScale;

            float acc = extIn[idx] + fbIn[idx];

            const float ap1R = tankAp1[idx].readLinear (baseAp1[idx] * sizeScale + modVal);
            const float ap1V = acc + modApCoeff * ap1R;
            tankAp1[idx].push (ap1V);
            acc = ap1R - modApCoeff * ap1V;

            tankDel1[idx].push (acc);
            const float sprdDepth = 0.25f + 0.68f * sprdNorm;
            midTap[idx] = tankDel1[idx].readLinear (baseDel1[idx] * sizeScale * sprdDepth);
            acc = tankDel1[idx].readLinear (baseDel1[idx] * sizeScale);

            dampLow[idx] += xovrCoeff * (acc - dampLow[idx]);
            const float highBand = acc - dampLow[idx];
            dampHigh[idx] += (1.0f - hfDamp) * (highBand - dampHigh[idx]);
            acc = (dampLow[idx] * bassRatio + dampHigh[idx]) * decayGain;

            const float ap2R = tankAp2[idx].readLinear (baseAp2[idx] * sizeScale - modVal * 0.5f);
            const float ap2V = acc - dampApCoeff * ap2R;
            tankAp2[idx].push (ap2V);
            acc = ap2R + dampApCoeff * ap2V;

            tankDel2[idx].push (acc);
            lateTap[idx] = tankDel2[idx].readLinear (baseDel2[idx] * sizeScale * (0.45f + 0.50f * sprdNorm));
            const float endDel2 = tankDel2[idx].readLinear (baseDel2[idx] * sizeScale);
            const float dcOut = endDel2 - dcX[idx] + 0.9988f * dcY[idx];
            dcX[idx] = endDel2; dcY[idx] = dcOut;

            tankState[idx] = std::tanh (dcOut * 0.85f) / 0.85f;
        }
        const float rawL = (midTap[0] - midTap[1] + midTap[2] * 0.85f - midTap[3] * 0.65f) * kEM[algoIdx]
                         + (lateTap[0] + lateTap[2] - lateTap[1] * 0.75f + lateTap[3] * 0.85f) * (1.0f - kEM[algoIdx]);
        const float rawR = (midTap[1] - midTap[0] + midTap[3] * 0.85f - midTap[2] * 0.65f) * kEM[algoIdx]
                         + (lateTap[1] + lateTap[3] - lateTap[0] * 0.75f + lateTap[2] * 0.85f) * (1.0f - kEM[algoIdx]);

        const float revMid  = 0.5f * (rawL + rawR);
        const float revSide = 0.5f * (rawL - rawR) * (0.25f + 1.50f * sprdNorm);
        const float tankOutL = (revMid + revSide) * (algoIdx == 1 ? 1.65f : 0.48f);
        const float tankOutR = (revMid - revSide) * (algoIdx == 1 ? 1.65f : 0.48f);

        const float e1Tap = echoLine1.readLinear (d1Samp);
        const float e2Tap = echoLine2.readLinear (d2Samp);
        echoLine1.push (airInL + e1Tap * fdb1);
        echoLine2.push (airInR + e2Tap * fdb2);

        const float e3Tap = echoLine3.readLinear (d3Samp);
        const float e4Tap = echoLine4.readLinear (d4Samp);
        echoLine3.push (dL + (algoIdx == 1 ? e3Tap * fdb5 : 0.0f));
        echoLine4.push (dR + (algoIdx == 1 ? e4Tap * fdb6 : 0.0f));

        const float e5Tap = echoLine5.readLinear (d5Samp);
        const float e6Tap = echoLine6.readLinear (d6Samp);
        echoLine5.push (tankOutL + e5Tap * fdb5);
        echoLine6.push (tankOutR + e6Tap * fdb6);

        auto lvG = [](float db){ return db <= -47.5f ? 0.0f : juce::Decibels::decibelsToGain (juce::jlimit (-24.0f, 0.0f, db)); };
        const float g1 = (dly1Ms <= 0.5f) ? 0.0f : lvG (apvts.getRawParameterValue ("lvl1") ? apvts.getRawParameterValue ("lvl1")->load() : -48.0f);
        const float g2 = (dly2Ms <= 0.5f) ? 0.0f : lvG (apvts.getRawParameterValue ("lvl2") ? apvts.getRawParameterValue ("lvl2")->load() : -48.0f);
        const float g3 = (dly3Ms <= 0.5f) ? 0.0f : lvG (apvts.getRawParameterValue ("lvl3") ? apvts.getRawParameterValue ("lvl3")->load() : -48.0f);
        const float g4 = (dly4Ms <= 0.5f) ? 0.0f : lvG (apvts.getRawParameterValue ("lvl4") ? apvts.getRawParameterValue ("lvl4")->load() : -48.0f);
        const float g5 = (dly5Ms <= 0.5f) ? 0.0f : lvG (apvts.getRawParameterValue ("lvl5") ? apvts.getRawParameterValue ("lvl5")->load() : -48.0f);
        const float g6 = (dly6Ms <= 0.5f) ? 0.0f : lvG (apvts.getRawParameterValue ("lvl6") ? apvts.getRawParameterValue ("lvl6")->load() : -48.0f);
        const float pTapS = (algoIdx == 0) ? 0.25f : 1.0f;
        const float echoL = (e3Tap * g3 * pTapS + e5Tap * g5 + e1Tap * g1) * 0.2512f;
        const float echoR = (e4Tap * g4 * pTapS + e6Tap * g6 + e2Tap * g2) * 0.2512f;

        const float rawWetL = tankOutL + echoL;
        const float rawWetR = tankOutR + echoR;
        deEmphStateL += airShelfCoeff * (rawWetL - deEmphStateL);
        deEmphStateR += airShelfCoeff * (rawWetR - deEmphStateR);
        const float rlvlGain = (rlvlDb <= -47.9f) ? 0.0f : juce::Decibels::decibelsToGain (rlvlDb);
        const float mixWetL = tankOutL * rlvlGain + echoL;
        const float mixWetR = tankOutR * rlvlGain + echoR;
        const float shlfDb = (algoIdx == 0) ? 0.0f : (apvts.getRawParameterValue ("shlf") ? apvts.getRawParameterValue ("shlf")->load() : 0.0f);
        const float shlfAtt = (shlfDb <= -47.5f) ? 1.0f : (1.0f - juce::Decibels::decibelsToGain (juce::jlimit (-48.0f, 0.0f, shlfDb)));
        const float shelfDepth = juce::jlimit (0.0f, 0.92f, 0.24f + 0.68f * shlfAtt);
        float wetL, wetR;
        if (algoIdx == 1) {
            inRollStateL += rollCoeff * (mixWetL - inRollStateL);
            inRollStateR += rollCoeff * (mixWetR - inRollStateR);
            wetL = inRollStateL; wetR = inRollStateR;
        } else {
            wetL = (mixWetL - shelfDepth * (mixWetL - deEmphStateL)) * 1.55f;
            wetR = (mixWetR - shelfDepth * (mixWetR - deEmphStateR)) * 1.55f;
        }

        const float dryGain = killDry ? 0.0f : (1.0f - mixV);
        const float wetGain = mixV;

        ch0[n] = dryL * dryGain + wetL * wetGain;
        if (totalOutputChannels > 1) ch1[n] = dryR * dryGain + wetR * wetGain;

        peakL = juce::jmax (peakL, std::abs (wetL));
        peakR = juce::jmax (peakR, std::abs (wetR));
    }

    outLevelL.store (peakL);
    outLevelR.store (peakR);
}

juce::AudioProcessorEditor* ContemPlate300AudioProcessor::createEditor() {
    return new ContemPlate300AudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new ContemPlate300AudioProcessor();
}
