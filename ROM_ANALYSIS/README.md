# ContemPlate300 — ROM-dokumentation & DSP-arkitekturstatus

## Mappeindhold (`ROM_ANALYSIS/`)
1. `01_presets_U22_vs_CPP.txt` — Komplet side-om-side dump af alle 33 presets (`P101`–`P133`) fra `U22_M300_v3.00.bin` og `PluginProcessor.cpp`.
2. `02_lexichip_microcode_og_koefficienter.txt` — De rå Lexichip-instruktioner for `Random Hall`, `Ambience` (præcis 96 ord @ `U22+0x19A00`) og `Rich Plate`, samt de afkode Q1.23 fixed-point koefficienter (`U22+0x19AC0`).
3. `03_LFO_wander_ROM_scan.txt` — Dokumentation af scanningen i `U22` og `U23` for LFO/wander-opslagstabeller.

## Klar opdeling: Hvad er 100 % ROM-bevist vs. C++-rekonstruktion?

### 1. 100 % Bevist i ROM (`U22` / `U23`) & v3.5 Hardware
* Alle 33 presets (`P101`–`P133`) i `PluginProcessor.cpp` (inkl. v3.5-aflæsninger på `P118 Stairwell` og `P119 *Hangar`).
* `U22` opslagskurver for `DIFF`, `SHPE` og `SPRD` (`kRomDiff`, `kRomCurve`).
* `48 kHz` sample-konvertering (`w * 4 / 48.0 ms`).
* `Ambience`-mikrokodens 3-delte opbygning (96 ord): 2-trins input-diffusor -> refleksions-taps -> kompakt krydskoblet feedback-tank med Q1.23 koefficienter (`~0.66–0.75` allpass, aftagende tap-vægte `0.25 -> 0.13`).

### 2. C++-DSP-modelering (tilpasset mod ROM & Lexicon 300 v3.5)
* **Lexichip-silicium:** Da Lexicons ASIC-instruktionssæt ikke er offentligt, er de tre motorer (`RichPlateEngine.h`, `RandomHallEngine.h`, `AmbienceEngine.h`) C++-rekonstruktioner uden individuelle preset-hacks.
* **SPIN / WAND:** Langsom LFO + filtreret pseudo-random walk (`0.35–1.35 Hz`) inde i feedback-sløjferne, styret af presetets ROM-værdier.
