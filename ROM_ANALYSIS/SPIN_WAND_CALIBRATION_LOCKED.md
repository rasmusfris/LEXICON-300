# SPIN & WAND — LÅST KALIBRERING & 68000 ARKITEKTUR (v12.0.21 — SPOT ON)

**STATUS: LÅST & VERIFICERET PÅ HARDWARE / SHUTTLE DS77U (`v12.0.21`). RØR IKKE VED DISSE KONSTANTER.**

## 1. De Låste 1990 MC68000 `Q8.8` Fastkomma-konstanter (`>> 8`)
* **Master Clock (`kMasterClockHz`):** `29761.0` Hz (`29,761 kHz`, synkroniseret via `mcStep = 29761.0 / hostFs` med 3-polet anti-aliasing @ `13,4 kHz` og 2-polet rekonstruktion).
* **`SPIN` Topfart (`spinHzMult`):** **`0.2734375f`** = **`70 / 256`** (`MULU #70, D0; LSR.L #8, D0` -> **`13,125 Hz`** ved Hall max `SPIN = 48`).
* **`SPIN` Range-kurve (`u = spinVal / 48.0`):**
  * **`(46.0 / 256.0) * u + (210.0 / 256.0) * u^5`** (`46 + 210 = 256` -> `1.000` ved `SPIN = 48`).
  * Kalibreret 1:1 mod Lexicon 300 hardware ved `24` (`~1,52 Hz`), `32` (`~2,99 Hz`) og `48` (`13,125 Hz`).
* **`SPIN` Modulationsdybde (`fixedSpinDepth` / `spinDepth`):** **`0.375f`** = **`96 / 256`** (`3 / 8`, `MULU #96, D0; LSR.L #8, D0`).
* **`SPIN` Bølgeform & Kvadratur (`U22 @ 0x05294E`):**
  * 800-punkts asymmetrisk kvartbølge (`0..127`), udlæst i `0°` og `90°` kvadratur (`phase800` og `phase800 + 200.0`).
  * I `RandomHallEngine.h` koblet som kvadratur-rotovibe på udgangssignalet (`sA = spinGainL - 1.0f`, `sB = spinGainR - 1.0f`).
* **`WAND` Clock, Sekvens, Slew & Skalering (`U22 @ 0x052A18 ^ 0x052A38` & `CPU 0x04A1D2`):**
  * **Fast step-clock:** **`16.0 Hz`** (`62,5 ms` pr. trin, `rndTimer += 16.0 * kInvMasterClock`) på `31 × 32 = 992`-trins XOR-sekvens (`62,0 s` cyklus).
  * **Slew-filter:** 1-polet ROM-slew ved **`1.15 Hz`** (`cWander`).
  * **Udslag & skala:** `wandUs * 0.07 µs` peak-to-peak (`±0.035 µs` ved `29.761 Hz`) × **`wandScale = 1.00f`** (`5 / 2`).
* **`Random Hall` Output-gain (`outGain`):** **`1.25f`** (`5 / 4` = `+3,5 dB` niveaujustering).

## 2. Kildekode-placering (Låst i `v12.0.21`)
* `/Users/rasmus/Desktop/GitHub/ContemPlate300/engines/LexiconModSubroutine.h` (linje 52–82)
* `/Users/rasmus/Desktop/GitHub/ContemPlate300/engines/RandomHallEngine.h` (`HallTankConfig` linje 12–16 & rotovibe linje 169–170)
* **Vigtigt:** `/home/rasmus/lexicon300/tank_config.txt` på Shuttle DS77U (`192.168.1.190`) er slettet, så gamle værdier ikke overskriver `HallTankConfig`.

## 4. Låst Gren & Slutstatus (v12.0.21)
* **Git-gren:** `hall-spin-wand-v12.0.21` (tag: `v12.0.21-locked`).
* **SPIN:** `70/256` topfart (`13,125 Hz` @ `48`), kurve `(46/256)*u + (210/256)*u^5`, dybde `36/256 = 0.140625f`, maskering `1.0f - 0.75f * wandNorm`.
* **WAND:** 2-polet `0.85 Hz` S-kurve integrator + `wandScale = 2.80f` på `del1`, `del2` (`+0.65x`), `ap1` (`+0.45x`) og `ap2` (`-0.45x`).

## 4. Låst Gren & Slutstatus (v12.0.21)
* **Git-gren:** `hall-spin-wand-v12.0.21` (tag: `v12.0.21-locked`).
* **SPIN:** `70/256` topfart (`13,125 Hz` @ `48`), kurve `(46/256)*u + (210/256)*u^5`, dybde `36/256 = 0.140625f`, maskering `1.0f - 0.75f * wandNorm`.
* **WAND:** 2-polet `0.85 Hz` S-kurve integrator + `wandScale = 2.80f` på `del1`, `del2` (`+0.65x`), `ap1` (`+0.45x`) og `ap2` (`-0.45x`).

## 4b. Låst SPIN/WAND Finjustering (v12.0.26-spin-wand-locked)
* **Git-gren:** `hall-rom-spin-dev` | **Tag:** `v12.0.26-spin-wand-locked`
* **Tank-delay SPIN (`spDel`):** `(1024.0f / 256.0f)` (`4.0`) på `del1` kun.
* **Udgangs-SPIN (`sA`/`sB`):** `spinMask = (1.0f - 0.75f * wandNorm) * (88.0f / 256.0f)` (`11 / 32`, `MULU #11; ASR.L #5`).
