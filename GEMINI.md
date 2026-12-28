# ContemPlate300 — Faste Projekt- og Sikkerhedsregler

## Status
- **LÅST ALGORITME:** `engines/RichPlateEngine.h` (`algoIdx == 0` / P130 CONTEM-PLATE) — færdigkalibreret og låst i `v8.0.0`. Rør ALDRIG denne fil.
- **AKTIV ARBEJDSOPGAVE:** `engines/RandomHallEngine.h` (`algoIdx == 1` / P101 LARGE HALL).
- **Test-builds:** Alle nye test-builds skal navngives `v8.1.0`, `v8.1.1` osv. med tydelig markering af Random Hall-kalibrering i commit-besked og UI.

## Sikkerhed & Konsistens (KRITISK)
1. **Ingen sletning:** Kør ALDRIG `rm`, `rm -rf`, `git clean` eller `git reset --hard`.
2. **Læs før du ændrer:** Læs altid de relevante linjer i filen før du redigerer noget.
3. **Små, kontrollerede trin:** Lav én målrettet ændring ad gangen og forklar kort hvad du gør før du beder om godkendelse.
4. **Bevar godkendte algoritmer:** `engines/RichPlateEngine.h` (`algoIdx == 0` / P130 CONTEM-PLATE) er kalibreret og låst i `v8.0.0`. Rør den ikke, medmindre brugeren udtrykkeligt beder om det.

## Projektstruktur & Deploy
- **Projektmappe (Mac):** `~/Desktop/GitHub/ContemPlate300` (aktuel version: `v8.0.0`).
- **Shuttle DS77U (Headless DSP-testboks):** `rasmus@192.168.1.191`, mappe `/home/rasmus/lexicon300/`.
- **Hurtig deploy til Shuttle:** Brug `./deploy_shuttle.sh <ny_version>` (opdaterer versionsnummeret i alle 5 filer, committer i Git, bygger i `/home/rasmus/lexicon300/build_shuttle` og genstarter).
- **Mac Plugin Builds (AU, VST3, Standalone):** Bygges i `build_mac` (`cmake --build build_mac --config Release -j$(sysctl -n hw.ncpu)` — kør IKKE `cmake -B` igen, da `build_mac` har en lokal SDK-patch i `juce_Windowing_mac.mm`) og kopieres til `~/Desktop/compile_outputs/v<version>/`.
