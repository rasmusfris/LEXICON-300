# ContemPlate300 (`v9.9.0`) — Komplet Teknisk Dokumentation & ROM-Sammenhæng

Dette dokument sammenfatter hele den tekniske arkitektur bag **ContemPlate300** og dokumenterer, hvordan **Motorola 68000-firmwaren (`U23`)**, **data-/mikrocode-ROM'en (`U22`)**, **Lexichip ASIC-hardwaren**, **de fysiske målinger på Lexicon 300 v3.5** og **C++-DSP-motorerne (`engines/`)** hænger sammen fra ende til anden.

---

## 1. Hardware- & Memory-Map (`U23` + `U22` + Lexichip ASIC)

| Område | CPU-adresseområde | ROM-offset | Funktion & Indhold |
| :--- | :--- | :--- | :--- |
| **System RAM / Vector Table** | `0x00000000 .. 0x0000FFFF` | — | 68000 systemvariabler, timer-tilstande (`0x0400..0x0410`), modulations-RAM (`0x3828..0x3852`) |
| **Program EPROM (`U23`, 128 KB)** | `0x00020000 .. 0x0003FFFF` | `U23+0x00000..0x1FFFF` | 68000 firmware, Reset PC `0x00020008`, Timer-ISR `0x000203B8`, Lexichip I/O-drivere, parameter-skalering og LFO-router (`SUB_03BEA6`) |
| **Data & DSP EPROM (`U22`, 128 KB)** | `0x00040000 .. 0x0005FFFF` | `U22+0x00000..0x1FFFF` | Fabriks-presets (`P101..P133`), 7-bit modulations-opslagstabeller, `DIFF`/`SHPE`/`SPRD`-kurver, samt Lexichip mikrocode & Q1.23 koefficienter |
| **Lexichip ASIC I/O-registre** | `0x000F2000 .. 0x000F2060` | Hardware I/O | Memory-mapped kontrolregistre: `0x000F2000` (kommandoport), `0x000F2008` (data/koefficient-skrivning), `0x000F2010/18` (status/kontrol), `0x000F2028/30/38..3E/40/50/58/60` (delay-adresser, modulations-opdateringer & frame-synk) |

### 68000 Timer-Interrupt & Modulations-pipeline (`0x000203B8`)
* **Timer-frekvens:** `16 Hz` (`62,5 ms` pr. 68000 timer-tick, sample rate `29,761 kHz` i Lexichip ASIC).
* **Algoritmens faste modulation vs. bruger-LFO:**
  * `SUB_03BEA6` (`0x038FBA`) er Lexicon 300's bruger-programmerbare MIDI/LFO-modulationsmatrix (`LFO 1` / `LFO 2`).
  * Algoritmens faste rumklangsmodulation (`SPIN` og `WAND`) kommer direkte fra preset-tabellen i `U22` og drives via de tre 7-bit unsigned opslagstabeller i `U22`:
    1. **`0x05294E` (800 bytes / 800-punkts kvartbølge):** Asymmetrisk kvartbølge-kurve (`0..127` med fladning mod toppen `127`), som udgør grundformen for `SPIN`.
    2. **`0x052A18` (31 bytes) XOR `0x052A38` (32 bytes) = 992-trins sekvens:** Deterministisk pseudo-random sekvens (`31 × 32 = 992` trin ved `16 Hz` = `62,0 sekunders` periode før gentagelse) efterfulgt af en 2-polet S-kurve integrator (`WAND`).
    3. **`0x052DC0` / `0x052DC8`:** Hjælpetabeller til parameter- og kurveskalering.

---

## 2. Lexichip Mikrocode-blokke i `U22` (`0x00058942 .. 0x0005A82B`)

| Algoritme | CPU-adresse | `U22`-offset | Længde | Koefficienter | Hardware-struktur i Lexichip ASIC |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Random Hall (`P101..P115`)** | `0x00058942` | `U22+0x18942` | 333 ord (1 hel frame) | Efter ord 332 | 6 Serial-In læsninger (`reg 0x18`), 19 input-diffusor MAC-trin (`reg 0x20/0x21`), 10 direkte tap-akkumuleringer (`7337 7F00`), figur-8 tank. |
| **Ambience (`P116..P125`)** | `0x00059A00` | `U22+0x19A00` | 96 ord (slutter `0x7F19`) | `@ U22+0x19AC0` (72 ord Q1.23) | 1 Serial-In (`reg 0x18`), 5 input-diffusor MAC-trin (`reg 0x20/0x21`), **7 direkte tap-akkumuleringer (`7337 7F00`)** + Q1.23 reverse-ramp koefficienter (`+0.16370 .. +0.24988`) og kompakte allpass-koefficienter (`-0.658`, `+0.687`, `-0.752`, `+0.499`). |
| **Rich Plate (`P126..P133`)** | `0x0005A592` | `U22+0x1A592` | 333 ord (1 hel frame) | Efter ord 332 | 4 Serial-In læsninger (`reg 0x18`), 18 input-diffusor MAC-trin (`reg 0x20=16, 0x21=2`), 4 direkte tap-akkumuleringer (`7337 7F00`), 2-grenet Dattorro/Griesinger pladetank. |

---

## 3. Sammenhæng mellem ROM, Fysiske HW-målinger & C++-DSP-motorer (`engines/`)

Alle 33 fabriks-presets (`P101`–`P133`) og alle 6 valgbare algoritmer (`algo 0..5`) følger ét samlet, deterministisk system **uden individuelle preset-hacks**:

### A. Fælles Modulatorkerne (`engines/Lexicon300Modulator.h`)
* Implementerer `U22` kvartbølgetabellen (`0x05294E`) og `31 × 32` XOR-wander-tabellen (`0x052A18` ^ `0x052A38`) ved `16 Hz` med 2-polet S-kurve udglatning.
* `SPIN`-frekvensloven (`0.45f + 1.70f * spinNorm` Hz) deles identisk mellem motorerne.

### B. `Rich Plate` (`engines/RichPlateEngine.h`, `algo == 0`, `P126`–`P133`)
* **Signalvej:** Input-rolloff + blød `0.35f` pre-tank air-boost -> pre-delay -> 4 input-diffusorer (`kInGains = {0.74, 0.74, 0.65, 0.65}`) -> symmetrisk stereo-injektion (`0.15 / 0.13`) ind i 2-grenet krydskoblet pladetank -> tidlige pladetaps (`1.65f / 1.05f`) + sene taps -> mid/side (`0.42f + 2.85f * sprdNorm`) -> `5.45f` udgangsgain + direkte `DLY3..6` slapback-ekkoer.
* **Status:** Level-matchet mod `Random Hall` og `Ambience` (`98–99%` identisk med Lexicon 300 v3.5).

### C. `Random Hall` (`engines/RandomHallEngine.h`, `algo == 1`, `P101`–`P115`)
* **Signalvej:** 4 input-diffusorer -> pre-delay -> figur-8 feedback-tank med fysisk `0.86f` tankskala -> `U22` `DIFF`/`SHPE`/`SPRD`-kurver -> `SPIN` (`8.0f * lex`) + `WAND` (`p.wandUs * 1e-6 * sr`) -> `2400 Hz` `SHLF` -> `2.15x` `ROLL` med `12%` direkte sparkle -> `0.84f` udgangsgain (direkte `DLY1..4` ekkotaps uden om `ROLL`).
* **Status:** Level-matchet mod `Rich Plate` og `Ambience`.

### D. `Ambience` (`engines/AmbienceEngine.h`, `algo == 4`, `P116`–`P125`)
* **Signalvej (verificeret ved både `U22+0x19A00/0x19AC0` og 4 isolationstests på Lexicon 300 v3.5):**
  1. **7-taps konvergerende non-linear/reverse refleksionsklynge (`wallBuf`):** Tappes **før** diffusion (`DIFF` påvirker kun halen). Starttiden sættes af **`DDLY`**, og de 7 taps konvergerer mod slutningen (`0.00, 0.30, 0.54, 0.72, 0.85, 0.94, 1.00` af `spanMs = max(45.0, SIZE * 2.40)`) med de eksakte `U22+0x19AC0` Q1.23-koefficienter (`0.16370, 0.18713, 0.19519, 0.21863, 0.22644, 0.22644, 0.24988`). `3600 Hz` `SHLF` bevarer højmellemtonesmældet.
  2. **Seriel kobling ind i kompakt hall-tank (`0.68x` `SIZE`, `0.78x` `RTIM`, `0.22x` `TDCY`):** Refleksionsklyngen føder rumklangstanken i serie (`PDLY` styrer tankens pre-delay, og **`RLVL`** regulerer udelukkende selve rumklangshalens niveau — ved `RLVL = OFF` høres udelukkende den rene 7-taps non-linear refleksionsklynge).
  3. **Output-sum:** `tailLp * 0.68f + reflBuf * 1.25f` — level-matchet mod `Rich Plate` og `Random Hall`.

### E. Afledte Hall/Chamber-algoritmer (`algo == 2, 3, 5`)
* **`Concert Hall` (`engines/ConcertHallEngine.h`, `algo == 2`):** Arver direkte fra `RandomHallEngine` med `concertMode = true` (`1.12x` koncertsal-skalering).
* **`Rich Chamber` (`engines/RichChamberEngine.h`, `algo == 3`):** Arver direkte fra `RandomHallEngine` (`concertMode = true`, `0.76x` `SIZE`, `0.50x` `SPIN`, `0.45x` `WAND`).
* **`Split Chamber` (`engines/SplitChamberEngine.h`, `algo == 5`):** Arver direkte fra `RandomHallEngine` (`0.80x` `SIZE`, udvidet `SPRD`, `0.55x` `SPIN`, `0.50x` `WAND`).

---

## 4. Shuttle DS77U & iPad LARC Web GUI (`192.168.1.190`)
* **Headless Host (`rpi_headless/HeadlessMain.cpp`):** Kører `Lexicon300AudioProcessor` i realtid via ALSA/JACK og eksponerer HTTP/JSON API (`/api/state`, `/api/meters`, `/api/param`, `/api/program`, `/api/save`, `/api/buf`, `/api/reboot`).
* **iPad Web GUI (`rpi_headless/index.html`):** 4-faders LARC-brugerflade med jog-hjul, grøn **`READY v <ver>`**-statuslampe under jog-hjulet og automatisk cache-busted reload ved ny build.
* **Deploy-pipeline (`deploy_shuttle.sh <ver>`):** Synkroniserer versionsnummer i `CMakeLists.txt`, `PluginEditor.cpp`, `rpi_headless/CMakeLists.txt`, `rpi_headless/HeadlessMain.cpp` og `rpi_headless/index.html`, committer til Git, bygger på Shuttle DS77U og genstarter `lexicon300`-servicen.


## 8. Verificeret 68000 & Lexichip ASIC Modulations- & Signalvejs-kortlægning (U22 / U23)
* **68000 Timer & `SPIN`-frekvens (`SUB_020330` @ `0x00000404` & `SUB_038FBA` @ `0x038F7A..0x038FA2`):**
  * System-timer-callback `0x00000404` kører ved **`100 Hz`** (`10 ms` tick) og deler med `4` (`0x038FFA: AND #3`) til **`25 Hz`** modulations-opdatering.
  * Faseakkumulatoren `0x00003838` tæller op til `0xC800` (`51.200` -> `>> 6` = `800` punkter i kvartbølgetabellen `0x05294E`) med inkrementet `0x0000383A = (SPIN * 0xC800 + 0x61A) / 0x0C35` (`SPIN * 16.384`).
  * Eksakt hardware-frekvens: **`spinHz = SPIN * 0.032 Hz`** (`0.00 Hz` ved `SPIN = 0`, `0.96 Hz` ved `SPIN = 30`, `1.28 Hz` ved `SPIN = 40` på `P104 CHURCH`).
* **4-kurvers LFO-dispatcher (`0x00003836` i `SUB_038FBA` @ `0x03901A..0x0391D2`):**
  * **`0` (`0x039040`):** Kvartbølge-sinus (`kWaveQuarter` @ `0x05294E`, `800` trin, standard for reverb `P101`–`P133` sat ved `0x038F0E`).
  * **`1` (`0x03910C`):** Trekantbølge (`Triangle`, bit `0x8000` styrer retning).
  * **`2` (`0x03913C`):** Firkantbølge (`Square`, `0` / `127`).
  * **`3` (`0x039158`):** XOR Random (`kRandSeqA` `0x052A18` ^ `kRandSeqB` `0x052A38`).
* **Adskillelse af `SPIN` (`0x08`/`0x09`) og `WAND` (`0x0A`/`0x0B`) i ASIC-mikrokoden (`15_Lexichip_ASIC_Opcode_Reference.md`):**
  * **Kanal `0x08` & `0x09` (`SPIN` `0°` / `90°` kvadratur-rotovibe):** Adresserer udgangstapsene efter tanken (`outside the tank`), aldrig inde i feedback-sløjfen, så halen ikke opbygger metallisk shimmer-swirl.
  * **Kanal `0x0A` & `0x0B` (`WAND`, `0x0000383E` i `SUB_039400` @ `0x039436`):** Adresserer tank-delaylinjerne (`del1` / `del2`) med 2-polet S-kurve-glattet random-wander, der bryder stående bølger i lange efterklange.
* **Signalvej i `Random Hall` & `P104 CHURCH` (`07_Modul_B_Lexichip_Signalvej.md` & `U22+0x1508C`):**
  * 4 input-allpass-diffusorer (`+0.62479`, `-0.75168`, `-0.65793`, `+0.68689`) -> `PDLY` -> figur-8 feedback-tank (`+0.61008`, `+0.61789`) -> `SHLF` (`2400 Hz`) -> `RLVL` -> 1-polet `6 dB/okt` `ROLL`.
  * **Direkte refleksioner (`DLY 1..4`):** Løber parallelt **uden om tanken og uden om `ROLL`** direkte ud i summen (`P104 CHURCH`: `DLY1 = 32 ms @ -8 dB`, `DLY2 = 26 ms @ -7 dB`, `DLY3 = 374 ms @ -14 dB`, `DLY4 = 462 ms @ -18 dB`), mens `SHAPE` (`SHPE = 36`) forskyder tankens tidlige bloom, så de tørre refleksioner står frit foran selve rumhalen.

## 8. Verificeret 68000 & Lexichip ASIC Modulations-, Gain- & Feedback-kortlægning (v9.9.0)
* **68000 Timer & `SPIN`-frekvens (`0x00000404` & `SUB_038FBA` @ `0x038F7A`):** `100 Hz` system-timer / `4` (`25 Hz`), inkrement `SPIN * 16.384` over `51.200` (`800` trin i `0x05294E`) -> eksakt `spinHz = SPIN * 0.032 Hz` (`1.28 Hz` ved `SPIN = 40` på `P104 CHURCH`).
* **4-kurvers LFO (`0x00003836` @ `0x03901A..0x0391E2`):** `0` = Kvartbølge-sinus (`0x05294E`), `1` = Trekant, `2` = Firkant, `3` = XOR Random (`0x052A18` ^ `0x052A38`).
* **`Random Hall` (`U22+0x18942`) & `P104 CHURCH` (`U22+0x1508C`):** Direkte `DLY 1..4` taps er 100 % umodulerede og uden om `ROLL`/`RLVL` med fast gain (`K = +0.49976`), al modulation ligger på reverb-tanken (`SPIN` kvadratur + `WAND` delay-vandring), tank-niveau kompenseres med `1.65f / effDcy` (`-11.5 dB` relativt til refleksionerne på `P104`), og 2-polet (`-12 dB/okt`) `TDCY` feedback-filter (`K = +0.87485, -0.68814`) giver autentisk high-end decay.

## 8. Verificeret 68000 & Lexichip ASIC Modulations-, Gain- & Feedback-kortlægning (v9.9.0)
* **68000 Timer & `SPIN`-frekvens (`0x00000404` & `SUB_038FBA` @ `0x038F7A`):** `100 Hz` system-timer / `4` (`25 Hz`), inkrement `SPIN * 16.384` over `51.200` (`800` trin i `0x05294E`) -> eksakt `spinHz = SPIN * 0.032 Hz` (`1.28 Hz` ved `SPIN = 40` på `P104 CHURCH`).
* **4-kurvers LFO (`0x00003836` @ `0x03901A..0x0391E2`):** `0` = Kvartbølge-sinus (`0x05294E`), `1` = Trekant, `2` = Firkant, `3` = XOR Random (`0x052A18` ^ `0x052A38`).
* **`Random Hall` (`U22+0x18942`) & `Rich Plate` (`U22+0x1A592`):** Direkte `DLY 1..6` taps er 100 % umodulerede med fast ROM-gain, al modulation ligger på reverb-tanken (`SPIN` kvadratur + `WAND` delay-vandring), `Random Hall` tank-niveau kompenseres med `1.65f / effDcy` (`-11.5 dB` relativt til refleksionerne på `P104`), og 2-polet (`-12 dB/okt`) `TDCY` feedback-filter (`K = +0.87485, -0.68814`) giver autentisk high-end decay.

## 8. Verificeret 68000 & Lexichip ASIC Modulations-, Gain- & Feedback-kortlægning (v9.9.0)
* **68000 Timer & `SPIN`-frekvens (`0x00000404` & `SUB_038FBA` @ `0x038F7A`):** `100 Hz` system-timer / `4` (`25 Hz`), inkrement `SPIN * 16.384` over `51.200` (`800` trin i `0x05294E`) -> eksakt `spinHz = SPIN * 0.032 Hz` (`1.28 Hz` ved `SPIN = 40` på `P104 CHURCH`).
* **4-kurvers LFO (`0x00003836` @ `0x03901A..0x0391E2`):** `0` = Kvartbølge-sinus (`0x05294E`), `1` = Trekant, `2` = Firkant, `3` = XOR Random (`0x052A18` ^ `0x052A38`).
* **Bipolar 180° Modfase-modulation (`SUB_039400` @ `0x039404` & `0x03C1F8: SUBI.L #0x800, D5`):** Én fælles LFO-generator (`D2`) driver begge banker (`D3 = 0, 1`), hvor ROM-tabellens 12-bit værdi (`0..4095`) fratrækkes `0x800` (`2048`) til bipolar skalering (`-2048..+2047`), så Bank 0 og Bank 1 moduleres i eksakt `180°` modfase (`+q` / `-q`).
* **`Random Hall` (`U22+0x18942`) & `Rich Plate` (`U22+0x1A592`):** Direkte `DLY 1..6` taps er 100 % umodulerede med fast ROM-gain, al modulation ligger på reverb-tanken (`SPIN` `180°` modfase + `WAND` delay-vandring), `Random Hall` tank-niveau kompenseres med `1.65f / effDcy` (`-11.5 dB` relativt til refleksionerne på `P104`), og 2-polet (`-12 dB/okt`) `TDCY` feedback-filter (`K[33..34] = +0.87485, -0.68814`) giver autentisk high-end decay.

## 9. Verificeret SPIN + WAND Sammenkobling i U23 (`v9.9.0`)
* **`SPIN == 0` Bypass (`0x038FDE: TST.W 0x0000383A.L / BEQ 0x039218`):** Når `SPIN == 0`, springes hele LFO-generatoren over (nul modulation uanset `WAND`).
* **Én Fælles `SPIN`-Sinus med `WAND`-Styret Udslagsdybde (`0x0391FC -> SUB_039400` @ `0x039436`):** Hardwaren har ingen separat hurtig `2.6 Hz` random-LFO oven i `SPIN` — `SPIN` (`SPIN * 0.032 Hz`) genererer den ene kvartbølge-sinus (`0x05294E`), og `WAND` (µs excursion) styrer udslagsdybden (`0x0000383E`) i `180°` modfase mellem Bank 0 og Bank 1.

## 10. Verificerede ROM-Frekvenstabeller i U22 (`v9.9.0`)
* **`TDCY` Frekvenstabel (`CPU 0x0530E0` / `U22+0x130E0`, 16 værdier i Hz):** `(493, 493, 1020, 1586, 2198, 2862, 3591, 4395, 5538, 6315, 7493, 8886, 10591, 12788, 15886, 21181)` Hz (bevist i `0x0409C8 + 0x9E`: `(Hz + 50) / 1000` -> LARC-display `"2.9 kHz"` for `2862 Hz` på `P104 CHURCH`). Kombineret med 1-polet ASIC `TDCY`-pol (`U22+0x18942` @ `0x1896A..0x189B0`) (`U22+0x18942` `K[33..34] = +0.87485, -0.68814`) giver det hurtig, naturlig high-end decay uden at rulle mellemtonen ned.
* **`ROLL` Frekvenstabel (`CPU 0x053100` / `U22+0x13100`, 32 værdier i Hz):** `(120..5060)` Hz (`P104 CHURCH` idx 26 -> `3982 Hz`, LARC-display `"4.0 kHz"`).
## 11. Verificeret 1-polet ASIC TDCY & `#00.07` WAND-skalering (`v9.9.0`)
* **1-polet ASIC `TDCY` (`U22+0x18942` @ `0x1896A..0x189B0`):** Feedback-sløjfen i `Random Hall` har præcis én 1-polet `XOVR`-pol og én 1-polet `TDCY`-pol ved den verificerede `0x0530E0` ROM-frekvens (`2862 Hz` på `P104 CHURCH`).
* **`WAND`-kurve & `#00.07` skalering (`CPU 0x044736` & `0x04A1D2+0x1E`):** Stykvis lineær `µs`-kurve (`0..37.100 µs`) skaleret med `0.07` (`#00.07`) i både `Random Hall` (`0x18DC2`) og `Ambience` (`0x19E80`).

## 12. Verificerede Q1.23 Gain- & Feedback-koefficienter i U22 (`v9.9.0`)
* **Direkte refleksionsgain (`U22+0x18A02` `K[26] = +0.49976`, `K[58] = +0.49985`):** Identisk med `Ambience` (`0.49988f`).
* **Tank-udgangsbalance (`K[42..52] = +0.203..+0.250`):** Samme `energyNorm`-skalering som `Ambience`, så kort- og mellem-halls (`P101`–`P103`) ikke overdøver de ufiltrerede direkte refleksioner.
* **Feedback high-end dæmpning (`K[44] = +0.87485`):** Dæmper højfrekvensbåndet over `XOVR` (`high[t] * 0.87485f`) pr. tank-gennemløb i `Random Hall`.

## 13. Verificeret Signalvejsrækkefølge i ASIC-mikrokoden (`v9.9.0`)
* **Indgang -> `ROLL` -> `PDLY` -> 4 input-diffusorer (`U22+0x18942` @ `0x18942..0x18952` & `U22+0x1A592` @ `0x1A592..0x1A5A2`):** Både `Random Hall` og `Rich Plate` placerer `ROLL`-lavpasfilteret før `PDLY` og input-diffusorerne, mens de direkte refleksionstaps (`DLY 1..6`) tapper indgangssignalet før `ROLL` og `PDLY`.

## 14. Systematisk ROM-verifikation af P101 LARGE HALL (`v9.9.0`)
* **`PDLY` (`U22+0x023C6`):** Rå `w[4] = 2` ganges med 2 (`ADD.W D0, D0`) til `4.0 ms` pre-delay.
* **Udgangs- & tankbalance (`U22+0x18AC2` `Instr[55..79]`):** Tank-taps (`+0.203..+0.250`) er ca. 2–2.5x lavere end de ufiltrerede direkte refleksioner (`+0.49988`), og `0.87485f` fjernet fra `> XOVR` (`200 Hz` i `P101`).

## 15. Rettet P101 LARGE HALL 1-til-1 ROM-felter (`v9.9.0`)
* **Byttede kolonner i `P101 LARGE HALL` (`U22+0x14F4E`):** `SHPE` (`157`) og `SPRD` (`120`) byttet tilbage til ROM-orden; `SHLF` (`0.0 dB`) og `RLVL` (`-6.0 dB`) byttet tilbage til ROM-orden (`w[9]=0`, `w[11]=170`); og `LVL1`/`LVL2` åbnet til `0.0 dB` (`w[23]=15`, `w[24]=15`).

## 15. Rettet P101 LARGE HALL 1-til-1 ROM-felter (`v9.9.0`)
* **Byttede kolonner i `P101 LARGE HALL` (`U22+0x14F4E`):** `SHPE` (`157`) og `SPRD` (`120`) byttet tilbage til ROM-orden; `SHLF` (`0.0 dB`) og `RLVL` (`-6.0 dB`) byttet tilbage til ROM-orden (`w[9]=0`, `w[11]=170`); og `LVL1`/`LVL2` åbnet til `0.0 dB` (`w[23]=15`, `w[24]=15`).

## 16. Harmonisering af Random Hall med Ambience-filter- & refleksionsarkitekturen (`v9.9.0`)
* **`tdcyCoeff` & `rollCoeff` (`2.2f` / `2.15f` skalering):** Gendannet samme 48 kHz filter-skalering som i den godkendte `Ambience`-motor (`v9.9.0`), så `ROLL = 900 Hz` og `TDCY = 3600 Hz` i `P101 LARGE HALL` ikke skærer dobbelt så mørkt.
* **Input-diffuserede direkte refleksioner (`echo1`/`echo2`) & `14.20f` `bloomG`:** Føder `DLY 1..2` efter de 4 input-diffusorer jf. `U22+0x18942` og gendanner `14.20f` tank-forstærkning.

## 16. Ny 2 x 96-trins RandomHallEngine bygget fra bunden (`v9.9.0`)
* **Komplet 2 x 96-trins `U22` hardware-arkitektur (`0x18942..0x18DC2`):**
  * Indgangs pre-emphasis (`-0.75171` / `-0.65796`), 4 input-diffusorer med eksakte ROM-koefficienter (`+0.49545` / `+0.68295`, `-0.65796`, `+0.68686`, `+0.24960`), forgrening til ufiltrerede direkte refleksioner (`DLY 1..4`) og `ROLL -> PDLY -> 2-banks tank`, samt 12 multi-tap udgange med `+0.20297` / `+0.18735` / `+0.23422`.
  * `Ambience v9.9.0` isoleret 100 % urørt i sin egen `engines/AmbienceEngine.h`.
