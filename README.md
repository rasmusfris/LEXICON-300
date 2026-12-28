# ContemPlate300 (`v9.9.0`) — Lexicon 300 v3.5 DSP & ROM Emulering

Komplet C++/JUCE-rekonstruktion af **Lexicon 300 v3.5**, bygget direkte på disassemblering af `U23` (68000 firmware) og `U22` (data, opslagstabeller og Lexichip ASIC mikrocode) samt A/B-verificering mod fysisk Lexicon 300 v3.5 hardware.

## Dokumentation & Oversigt
* **[Komplet Teknisk Arkitektur & ROM-Sammenhæng (`ROM_ANALYSIS/TECHNICAL_ARCHITECTURE_AND_ROM_MAP.md`)](ROM_ANALYSIS/TECHNICAL_ARCHITECTURE_AND_ROM_MAP.md)** — Samlet gennemgang af memory-map, 68000 timer/I/O, `U22` modulations- og mikrocode-tabeller samt alle 6 DSP-motorer.
* **[Handoff & Aktuel Build-status (`HANDOFF.md`)](HANDOFF.md)** — Aktuel status for `v9.9.0`, Shuttle DS77U (`192.168.1.190`) og iPad LARC Web GUI.
* **`ROM_ANALYSIS/`** — Rå ROM-udtræk, 68000 disassemblering (`U23`) og Lexichip mikrocode/koefficient-analyser (`U22`).
* **`engines/`** — De 6 DSP-motorer (`RichPlateEngine.h`, `RandomHallEngine.h`, `AmbienceEngine.h`, `ConcertHallEngine.h`, `RichChamberEngine.h`, `SplitChamberEngine.h`) og den fælles ROM-modulatorkerne (`Lexicon300Modulator.h`).
