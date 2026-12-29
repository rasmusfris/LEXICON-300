#include "PluginEditor.h"

namespace {
struct VfdSlot { const char* id; const char* code; };
struct AlgoPageDef { const char* title; bool isSplit; std::array<VfdSlot, 8> slots; };

static int getActiveAlgoIndex (juce::AudioProcessorValueTreeState& apvts) {
    if (auto* p = apvts.getRawParameterValue ("algo"))
        return juce::jlimit (0, 5, static_cast<int> (std::lround (p->load())));
    return 0;
}

static const std::vector<AlgoPageDef>& getPagesForAlgo (int algoIdx) {
    static const std::vector<std::vector<AlgoPageDef>> kTables = {
        { // 0: Rich Plate
            { "PG 1: BASIC SOUNDS", false, {{ {"rtim","RTIM"},{"size","SIZE"},{"roll","ROLL"},{"pdly","PDLY"},{"rlvl","RLVL"},{"tdcy","TDCY"},{"bass","BASS"},{"xovr","XOVR"} }} },
            { "PG 2: TWEAKS",       false, {{ {"rand","RAND"},{"","----"},{"shpe","SHAP"},{"sprd","SPRD"},{"diff","DIFF"},{"link","LINK"},{"","----"},{"size","SIZE"} }} },
            { "PG 3: DELAY & FBK 1",false, {{ {"dly1","DLY1"},{"dly2","DLY2"},{"dly3","DLY3"},{"dly4","DLY4"},{"fdb1","FBK1"},{"fdb2","FBK2"},{"lvl3","LVL3"},{"lvl4","LVL4"} }} },
            { "PG 4: DELAY & FBK 2",false, {{ {"dly5","DLY5"},{"fdb5","FBK5"},{"dly6","DLY6"},{"fdb6","FBK6"},{"lvl5","LVL5"},{"","----"},{"lvl6","LVL6"},{"","----"} }} },
            { "PG 5: EFFECT NAMING",false, {{ {"","INS "},{"","DEL "},{""," <- "},{""," -> "},{"","NAME"},{"","----"},{"","----"},{"","----"} }} }
        },
        { // 1: Random Hall
            { "PG 1: BASIC SOUNDS",   false, {{ {"rtim","RTIM"},{"size","SIZE"},{"roll","ROLL"},{"pdly","PDLY"},{"rlvl","RLVL"},{"tdcy","TDCY"},{"bass","BASS"},{"xovr","XOVR"} }} },
            { "PG 2: TWEAKS",         false, {{ {"rand","SPIN"},{"wand","WAND"},{"shpe","SHAP"},{"sprd","SPRD"},{"diff","DIFF"},{"link","LINK"},{"shlf","SHLF"},{"size","SIZE"} }} },
            { "PG 3: PRE-ECHOES",     false, {{ {"dly1","DLY1"},{"dly2","DLY2"},{"rtim","RTIM"},{"","----"},{"lvl1","LVL1"},{"lvl2","LVL2"},{"rlvl","RLVL"},{"","----"} }} },
            { "PG 4: FBK PRE-ECHOES", false, {{ {"dly3","DLY3"},{"fdb3","FBK3"},{"dly4","DLY4"},{"fdb4","FBK4"},{"lvl3","LVL3"},{"","----"},{"lvl4","LVL4"},{"","----"} }} },
            { "PG 5: EFFECT NAMING",  false, {{ {"","INS "},{"","DEL "},{""," <- "},{""," -> "},{"","NAME"},{"","----"},{"","----"},{"","----"} }} }
        },
        { // 2: Concert Hall
            { "PG 1: BASIC SOUNDS",   false, {{ {"rtim","RTIM"},{"size","SIZE"},{"roll","ROLL"},{"pdly","PDLY"},{"rlvl","RLVL"},{"tdcy","TDCY"},{"bass","BASS"},{"xovr","XOVR"} }} },
            { "PG 2: TWEAKS",         false, {{ {"rand","SPIN"},{"algo","ALGO"},{"shpe","SHAP"},{"sprd","SPRD"},{"diff","DIFF"},{"link","LINK"},{"mix","MIX "},{"size","SIZE"} }} },
            { "PG 3: EFFECT NAMING",  false, {{ {"","INS "},{"","DEL "},{""," <- "},{""," -> "},{"","NAME"},{"","----"},{"","----"},{"","----"} }} }
        },
        { // 3: Rich Chamber
            { "PG 1: BASIC SOUNDS",   false, {{ {"rtim","RTIM"},{"size","SIZE"},{"roll","ROLL"},{"pdly","PDLY"},{"rlvl","RLVL"},{"tdcy","TDCY"},{"bass","BASS"},{"xovr","XOVR"} }} },
            { "PG 2: TWEAKS",         false, {{ {"rand","RAND"},{"algo","ALGO"},{"shpe","SHAP"},{"sprd","SPRD"},{"diff","DIFF"},{"link","LINK"},{"mix","MIX "},{"size","SIZE"} }} },
            { "PG 3: EFFECT NAMING",  false, {{ {"","INS "},{"","DEL "},{""," <- "},{""," -> "},{"","NAME"},{"","----"},{"","----"},{"","----"} }} }
        },
        { // 4: Random Ambience
            { "PG 1: BASIC SOUNDS",   false, {{ {"rtim","RTIM"},{"size","SIZE"},{"diff","DIFF"},{"roll","ROLL"},{"rlvl","RLVL"},{"ddly","DDLY"},{"pdly","PDLY"},{"","----"} }} },
            { "PG 2: TWEAKS",         false, {{ {"rand","SPIN"},{"wand","WAND"},{"","----"},{"","----"},{"","----"},{"","----"},{"","----"},{"","----"} }} },
            { "PG 3: EFFECT NAMING",  false, {{ {"","INS "},{"","DEL "},{""," <- "},{""," -> "},{"","NAME"},{"","----"},{"","----"},{"","----"} }} }
        },
        { // 5: Split Chamber
            { "PG 1: ADJUSTMENTS 1",  true,  {{ {"rtim","RTIM"},{"size","SIZE"},{"pdly","PDLY"},{"","----"},{"tdcy","TDCY"},{"shpe","SHAP"},{"sprd","SPRD"},{"","----"} }} },
            { "PG 2: ADJUSTMENTS 2",  true,  {{ {"bass","BASS"},{"diff","DIFF"},{"rand","RAND"},{"","----"},{"xovr","XOVR"},{"link","LINK"},{"algo","ALGO"},{"","----"} }} },
            { "PG 3: EFFECT NAMING",  true,  {{ {"","INS "},{"","DEL "},{""," <- "},{"","----"},{"","NAME"},{"","----"},{"","----"},{"","----"} }} }
        }
    };
    return kTables[static_cast<size_t> (juce::jlimit (0, 5, algoIdx))];
}
}

void LexiconWheelLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                                float sliderPos, const float rotaryStartAngle,
                                                const float rotaryEndAngle, juce::Slider&) {
    const float radius = static_cast<float> (juce::jmin (width, height)) * 0.5f - 6.0f;
    const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    g.setColour (juce::Colour (0xff0b0d10));
    g.fillEllipse (cx - radius - 3.0f, cy - radius - 3.0f, (radius + 3.0f) * 2.0f, (radius + 3.0f) * 2.0f);
    juce::ColourGradient grad (juce::Colour (0xff3a404a), cx - radius * 0.6f, cy - radius * 0.6f,
                               juce::Colour (0xff191c22), cx + radius * 0.8f, cy + radius * 0.8f, false);
    g.setGradientFill (grad);
    g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colour (0xff525b68));
    g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.5f);
    const float dimpleR = radius * 0.50f;
    const float dx = cx + std::sin (angle) * dimpleR, dy = cy - std::cos (angle) * dimpleR;
    g.setColour (juce::Colour (0xff0e1116)); g.fillEllipse (dx - 7.5f, dy - 7.5f, 15.0f, 15.0f);
    g.setColour (juce::Colour (0xff1ad8dc)); g.drawEllipse (dx - 7.5f, dy - 7.5f, 15.0f, 15.0f, 1.2f);
}

void LexiconWheelLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bg, bool hi, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    if (down) r.translate (0.0f, 1.5f);
    g.setColour (down ? bg.brighter (0.35f) : (hi ? bg.brighter (0.12f) : bg));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (down ? juce::Colour (0xff1ad8dc) : juce::Colour (0xff475569));
    g.drawRoundedRectangle (r, 5.0f, 1.2f);
}

ContemPlate300AudioProcessorEditor::ContemPlate300AudioProcessorEditor (ContemPlate300AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p) {
    setLookAndFeel (&wheelLnf);
    softKnob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    softKnob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    softKnob.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    softKnob.onValueChange = [this] () {
        const auto& pages = getPagesForAlgo (audioProcessor.activeAlgo.load());
        const auto& pg = pages[static_cast<size_t> (currentPage % static_cast<int> (pages.size()))];
        if (juce::String (pg.title).contains ("NAMING")) {
            double v = softKnob.getValue(), d = v - lastWheelCharVal;
            if (std::abs (d) >= 0.025) { stepNameChar (d > 0.0 ? 1 : -1); lastWheelCharVal = v; }
        }
        repaint (110, 8, 430, 210);
    };
    addAndMakeVisible (softKnob);
    inLvlKnob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    inLvlKnob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    inLvlKnob.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    inLvlKnob.onValueChange = [this] () { repaint (736, 170, 154, 56); };
    addAndMakeVisible (inLvlKnob);
    inLvlAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "inlvl", inLvlKnob);

    for (int i = 0; i < 8; ++i) {
        softKeys[static_cast<size_t> (i)].setButtonText ("F" + juce::String (i + 1));
        softKeys[static_cast<size_t> (i)].onClick = [this, i] () {
            const auto& pages = getPagesForAlgo (audioProcessor.activeAlgo.load());
            const auto& pg = pages[static_cast<size_t> (currentPage % static_cast<int> (pages.size()))];
            if (juce::String (pg.title).contains ("NAMING")) {
                if (i == 0) { editNameBuf = (editNameBuf.substring (0, nameCursor) + " " + editNameBuf.substring (nameCursor)).substring (0, 12); repaint(); }
                else if (i == 1) { editNameBuf = (editNameBuf.substring (0, nameCursor) + editNameBuf.substring (nameCursor + 1)).paddedRight (' ', 12); repaint(); }
                else if (i == 2) { nameCursor = juce::jlimit (0, 11, nameCursor - 1); repaint(); }
                else if (i == 3) { nameCursor = juce::jlimit (0, 11, nameCursor + 1); repaint(); }
                else if (i == 4) { stepNameChar (1); }
                return;
            }
            if (juce::String (pg.slots[static_cast<size_t> (i)].id).isNotEmpty())
                selectPageAndSlot (currentPage, i);
        };
        addAndMakeVisible (softKeys[static_cast<size_t> (i)]);
    }

    pageUpBtn.onClick = [this] () {
        const int n = static_cast<int> (getPagesForAlgo (audioProcessor.activeAlgo.load()).size());
        selectPageAndSlot ((currentPage + n - 1) % n, selectedSlot);
    };
    pageDownBtn.onClick = [this] () {
        const int n = static_cast<int> (getPagesForAlgo (audioProcessor.activeAlgo.load()).size());
        selectPageAndSlot ((currentPage + 1) % n, selectedSlot);
    };
    addAndMakeVisible (pageUpBtn); addAndMakeVisible (pageDownBtn);
    linkBtn.onClick = [this] () { if (auto* param = audioProcessor.apvts.getParameter ("link")) param->setValueNotifyingHost (param->getValue() > 0.5f ? 0.0f : 1.0f); repaint(); };
    addAndMakeVisible (linkBtn);
    killDryBtn.onClick = [this] () { if (auto* param = audioProcessor.apvts.getParameter ("killdry")) param->setValueNotifyingHost (param->getValue() > 0.5f ? 0.0f : 1.0f); repaint(); };
    addAndMakeVisible (killDryBtn);
    mixLockBtn.onClick = [this] () { audioProcessor.mixLocked.store (! audioProcessor.mixLocked.load()); repaint(); };
    addAndMakeVisible (mixLockBtn);
    storeBtn.onClick = [this] () { promptSavePreset(); };
    addAndMakeVisible (storeBtn);
    presetBox.setJustificationType (juce::Justification::centredLeft);
    presetBox.onChange = [this] () { const int idx = presetBox.getSelectedId() - 1; if (idx >= 0) { softKnobAttachment.reset(); audioProcessor.setCurrentProgram (idx); presetBox.setSelectedId (idx + 1, juce::dontSendNotification); selectPageAndSlot (0, 0); repaint(); } };
    addAndMakeVisible (presetBox);
    rebuildPresetMenu();
    syncNameBufferFromProgram();
    selectPageAndSlot (0, 0);
    setSize (900, 232);
    startTimerHz (30);
}

ContemPlate300AudioProcessorEditor::~ContemPlate300AudioProcessorEditor() {
    stopTimer(); softKnobAttachment.reset(); setLookAndFeel (nullptr);
}

void ContemPlate300AudioProcessorEditor::rebuildPresetMenu() {
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
        presetBox.addItem (audioProcessor.getProgramName (i), i + 1);
    presetBox.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    if (lastSyncedProg != audioProcessor.getCurrentProgram()) syncNameBufferFromProgram();
}

void ContemPlate300AudioProcessorEditor::syncNameBufferFromProgram() {
    lastSyncedProg = audioProcessor.getCurrentProgram();
    juce::String full = audioProcessor.getProgramName (lastSyncedProg).toUpperCase();
    if (full.length() > 5 && full[0] == 'P' && juce::CharacterFunctions::isDigit (full[1]))
        full = full.substring (5);
    editNameBuf = full.paddedRight (' ', 12).substring (0, 12);
    nameCursor = juce::jlimit (0, 11, nameCursor);
}
void ContemPlate300AudioProcessorEditor::stepNameChar (int delta) {
    static const juce::String kChars (" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_!./");
    if (editNameBuf.length() < 12) editNameBuf = editNameBuf.paddedRight (' ', 12);
    int idx = kChars.indexOfChar (editNameBuf[nameCursor]);
    if (idx < 0) idx = 0;
    idx = (idx + delta + kChars.length()) % kChars.length();
    auto pre = editNameBuf.substring (0, nameCursor);
    auto mid = juce::String::charToString (kChars[idx]);
    auto post = editNameBuf.substring (nameCursor + 1);
    editNameBuf = pre + mid + post;
    repaint();
}
void ContemPlate300AudioProcessorEditor::promptSavePreset() {
    auto* aw = new juce::AlertWindow ("STORE USER PRESET", "Enter preset name:", juce::MessageBoxIconType::NoIcon);
    aw->addTextEditor ("name", editNameBuf.trim(), "Preset Name (12 chars):");
    aw->addButton ("STORE", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, aw] (int res) {
        if (res == 1) { audioProcessor.saveUserPreset (aw->getTextEditorContents ("name")); rebuildPresetMenu(); }
        delete aw;
    }), true);
}

void ContemPlate300AudioProcessorEditor::selectPageAndSlot (int page, int slot) {
    const auto& pages = getPagesForAlgo (audioProcessor.activeAlgo.load());
    const int numPages = static_cast<int> (pages.size());
    currentPage = ((page % numPages) + numPages) % numPages;
    selectedSlot = juce::jlimit (0, 7, slot);
    const auto& pg = pages[static_cast<size_t> (currentPage)];
    if (juce::String (pg.slots[static_cast<size_t> (selectedSlot)].id).isEmpty()) {
        for (int i = 0; i < 8; ++i)
            if (juce::String (pg.slots[static_cast<size_t> (i)].id).isNotEmpty()) { selectedSlot = i; break; }
    }
    softKnobAttachment.reset();
    const juce::String pid = pg.slots[static_cast<size_t> (selectedSlot)].id;
    if (pid.isNotEmpty()) {
        softKnobAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, pid, softKnob);
        if (auto* p = audioProcessor.apvts.getParameter (pid))
            softKnob.setDoubleClickReturnValue (true, static_cast<double> (p->convertFrom0to1 (p->getDefaultValue())));
    }
    for (int i = 0; i < 8; ++i) {
        const bool isSplitHidden = pg.isSplit && (i == 3 || i == 7);
        softKeys[static_cast<size_t> (i)].setVisible (! isSplitHidden);
        const bool hasParam = juce::String (pg.slots[static_cast<size_t> (i)].id).isNotEmpty();
        const bool active = (i == selectedSlot) && hasParam;
        softKeys[static_cast<size_t> (i)].setColour (juce::TextButton::buttonColourId, juce::Colour (active ? 0xff1ad8dc : 0xff2b303a));
        softKeys[static_cast<size_t> (i)].setColour (juce::TextButton::textColourOffId, juce::Colour (active ? 0xff061316 : 0xffcbd5e1));
    }
    resized(); repaint();
}

juce::String ContemPlate300AudioProcessorEditor::formatParamValue (const juce::String& id, float v) const {
    if (id.isEmpty()) return "    ";
    if (id == "wand") return juce::String (juce::roundToInt (v)) + "u";
    if (id == "rtim") return juce::String (v, 2) + "s";
    if (id == "shpe" || id == "sprd" || id == "diff") return juce::String (v, 0);
    if (id == "size") return juce::String (v, 1) + "m";
    if (id == "roll") return v >= 26400.0f ? "FLAT" : (v >= 1000.0f ? juce::String (v / 1000.0f, 1) + "k" : juce::String (v, 0));
    if (id == "pdly" || id.startsWith ("dly")) return juce::String (v, 0) + "ms";
    if (id == "bass") return juce::String (v, 2) + "x";
    if (id == "xovr" || id == "tdcy") return v >= 1000.0f ? (juce::String (v / 1000.0f, 1) + "k") : (juce::String (v, 0) + "Hz");
    if (id == "rand") return (audioProcessor.activeAlgo.load() == 1) ? juce::String (juce::jlimit (0, 48, juce::roundToInt (v))) : (juce::String (v, 0) + "%");
    if (id == "mix")  return juce::String (v * 100.0f, 0) + "%";
    if (id == "rlvl" || id == "shlf") return v <= -47.5f ? "OFF" : (std::abs (v) < 0.05f ? "full" : juce::String (v, 0) + "dB");
    if (id == "link") return v > 0.5f ? "ON" : "OFF";
    if (id == "algo") { static const char* kAlgos[] = { "R.PLT", "RND.H", "AMBNC" }; return kAlgos[juce::jlimit (0, 2, static_cast<int> (std::lround (v)))]; }
    if (id.startsWith ("fdb")) return juce::String (v, 0) + "%";
    if (id.startsWith ("lvl")) return v <= -47.5f ? "OFF" : (std::abs (v) < 0.05f ? "full" : juce::String (v, 0) + "dB");
    return juce::String (v, 2);
}

void ContemPlate300AudioProcessorEditor::timerCallback() {
    if (presetBox.getSelectedId() != audioProcessor.getCurrentProgram() + 1)
        presetBox.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    if (lastSyncedProg != audioProcessor.getCurrentProgram()) syncNameBufferFromProgram();
    const float lvL = audioProcessor.outLevelL.exchange (0.0f), lvR = audioProcessor.outLevelR.exchange (0.0f);
    meterL = juce::jmax (lvL, meterL * 0.84f); meterR = juce::jmax (lvR, meterR * 0.84f);
    if (lvL >= peakHoldL) { peakHoldL = lvL; holdFramesL = 24; } else if (--holdFramesL <= 0) peakHoldL *= 0.90f;
    if (lvR >= peakHoldR) { peakHoldR = lvR; holdFramesR = 24; } else if (--holdFramesR <= 0) peakHoldR *= 0.90f;
    repaint (36, 16, 62, 175); repaint (112, 42, 428, 136);
}

void ContemPlate300AudioProcessorEditor::mouseDown (const juce::MouseEvent& e) {
    if (e.x >= 116 && e.x <= 536 && e.y >= 66 && e.y <= 170) {
        const auto& pages = getPagesForAlgo (audioProcessor.activeAlgo.load());
        const auto& pg = pages[static_cast<size_t> (currentPage % static_cast<int> (pages.size()))];
        const int row = (e.y >= 118) ? 1 : 0;
        int col = pg.isSplit ? ((e.x < 194) ? -1 : juce::jlimit (0, 2, (e.x - 194) / 114)) : juce::jlimit (0, 3, (e.x - 118) / 104);
        if (col < 0) return;
        const int slot = row * 4 + col;
        const juce::String pid = pg.slots[static_cast<size_t> (slot)].id;
        if (pid.isNotEmpty()) { selectPageAndSlot (currentPage, slot); if (auto* p = audioProcessor.apvts.getParameter (pid)) dragStartVal = p->getValue(); }
    }
}

void ContemPlate300AudioProcessorEditor::mouseDrag (const juce::MouseEvent& e) {
    if (e.mouseWasDraggedSinceMouseDown() && e.getMouseDownX() >= 116 && e.getMouseDownX() <= 536 && e.getMouseDownY() >= 66 && e.getMouseDownY() <= 170) {
        const auto& pages = getPagesForAlgo (audioProcessor.activeAlgo.load());
        const auto& pg = pages[static_cast<size_t> (currentPage % static_cast<int> (pages.size()))];
        const juce::String pid = pg.slots[static_cast<size_t> (selectedSlot)].id;
        if (auto* p = audioProcessor.apvts.getParameter (pid))
            p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, dragStartVal + static_cast<float> (-e.getDistanceFromDragStartY()) / 140.0f));
    }
}

void ContemPlate300AudioProcessorEditor::paint (juce::Graphics& g) {
    g.fillAll (juce::Colour (0xff1c1f26));
    g.setColour (juce::Colour (0xff2c313c)); g.drawRect (getLocalBounds(), 2);
    g.setColour (juce::Colour (0xff14171d)); g.fillRect (0, 0, 26, getHeight()); g.fillRect (getWidth() - 26, 0, 26, getHeight());
    for (int y : { 32, 188 }) for (int x : { 7, getWidth() - 19 }) { g.setColour (juce::Colour (0xff090b0e)); g.fillRoundedRectangle (static_cast<float> (x), static_cast<float> (y), 12.0f, 12.0f, 4.0f); }

    g.setColour (juce::Colour (0xff0c0e12)); g.fillRoundedRectangle (40.0f, 18.0f, 54.0f, 170.0f, 4.0f);
    auto dbToNorm = [] (float lin) { return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (lin, -48.0f) + 48.0f) / 48.0f); };
    const float nL = dbToNorm (meterL), nR = dbToNorm (meterR), pL = dbToNorm (peakHoldL), pR = dbToNorm (peakHoldR);
    for (int seg = 0; seg < 16; ++seg) {
        const float thresh = static_cast<float> (seg + 1) / 16.0f, sy = 178.0f - static_cast<float> (seg) * 9.5f;
        juce::Colour ledCol = (seg >= 14) ? juce::Colour (0xffef4444) : (seg >= 11 ? juce::Colour (0xfff59e0b) : juce::Colour (0xff10b981));
        g.setColour (((nL >= thresh - 0.03f) || (std::abs (pL - thresh) < 0.04f && peakHoldL > 0.003f)) ? ledCol : ledCol.withAlpha (0.14f)); g.fillRect (53.0f, sy, 11.0f, 6.5f);
        g.setColour (((nR >= thresh - 0.03f) || (std::abs (pR - thresh) < 0.04f && peakHoldR > 0.003f)) ? ledCol : ledCol.withAlpha (0.14f)); g.fillRect (71.0f, sy, 11.0f, 6.5f);
    }
    g.setColour (juce::Colour (0xffe2e8f0)); g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold))); g.drawText ("lexicon", 40, 195, 58, 16, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff1ad8dc)); g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold))); g.drawText ("300  12.5.12 [PLATE]", 40, 210, 68, 14, juce::Justification::centredLeft);

    const juce::Rectangle<float> vfdRect (112.0f, 44.0f, 428.0f, 130.0f);
    g.setColour (juce::Colour (0xff041316)); g.fillRoundedRectangle (vfdRect, 5.0f);
    g.setColour (juce::Colour (0xff136e78)); g.drawRoundedRectangle (vfdRect, 5.0f, 2.0f);
    const juce::Colour vfdBright (0xff1ad8dc), vfdDim (juce::Colour (0xff1ad8dc).withAlpha (0.68f));
    const auto& pages = getPagesForAlgo (audioProcessor.activeAlgo.load());
    const auto& pg = pages[static_cast<size_t> (currentPage % static_cast<int> (pages.size()))];

    g.setColour (vfdBright); g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 13.5f, juce::Font::bold)));
    g.drawText (audioProcessor.getProgramName (audioProcessor.getCurrentProgram()).toUpperCase(), 122, 48, 215, 18, juce::Justification::centredLeft);
    g.setColour (vfdDim); g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::bold)));
    g.drawText (pg.title, 332, 49, 200, 17, juce::Justification::centredRight);
    g.setColour (juce::Colour (0xff0e4d54)); g.drawHorizontalLine (67, 120.0f, 532.0f);

    if (pg.isSplit) {
        g.setColour (vfdBright); g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold)));
        g.drawText ("DM:", 122, 82, 66, 18, juce::Justification::centredLeft); g.drawText ("MchA", 122, 130, 66, 18, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff0e4d54)); g.drawVerticalLine (190, 72.0f, 168.0f);
    }

    const int numCols = pg.isSplit ? 3 : 4, startX = pg.isSplit ? 196 : 120, colW = pg.isSplit ? 112 : 104;
    for (int row = 0; row < 2; ++row) {
        const int ry = (row == 0) ? 72 : 122;
        for (int col = 0; col < numCols; ++col) {
            const int slot = row * 4 + col, sx = startX + col * colW;
            const auto& s = pg.slots[static_cast<size_t> (slot)];
            const juce::String pid = s.id;
            const bool active = (slot == selectedSlot) && pid.isNotEmpty();
            if (active) { g.setColour (juce::Colour (0xff1ad8dc).withAlpha (0.18f)); g.fillRoundedRectangle (static_cast<float> (sx + 2), static_cast<float> (ry), static_cast<float> (colW - 6), 44.0f, 3.0f); g.setColour (vfdBright); g.drawRoundedRectangle (static_cast<float> (sx + 2), static_cast<float> (ry), static_cast<float> (colW - 6), 44.0f, 3.0f, 1.0f); }
            g.setColour (active ? juce::Colours::white : vfdDim); g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.5f, juce::Font::bold)));
            g.drawText (s.code, sx + 4, ry + 3, colW - 10, 16, juce::Justification::centred);
            juce::String valStr = "----";
            if (pid.isNotEmpty()) { if (auto* raw = audioProcessor.apvts.getRawParameterValue (pid)) valStr = formatParamValue (pid, raw->load()); }
            else if (juce::String (s.code).trim() == "NAME") { valStr = editNameBuf.substring (0, nameCursor) + "[" + editNameBuf.substring (nameCursor, nameCursor + 1) + "]" + editNameBuf.substring (nameCursor + 1); }
            g.setColour (active ? vfdBright : (pid.isNotEmpty() ? vfdBright.withAlpha (0.85f) : vfdDim.withAlpha (0.35f)));
            g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::bold)));
            g.drawText (valStr, sx + 4, ry + 21, colW - 10, 18, juce::Justification::centred);
        }
    }
    g.setColour ((audioProcessor.apvts.getRawParameterValue ("link") && audioProcessor.apvts.getRawParameterValue ("link")->load() > 0.5f) ? juce::Colour (0xff1ad8dc) : juce::Colour (0xff1e293b)); g.fillEllipse (564.0f, 108.0f, 7.0f, 7.0f);
    g.setColour ((audioProcessor.apvts.getRawParameterValue ("killdry") && audioProcessor.apvts.getRawParameterValue ("killdry")->load() > 0.5f) ? juce::Colour (0xfff43f5e) : juce::Colour (0xff1e293b)); g.fillEllipse (646.0f, 108.0f, 7.0f, 7.0f);
    g.setColour (audioProcessor.mixLocked.load() ? juce::Colour (0xfff59e0b) : juce::Colour (0xff1e293b)); g.fillEllipse (646.0f, 152.0f, 7.0f, 7.0f);
    g.setColour (juce::Colour (0xff94a3b8)); g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold))); g.drawText ("SOFT KNOB", 748, 22, 126, 16, juce::Justification::centred);
    const float inDb = audioProcessor.apvts.getRawParameterValue ("inlvl") ? audioProcessor.apvts.getRawParameterValue ("inlvl")->load() : 0.0f;
    g.drawText ("IN LVL", 798, 178, 86, 14, juce::Justification::centredLeft);
    g.setColour (vfdBright); g.drawText ((inDb >= 0.0f ? "+" : "") + juce::String (inDb, 1) + " dB", 798, 194, 86, 16, juce::Justification::centredLeft);
}

void ContemPlate300AudioProcessorEditor::resized() {
    const auto& pages = getPagesForAlgo (audioProcessor.activeAlgo.load());
    const auto& pg = pages[static_cast<size_t> (currentPage % static_cast<int> (pages.size()))];
    const int numCols = pg.isSplit ? 3 : 4, startX = pg.isSplit ? 204 : 128, colW = pg.isSplit ? 112 : 104;
    for (int col = 0; col < numCols; ++col) { softKeys[static_cast<size_t> (col)].setBounds (startX + col * colW, 14, colW - 16, 24); softKeys[static_cast<size_t> (4 + col)].setBounds (startX + col * colW, 182, colW - 16, 24); }
    presetBox.setBounds (556, 26, 174, 28); pageUpBtn.setBounds (556, 64, 84, 30); pageDownBtn.setBounds (646, 64, 84, 30);
    linkBtn.setBounds (556, 118, 84, 30); killDryBtn.setBounds (646, 118, 84, 30); storeBtn.setBounds (556, 162, 84, 28); mixLockBtn.setBounds (646, 162, 84, 28);
    softKnob.setBounds (748, 40, 126, 126);
    inLvlKnob.setBounds (748, 174, 46, 46);
}
