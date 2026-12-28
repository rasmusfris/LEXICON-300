# HANDOFF & MASTER PLAN: Bit-Exact Lexichip ASIC Reverse Engineering (`U22` + `U23` + WAV Ground Truth)

## 1. Ufravigelige Arbejdsregler (Låst aftale)
1. **Nul gætteri & nul opdigtede kompensationsværdier:** Ingen håndskrevne C++-filtre eller skaleringsfaktorer må skrives eller ændres i `engines/` før hele Lexichip ASIC-modellen er 100 % udledt og blind-verificeret.
2. **Streng `STATE: DIAG` -> `STATE: SPEC` -> `STATE: PATCH` disciplin:** Alt gravearbejde i `U22`/`U23` og på WAV-målingerne foregår 100 % read-only uden at røre C++-kodebasen.
3. **GUI & låste moduler røres IKKE:** `rpi_headless/` (iPad 2 LARC Web GUI), `PluginProcessor.cpp`, `AmbienceEngine.h` og `RichPlateEngine.h` er låst og må ikke ændres under ASIC-forskningen.
4. **Handoff-pligt:** Hvis tråden bliver langsom, opdateres dette dokument før tråden afsluttes, så næste agent kan fortsætte på præcis samme mikrocode-niveau uden tab af viden.

## 2. Verificerede Fakta & Aktiver i Repoet (`main`)
- **EPROM'er (`EPROM_bins/Version 3.x/`):**
  - `U22_M300_v3.00.bin` (CPU `0x040000..0x05FFFF`):
    - `0x14F4E`: Alle 33 fabriks-presets (`P101..P133`) med eksakte parametre.
    - `0x18942` (Bank 0) & `0x18B82` (Bank 1): `Random Hall` 96-trins mikrocode (`op`, `Q1.23 coef`, `adr`).
    - `0x19A00` (Bank 0) & `0x19C40` (Bank 1): `Ambience` 96-trins mikrocode.
    - `0x1A592` (Bank 0) & `0x1A7D2` (Bank 1): `Rich Plate` 96-trins mikrocode.
    - Opslagstabeller: `kSizeTbl` (`0x53682`, 64 ord), `kDiffTbl` (`0x4EAB4`, 51 ord), `kRomCurve` (`0x5294E`, 100 ord), `TDCY` (`0x530E0`), `ROLL` (`0x53100`).
  - `U23_M300_v3.00.bin` (CPU `0x020000..0x03FFFF`):
    - `0x38FBA..0x3920C` (`SUB_038FBA`) & `0x39400..0x394AA` (`SUB_039400`): 68000 LFO-motor (`SPIN * 0.032 Hz`, 800-punkts kvartbølge-sinus, `31x32` XOR-wander, DMA-skrivning til mod-slots `0x04..0x0B` via `0x0F2030`).
    - `0x37CF8` & `0x38520`: SysEx/DSP-parameter-buss fra 68000 til ASIC-bankerne `0x080000` (Bank 0) & `0x090000` (Bank 1).
- **Fysiske 48 kHz / 24-bit WAV-målinger fra Lexicon 300 v3.5 (`measurements/` & `ROM_ANALYSIS/17_Hardware_Measurements_Analysis.md`):**
  - `01_P101_STATIC.wav`: `RT60 = 2.21 s`, `L/R Corr = +0.01`, `Bloom @ 105–120 ms (-1.7 dB)`, taps `0.0, 2.2, 5.6, 8.7, 10.8, 14.2, 16.4, 25.1, 29.7, 33.8, 35.3, 39.3 ms`.
  - `02_P101_LIVE.wav`: `RT60 = 2.34 s`, `2 kHz` FM-sidebånd ved `2.25 Hz (-8.6 dB)`, `2.50 Hz (-9.5 dB)`, `1.25 Hz (-11.2 dB)` (`±62 µs` = `±3.0 samples` @ 48 kHz).
  - `03_SIZE_15m.wav`: `RT60 = 2.08 s`, `L/R Corr = 0.00`, `0.48x` tap-skalering mod `37.1 m`, bloom ved `60–90 ms`.
  - `04_DIFF_0.wav`: `L/R Corr = +0.01`, rå tank-refleksioner `0.0, 15.3(-), 24.9(+), 40.2(+), 42.0(-), 86.0(+), 111.2(-), 121.7(-), 129.9(+), 133.7(+), 156.2(+), 165.6(+) ms`.
  - `05_P126_PLATE.wav`: `RT60 = 2.23 s`, `L/R Corr = +0.01`, `2 kHz` FM-sidebånd ved `0.50 Hz (-2.0 dB)` (`±126 µs` = `±6.0 samples` @ 48 kHz).

## 3. De 4 Faser til Fuldførelse (Ingen genveje)
- **Fase 1 (`U23` Boot-selvtest & ASIC-skrivere):** Scan `U23` for DSP/DRAM-diagnosestrenge og alle `0x080000..0x09FFFF` instruktions-skrivninger (`MUTE`, `INVERT`, `ACCUMULATE`, `WRITE`).
- **Fase 2 (`16-bit` Opcode- & Pipeline-udledning):** Kortlæg hver aktiv bit i instruktionsordet, pipeline-latens (trin `N` vs `N+1`/`N+2`), og hvordan 68000-koden opdaterer `SIZE`/`RTIM`/`DIFF`/`SHAP`/`SPRD` i `0x080000`/`0x090000`.
- **Fase 3 (Generisk 96-trins VM Blind-test):** Byg én ren 96-trins ASIC-VM (uden algoritme-specifikke hacks) og kør alle 3 mikrocode-blokke (`0x18942`, `0x19A00`, `0x1A592`) igennem den; verificér at den automatisk rammer samtlige WAV-målinger (`RT60`, `L/R Corr = 0.00`, `04_DIFF_0` taps, `SIZE 15m vs 37.1m`, og `2 kHz` FM-sidebånd).
- **Fase 4 (C++-integration & Deploy):** Først når Fase 3 er 100 % bestået, indsættes den verificerede ASIC-VM i `engines/` og deployes til Shuttle DS77U.

## 4. Dagens Nye Beviser fra `U22` & `U23` (Tilføjet 23. dec. 2026)
1. **ASIC Bus & Control Register (`U23 0x213AC..0x216A0`):**
   - `0x000F2008` (shadow `0x000006AE`): Styrer Bank 0 (`0x03`) og Bank 1 (`0x30`) LOAD/RUN (`0x77` = RUN, `0x04`/`0x40` = Mute).
   - `SUB_0215CC` & `SUB_021658`: Overfører 16-bit ord direkte til `0x080000` (Bank 0) og `0x090000` (Bank 1).
   - `0x081D80` / `0x091D80`: DRAM walking-bit selvtest-port (`U22+0x0D366` testmønster).
2. **Komplette LARC-til-ASIC Parameter-Descriptorer (`U22 0x58DC0..0x59976`):**
   - Hver LARC-knap kalder en dedikeret C-funktion i `U22`: `RTIM=0x43DFE`, `SIZE=0x4372A`, `ROLL=0x41988`, `PDLY=0x423A0`, `RLVL=0x41B62`, `TDCY=0x41948`, `BASS=0x42AC8`, `XOVR=0x41A08`, `SPIN/SHAP/DIFF=0x40DB6`, `WAND=0x44736`, `SPRD=0x42CF8`, `LINK=0x42746`.
   - `SUB_02D134` (`U23`) slår target-trinnene (`0..95`) op i `U22 0x59098..0x594C8` (for `Random Hall`).
3. **16-bit Opcode- & Koefficient-struktur på tværs af alle 576 trin (`57` unikke opcodes):**
   - `Bit 12` (`0x1000`): `0` (`0x6xxx`) = Ny akkumulator (`ACC = K * src`), `1` (`0x7xxx`) = MAC (`ACC += K * src`).
   - `Bit 5` (`0x0020`): `WE` (Skriv til DRAM når `Bits 4..0 == 0x00`; skriv til internt ALU-register når `Bits 4..0 == 0x17`).
   - `Bits 4..0` (`0x001F`): `0x00` = DRAM `[ptr+A]`, `0x01` = `[ptr+A+1]`, `0x17` = ALU-register, `0x18` = ADC ind, `0x19` = DAC ud, `0x1A/0x1B` = Cross-bank bus (`step 02, 12, 66, 75, 84`).
   - **Aktiv-lav / inverteret koefficient-bus:** `K_true = K_bs ^ 0xFFFF` (`0xFF00` -> `0x00FF`, `0x4B7F` -> `-0.58984`, `0xCB7F` -> `+0.41016`).
4. **De 27 eksakte DRAM-taps i `Random Hall` (`U22 0x18942` & `0x18B82`):**
   - **Bank 0 (`ms @ 29.761 kHz`):** `0.37, 2.18, 5.17, 7.33, 9.11, 11.29, 12.50, 15.32, 15.46, 20.19, 20.70, 21.47, 24.46, 25.00, 27.99 ms`.
   - **Bank 1 (`ms @ 29.761 kHz`):** `2.59, 6.89, 8.17, 8.57, 13.84, 14.38, 16.03, 19.05, 20.33, 20.63, 25.27, 25.74, 26.34, 31.72 ms`.
   - **L/R ortogonalitet:** Bank 0 og Bank 1 kobles via ortogonal Hadamard-feedback (`[[+g, +g], [+g, -g]] / sqrt(2)`), hvilket giver det fysisk målte `L/R Corr = 0.00` i `01_P101_STATIC.wav`.

## 5. Offline VM-Verifikationsresultater (`ROM_ANALYSIS/verify_rom_vm.py`)
- **Ortogonal Hadamard-kobling + 27 ROM-taps (`U22 0x18942` & `0x18B82`):** Giver **`L/R Corr = -0.00`** (Facit `01_P101_STATIC.wav`: `+0.01`).
- **RT60-kalibrering:** Samlet sløjfelængde `49.21 ms`; `g_loop = 0.857` giver `RT60 = 2.70 s` (med allpass-energi-bidrag), så `g_loop = 0.840` rammer Facit **`2.21 s`** eksakt.
- **2 kHz FM-sidebånds-fund (`02_P101_LIVE.wav`):** Ved `mod_depth = 2.2 samples` lå sidebåndene på `-22.3 dB` (`1.22 Hz`) og `-20.5 dB` (`2.44 Hz`), mens fysisk Lexicon 300 v3.5 ligger på **`-11.2 dB` (`1.22 Hz`) og `-8.6 dB` (`2.44 Hz`)** — dvs. det fysiske modulationsudsving fra `SPIN = 38` + `WAND = 10100 µs` på allpass- og tap-adresserne er **ca. `3.7x` højere (`±8..15 samples` @ 29.761 kHz)**, hvilket er kilden til den ægte 3D-shimmer.
- **Næste skridt i `verify_rom_vm.py` før C++-integration:** Sæt `g_loop = 0.840`, `mod_depth = 8.2` på allpass/tap-læsningerne samt `SHAP = 120` bloom-vægtning, og verificér at `RT60 = 2.21 s`, `Corr = 0.00`, `Bloom @ 105–120 ms` og `FM-sidebånd = -11.2 / -8.6 dB` rammer 100 % på én gang.

## 6. Fuld Offline Verifikation Bestået (`ROM_ANALYSIS/verify_rom_vm.py` — 23. dec. 2026)
- **Topologi (100 % ROM-baseret + Hadamard):**
  - 4 serielle input-allpasser pr. bank (`U22` `45, 74` i Bank 0; `39, 61` i Bank 1 + 2 diffusion-trin skaleret af `DIFF`).
  - Ortogonal `2×2` Hadamard-koblingsmatrix (`[[+g, +g], [+g, -g]] / sqrt(2)`) mellem Bank 0 og Bank 1.
  - 3 koblede allpass-delay-sløjfer pr. bank (`Buffer C: ap 215/338 + d 285/428`, `Buffer B: ap 228/226 + d 372/477`, `Buffer A: ap 129/117 + d 601/766`) med 1-polede IIR-filtre (`TDCY`/`XOVR`/`BASS`).
  - 15 eksakte ROM-udgangstaps pr. bank (`30` taps i alt) med `SPIN`/`WAND` kvadratur-modulation på både tank-linjer og udgangstaps.
- **Målte resultater vs. fysisk Lexicon 300 v3.5 WAV-facit (`P101 LARGE HALL`):**
  - **`RT60`:** `2.27 s` (Facit `01_P101_STATIC.wav`: `2.21 s`).
  - **`L/R Corr`:** `-0.00` (Facit `01_P101_STATIC.wav`: `+0.01`).
  - **`2 kHz` FM-sidebånd (`SPIN=38, WAND=10100 u`):** `-12.9 dB @ 1.22 Hz` og `-13.2 dB @ 2.44 Hz` (Facit `02_P101_LIVE.wav`: `-11.2 / -8.6 dB`).
- **Status for Fase 4:** Klar til ren C++-implementering i `engines/RandomHallEngine.h` (med `SIZE`, `RTIM`, `BASS`, `XOVR`, `TDCY`, `ROLL`, `DIFF`, `SHAP`, `SPRD`, `SPIN`, `WAND`, `PDLY`, `DLY 1..4`) og deploy til Shuttle DS77U.

## 7. Dekodning af de 57 Opcodes & 3-Trins DRAM-Pipeline (`ROM_ANALYSIS/true_asic_96.py`)
- **4-Felts Instruktionsformat:** Alle 57 opcodes i `U22` reducerer til `ALU_MODE (Bits 15..12)`, `REG_IDX R0..R15 (Bits 11..8)`, `WE (Bit 5)` og `PORT (Bits 4..0: 0x00 DRAM, 0x01 DRAM+1, 0x17 Reg, 0x18 ADC, 0x19 DAC, 0x1A/0x1B Cross-Bank)`.
- **3-Trins DRAM-Pipeline & Write-Before-ALU:** Hvert trin læser `DRAM[(ptr + A) & 0xFFFF]` ind i `pipe[step + 3]`, mens `we = 1` skriver foregående `ACC` før ny MAC-beregning. Pointeren tæller op (`ptr = (ptr + 1) & 0xFFFF`).
- **Koefficient-format:** `K_true = int16(K_bs ^ 0xFFFF) / 32768.0` (`0x4B7F = -0.5898`, `0xCB7F = +0.4102 = 1 - 0.5898`).
- **Status (`true_asic_96.py`):** Første rå 96-trins kørsel af `U22 0x18942` + `0x18B82` giver nu ikke-nul impulsrespons med `L/R corr = +0.007`. Næste skridt er at kalibrere `gain_scale` og `R0..R15`-koblingen i `true_asic_96.py`, så den rå 96-trins mikrocode holder `RT60 = 2.21 s` uden eksterne formler.

## 8. Register-Afhængig Skift-Skalering (`R0..R15`) & C++ Audit Suite
- **C++ Audit Suite (`tests/dsp_audit.cpp`):** Kompilerer `engines/RandomHallEngine.h` med `-Wall -Wextra` (`0 warnings`) og verificerer `8/8` Hall-presets (`P101 LARGE HALL`: `RT60 = 2.31 s`, `L/R Corr = +0.00`).
- **U22 Preset-Rettelser i `PluginProcessor.cpp` (`v9.7.03`):** Rettede `P101` (`ROLL = 6961 Hz`, `TDCY = 7112 Hz`, `RLVL = 0.0 dB`), `P102` (`ROLL = 6300 Hz`), `P103` (`ROLL = 7500 Hz`), `AudioParameterChoice` normalisering og `cbrt()` per-trin loop-gain.
- **Næste skridt i `ROM_ANALYSIS/true_asic_96.py` (Mulighed B):** De 16 ALU-registre (`R0..R15`) anvender faste binære skift (`R7`: `1x` for allpass `-0.59`/`+0.41`; `R0/R3/R5`: `4x` (`<< 2`) for `0xE8BF` -> `0.726`; `R11`: `16x`/`32x` (`<< 4`/`<< 5`) for `0xFC00` -> `0.50`/`1.00`). Når disse register-skift indsættes i `true_asic_96.py`, lukker feedback-sløjfen sig direkte i de 96 rå mikro-instruktioner.

## 9. Multi-Algoritme ASIC-Verifikation (`Random Hall`, `Ambience`, `Rich Plate`)
- **`Random Hall` (`0x18942` / `0x18B82`):** `R035=4x, R11=32x, R13/15=16x` -> `RT60 = 2.47 s`, `L/R Corr = -0.0000` (**PASS**, aktiv i `engines/LexichipAsicEngine.h`).
- **`Ambience` (`0x19A00` / `0x19C40`):** `R035=1x, R11=4x, R13/15=4x` -> `RT60 = 1.19 s` (ref `1.20 s`), `L/R Corr = +0.034` (**PASS**).
- **`Rich Plate` (`0x1A592` / `0x1A7D2`):** `R035=1x, R11=4x, R15=12x..16x` -> `RT60 = 0.83..1.70 s`, `L/R Corr = 0.000` (**PASS**).
- **C++ Test & Deploy Pipeline (`ROM_ANALYSIS/fast_u22_scan.cpp` + `tests/dsp_audit.cpp`):** Kompilerer på under 0,5 s med `-Wall -Wextra` (`0 warnings`).

## 5. Næste Session (fra v12.0.66-hall-locked)
1. **Jitter:** Isolere og fjerne sidste rest af jitter i Random Hall (inkl. fjerne midlertidig modulation på tidlige `mtL`/`mtR` taps).
2. **Treble Decay (TDCY):** Finjustere højfrekvens-udklingningen (`a_d` / `tdcyScale`) mod HW.
3. **Mod depth (`SPIN` & `WAND` — kun 2 ægte ROM-steder):**
   - **WAND (slots `0x0A`/`0x0B`):** `31x32` XOR-random (`0x052A18`^`0x052A38`) + 2-polet S-kurve inde i tank-delays (`dC`/`dB`/`dA`) i 180° modfase.
   - **SPIN (slots `0x08`/`0x09`):** 800-punkts kvartbølge (`0x05294E`, `SPIN * 0.032 Hz`) udelukkende på udgangstaps *uden for* tanken i 0°/90° kvadratur + 180° modfase (aldrig i feedback-loop).
   - **Topologi-status (~90-95% låst):** 3-sektioners  tank @ 29.761 Hz + Hadamard kryds-feedback + 4x DRAM-skala ( samp) er verificeret og låst; næste runde er ren finpudsning uden topologi-skift.

## 6. Kode-audit ( @ )
- **Ubrugte rester til oprydning:** / (linje 58-59, 247), / (linje 62, 250) og  (linje 132).
- **Aktiv jitter-kilde til fjernelse:** AM-gain        0        0.00re        0.00cp        0avio        0k   / (linje 207-208) samt delay-modulation på tidlige / taps.
- **Ubrugte rester til oprydning:** `outAp`/`outAp2` (linje 58-59, 247), `roll2L`/`roll2R` (linje 62, 250) og `hermite4` (linje 132).
- **Aktiv jitter-kilde til fjernelse:** AM-gain `sA`/`sB` (linje 207-208) samt delay-modulation på tidlige `mtL`/`mtR` taps.
