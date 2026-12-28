# LEXICON 300 (`v12.0.66`) — Lexicon 300 v3.5 DSP & ROM Emulering

Komplet C++/JUCE-rekonstruktion af **Lexicon 300 v3.5**, bygget direkte på disassemblering af `U23` (MC68000 firmware) og `U22` (data, opslagstabeller og Lexichip ASIC mikrocode) samt A/B-verificering mod fysisk Lexicon 300 v3.5 hardware.

## Aktuel Status (`v12.0.66-hall-locked`)
* **`Random Hall` (`engines/RandomHallEngine.h`):** Låst på den verificerede 3-sektioners `U22` tank-topologi (`C -> B -> A` @ `29.761 Hz`) med Hadamard kryds-feedback, `4x` DRAM-skala (`1024..2816` samples) og ROM-opslagstabeller.
* **`Rich Plate` (`engines/RichPlateEngine.h`) & `Ambience` (`engines/AmbienceEngine.h`):** Låste og verificerede mod `U22` ROM-koefficienter og fysiske hardware-målinger.
* **Næste trin:** Finpudsning af sidste rest-jitter, `TDCY` (*Treble Decay*) og `Mod depth` (`SPIN`/`WAND` adresse-offset).

## Dokumentation & Mapper
* **[HANDOFF.md](HANDOFF.md)** — Aktuel status, låste regler og handoff-plan til næste session.
* **[ROM_ANALYSIS/TECHNICAL_ARCHITECTURE_AND_ROM_MAP.md](ROM_ANALYSIS/TECHNICAL_ARCHITECTURE_AND_ROM_MAP.md)** — Samlet gennemgang af memory-map, 68000 timer/I/O, `U22` modulations- og mikrocode-tabeller samt DSP-motorerne.
* **`ROM_ANALYSIS/` & `EPROM_bins/`** — Komplette ROM-udtræk, disassemblering (`U23`) og mikrocode/koefficient-analyser (`U22`).
* **`HW_MEASUREMENTS/` & `measurements/`** — Fysiske 48 kHz / 24-bit WAV-målinger fra Lexicon 300 v3.5 hardware.
* **`engines/` & `rpi_headless/`** — C++/JUCE DSP-motorer, Shuttle DS77U headless-host (`192.168.1.190`) og iPad LARC Web GUI.
