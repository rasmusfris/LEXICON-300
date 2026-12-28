# ContemPlate300 — Komplet Teknisk Handoff & Projektstatus
**Dato:** 21. december 2026 | **Repo:** `https://github.com` | **Deploy target:** Shuttle DS77U (`192.168.1.190`) | **Reference-HW:** Lexicon 300 v3.5

---

## 0. Start-kode til ny tråd (Indsæt i første besked sammen med denne fil)
```json
{"SYS":"STRICT_FSM","INV":["NO_GUESS","NO_PRESET_HACK","READ_ONLY_FIRST"],"FSM":["DIAG","SPEC","PATCH"],"GATE":"REQUIRE_USER_OK_BEFORE_PATCH","OUT":"SINGLE_BASH_BOTTOM","STATE":"DIAG"}
```

---

## 1. Ufravigelige Arbejdsregler
1. **Ingen individuelle preset-hacks (`if P101`, `if P119` osv.):** Alle 33 presets (`P101`–`P133`) styres udelukkende af deres egne ROM-/GUI-parametre gennem de tre generelle motorer (`RichPlateEngine.h`, `RandomHallEngine.h`, `AmbienceEngine.h`).
2. **Streng tilstandsmaskine (`DIAG` -> `SPEC` -> `PATCH`):**
   * `DIAG`: Kun 100 % read-only kode-/ROM-udlæsning. Ingen patches tilladt.
   * `SPEC`: Kun fremlæggelse af bevist årsag og eksakt formel — afvent brugerens `OK` før kodeændring.
   * `PATCH`: Kun én samlet, ren bash-blok nederst i svaret efter godkendt `SPEC`.
3. **Altid korte, rene kommandoer** (ingen lange multiline-pastes der kan knække i macOS Terminal).

---

## 2. Nuværende Kodebase- & Versionsstatus (`v9.6.4`)
* **Aktiv build på Shuttle DS77U (`192.168.1.190`) & GitHub (`commit 6e0b461`):** `v9.6.4` (`[100%] Built target lexicon300-headless`).
* **Filer i projektet:**
  * `PluginProcessor.h` / `PluginProcessor.cpp`: Indeholder alle 33 presets (`P101`–`P133`), APVTS-parametre (`"rand"` = `SPIN`, `"wand"` = `WAND`), `setCurrentProgram()` (`L193–L240`) og `processBlock()` (`L393–L425`).
  * `engines/Lexicon300Modulator.h`: Implementerer de 3 eksakte 7-bit unsigned ROM-tabeller fra `U22` (`0x05294E` 201-bytes kvartbølge -> 800-punkts symmetrisk bølge, samt `0x052A18` [31 trin] ^ `0x052A38` [32 trin] = 992-trins XOR-sekvens med `16 Hz` 68000-timer-tick og 2-polet S-kurve integrator).
  * `engines/RichPlateEngine.h` (`algo == 0`, `P126`–`P133`): 4 input-diffusorer + 2-grenet pladetank + direkte `DLY3–6` slapbacks. `L032` bruger `lexMod[t].reset(...)`; `L106` bruger `spinNorm * 8.0f * lex + (p.wandUs * 1.0e-6f * sr) * 0.125f`.
  * `engines/RandomHallEngine.h` (`algo == 1`, `P101`–`P115`): 4 input-diffusorer + figur-8 tank + `ROLL` på tankudgang (direkte `DLY1–4` ekkotaps uden om `ROLL`). `L066` har `sizeScale = (p.sizeM / 37.1f) * 0.558f`; `L108–L119` bruger `wandTap = (p.wandUs * 1.0e-6f * sr) * 0.125f` + `spinNorm * 8.0f * lex`.
  * `engines/AmbienceEngine.h` (`algo == 2`, `P116`–`P125`): Kompakt 96-ords topologi med 4 center-vægtede refleksionstaps, `DIFF + RTIM`-skaleret bloom (`v9.5.2`) og `0.36x` `TDCY` treble decay.
  * `rpi_headless/HeadlessMain.cpp`: Web-UI og headless host på Shuttle DS77U (`192.168.1.190`).

---

## 3. Komplet ROM-dokumentation i `ROM_ANALYSIS/` (100 % read-only udtræk)
Alle filer ligger i `/Users/rasmus/Desktop/GitHub/ContemPlate300/ROM_ANALYSIS/` og er pushet til GitHub:
1. `01_presets_U22_vs_CPP.txt`: Rå 16-bit ROM-ord fra `U22_M300_v3.00.bin` vs. `PluginProcessor.cpp` for alle 33 presets (`P101`–`P133`).
2. `02_lexichip_microcode_og_koefficienter.txt`: Lexichip ASIC-mikrocode i `U22`:
   * `Random Hall` @ `CPU 0x58942` (`U22+0x18942`, 333+ ord)
   * `Ambience` @ `CPU 0x59A00` (`U22+0x19A00`, nøjagtig 96 instruktionsord afsluttet med `0x7F19`) + `Q1.23` koefficientdata @ `CPU 0x59AC0` (`~0.66–0.75` allpass, aftagende tap-vægte `0.25 -> 0.13`)
   * `Rich Plate` @ `CPU 0x5A592` (`U22+0x1A592`, 333+ ord)
3. `03_LFO_wander_ROM_scan.txt`: Bekræfter at ingen signed LFO-tabel findes i `U22`/`U23`.
4. `04_Modul_A_68000_DSP_styring.md`, `05_Modul_A2_Timer_SPIN_WAND_og_Lexichip_IO.md`, `06_Modul_A3_U22_Hardware_Tabeller_og_Subrutiner.md`:
   * Memory Map: `U23` (128 KB) = `CPU 0x00020000..0x0003FFFF` (Reset PC `0x00020008`, Timer-ISR @ `0x02037C` / `0x0203B8`, tick-tæller i RAM `0x00000410`), `U22` (128 KB) = `CPU 0x00040000..0x0005FFFF`, Lexichip Hardware I/O = `0x000F2000..0x000F2050`.
5. `07_Modul_B_Lexichip_Signalvej.md`: Sammenligning af instruktionsmønstre mellem de 3 algoritmer.
6. `FULL_U23_68000_DISASSEMBLY.asm` (1.3 MB) & `08_Modul_C_ALLE_68000_Math_og_DSP_Rutiner.asm` (1.0 MB): Fuld disassembly af hele `U23`.
7. `09_TIMER_ISR_og_SPIN_WAND_rutiner.asm`, `10_SPIN_WAND_og_Lexichip_Write_Rutiner.asm`, `11_Timer_Callbacks_SPIN_WAND.asm`: Kortlægger timer-callbacks (`SUB_02A396` og `SUB_038FBA`).
8. `12_ROM_Modulations_Tabeller_og_Subrutiner.md`: De 3 modulations-ROM-tabeller i `U22` (`0x05294E` 201 bytes kvartbølge, `0x052A18` 32 bytes A, `0x052A38` 32 bytes B) og `SUB_039400` / `SUB_03B4E4`.
9. `13_Eksakt_ROM_Modulations_Skalering.asm` & `14_SUB_03BEA6_Fuld.asm`: Beviser at `0x038FBA` + `SUB_03BEA6` er bruger-programmerbar MIDI/LFO-router (`LFO 1`/`LFO 2`), mens algoritmens faste `SPIN` og `WAND` kommer direkte fra preset-tabellen.
10. `FINAL_DSP_SPECIFICATION.md`: Samlet arkitektur-specifikation.

---

## 4. Verificerede Hardware-aflæsninger (Lexicon 300 v3.5 vs. v3.00 ROM)
* **Sample-rate:** `48 kHz` (`w * 4 / 48.0 ms`).
* **`P101 LARGE HALL` (Random Hall, `algo=1`):** `SIZE=37.1m`, `RTIM=2.00s`, `SHPE=120`, `SPRD=157`, `DIFF=65%`, `SPIN=38`, `WAND=10100 us`, `ROLL=900 Hz`, `TDCY=3600 Hz`, `BASS=1.20x`, `XOVR=200 Hz`, `SHLF=-6.0 dB`.
* **`P114 SYNTH HALL` (Random Hall, `algo=1`):** `SIZE=22.0m`, `DIFF=99%`, `SPIN=30`, `WAND=147 us`.
* **`P118 STAIRWELL` (Ambience, `algo=2`, v3.5 HW):** `RTIM=3.52s`, `SIZE=25.9m`, `DIFF=99%`, `ROLL=4400 Hz`, `TDCY=FULL (20000 Hz)`, `DDLY=0.0 ms`, `PDLY=23.6 ms (1132 samples)`, `RLVL=-4.0 dB`, `SPIN=0`, `WAND=0`.
* **`P119 *Hangar` (Ambience, `algo=2`, v3.5 HW):** `RTIM=6.42s`, `SIZE=37.7m`, `DIFF=34%`, `ROLL=5500 Hz`, `TDCY=5000 Hz`, `DDLY=56.5 ms (2712 samples)`, `PDLY=26.1 ms (1252 samples)`, `RLVL=-8.0 dB`, `SHLF=-10.5 dB`, `SPIN=33`, `WAND=7434 us`.
* **`P126 RICH PLATE` (Rich Plate, `algo=0`):** `SIZE=24.2m`, `RTIM=1.70s`, `SHPE=16`, `SPRD=31`, `DIFF=99%`, `SPIN=82`, `WAND=0 us`, `ROLL=14200 Hz`, `TDCY=12800 Hz`, `BASS=1.00x`, `XOVR=800 Hz`.
* **Vigtig ROM-observation (`SPIN` vs `WAND`):** Alle 8 `Rich Plate`-presets (`P126`–`P133`) har `WAND = 0.0 us` og `SPIN = 0..82`. Alle `Random Hall`-presets (`P101`–`P115`) bruger både `SPIN` (`0..45`) og `WAND` (`0..11348 us`).

---

## 5. Aktuel Status & Præcist Næste Skridt (Start i `STATE: DIAG`)
1. **Lige nu (uafsluttet problem på Hall & Plate i `v9.6.4`):**
   * `P126 Rich Plate` rumkarakter er godkendt ("virkelig ens"), men brugeren oplever stadig ubalance i modulationen (`P101 Large Hall` mangler hørbar modulation sammenlignet med Lexicon 300 v3.5, mens `Rich Plate` tidligere havde for meget).
   * **Første handling i ny tråd (`STATE: DIAG` — 100 % read-only):** Kør én samlet read-only Python-udlæsning af `rpi_headless/HeadlessMain.cpp` (hvordan web-UI'et indlæser og sender `rand`/`wand` ved presetskift) + `PluginProcessor.cpp` (`setCurrentProgram` & `processBlock`) + `RandomHallEngine.h` (`L095..L135`) + `RichPlateEngine.h` (`L095..L135`) for at bevise, om `wand`/`rand` blokeres, overskrives eller afkobles i kæden mellem web-UI, APVTS og motorerne.
2. **Næste fase når Hall & Plate er 100 % låst (`Ambience` 4-trins isolationstest på HW):**
   * Kør et tørt snare-/klap-impuls igennem `P119 *Hangar` på fysisk Lexicon 300 v3.5 (`RTIM = min`) for at kortlægge:
     1. `DIFF = 0%` vs `99%` (rammer `DIFF` også de tidlige refleksioner eller kun halen?)
     2. `SIZE = 5m` vs `50m` (`PDLY=0, DDLY=0`) og `DDLY = 0` vs `50` vs `100 ms` (hvad styrer refleksionstiderne?)
     3. `RLVL = OFF (-48 dB)` vs `0 dB` ved `RTIM = 4.0s` (føder refleksionerne tanken serielt eller parallelt?)
     4. `ROLL = 900 Hz` / `TDCY = FULL` vs omvendt (placering af `ROLL` vs `TDCY` i signalvejen).
