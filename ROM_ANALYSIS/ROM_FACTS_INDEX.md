# LEXICON 300 — Verificeret ROM-Faktaindeks (Ingen Gen-Udlæsning)

## 1. Hoved-algoritmetabel (`U22_300L_v3.50.bin @ 0x0FB08..0x0FB22`)
* `0x0FB0A` -> `0x00056514` (`Ambience`)
* `0x0FB0E` -> `0x00056DCC` (`Rich Plate`, `algoIdx = 0`)
* `0x0FB12` -> `0x000578E8` (`Rich Split`)
* `0x18942` -> `Random Hall` (333 ord mikrocode)
* `0x1A592` -> `Rich Plate` (333 ord mikrocode)

## 2. Ambience (`U22_300L_v3.50.bin @ 0x15FA0..0x16970` — Låst i `v9.6.50`)
* Blok 1 (7 skarpe taps): `0x15FA0..0x16056` (spænd `972` samp @ `48.000 Hz (U22 ROM-skaleret)`)
* Blok 2 (15-taps parabel-tank): `0x16948..0x16970` (`7` L + `8` R, spænd `2403` samp = `2.47x` Blok 1) + Q1.23 vægte `@ 0x16886..0x168EA`
* 3 parallelle ROM-allpasser: `-0.65793f` (`0x165FA`), `+0.68689f` (`0x165FE`), `-0.75168f` (`0x1683A`), mix `0.87488f` (`0x1660E`) / `0.49988f` (`0x1662A`)

## 3. Rich Plate (`U22_300L_v3.50.bin @ 0x169EE..0x16F64`)
* Input- & tank-RAM-adresser (`0x169FA..0x16A72`): L=`1990, 2020, 2103, 2279, 1911, 1935, 2121, 2196` | R=`2054, 2060, 2159, 2331, 1900, 1910, 2089, 2553`
* Delay-adresser (`0x16B8E..0x16BFE`): `DLY1/2` (`7503/7464/7509` = efter `inDiff`), `DLY3/4` (`8525/8464/8538` = tørt før `inDiff`), `DLY5/6` (`9465` = tørt før `inDiff`)
* Q1.23-koefficienter (`0x16EB6..0x16F62`): `+0.62479f` (`0x16EB6`), `-0.75168f` (`0x16EBA`), `-0.65793f` (`0x16EC2`), `+0.68689f` (`0x16EC6`), `+0.24963f` (`0x16ED2`), `-0.12561f` (`0x16EDA`), `+0.49988f` (`0x16F54` = `-6.02 dB` skala på `DLY1/2` og feedback-sløjfer), `+0.99979f` (`0x16F5E` = `1.0f` på `DLY3..6`)

## 4. Feedback-skalering (`U23_300L_v3.50.bin @ 0x1D55C..0x1D564` & `U22_300L_v3.50.bin @ 0x16F54`)
* `SUB_03D4B6` (`0x1D560`: `PEA 2.W`) + Q1.23 `@ 0x16F54`: gennemgående skaleringsfaktor **`0.49988f`** på delay-feedbacks (`fdb1`, `fdb2`, `fdb5`, `fdb6`, `fbk3`, `fbk4`)

## 5. Fabriks-presets (`U22_M300_v3.00.bin @ 0x14EE4..0x165AA`, 106 bytes pr. blok)
* `P101..P115` (`w0 = 0`): `Random Hall` (`algoIdx = 1`)
* `P116..P125` (`w0 = 1`): `Ambience` (`algoIdx = 4`, låst `v9.6.50`)
* `P126..P133` (`w0 = 2`): `Rich Plate` (`algoIdx = 0`) — `P131 * EKO Plate @ 0x15BBA`: `w[16]=9` (`LVL1=-6.0 dB`), `w[17]=15` (`FDB2=-37%`), `w[18]=10` (`LVL2=-4.0 dB`)
* `P134..P142` (`w0 = 3`): `Stereo Adjust`
* `P143..P150` (`w0 = 4`): `Pitch / Chorus / Flange`
* `P151..P160` (`w0 = 5`): `Dual Delays`

## 6. Komplett Lexichip ASIC Bank-, Opcode- & Koefficient-Reference
* Se `ROM_ANALYSIS/15_Lexichip_ASIC_Opcode_Reference.md` for samtlige 576-byte Bank 0 (`0x00080000`) og Bank 1 (`0x00090000`) blokke (`0x15A38`, `0x15C78`, `0x1652E`, `0x1676E`, `0x16DE6`, `0x17026`, `0x18B6E`).
- `17_Hardware_Measurements_Analysis.md`: Fysiske 48 kHz WAV dekonvolutions- og 2 kHz FM-sidebåndsmålinger fra Lexicon 300 v3.5 (`v9.6.59`).
- `HANDOFF_ASIC_REVERSE_ENGINEERING.md`: Låst arbejdsplan, verificerede ROM/WAV-fakta og 4-faset reverse-engineering-protokol.

## 7. Låst SPIN & WAND Kalibrering (v12.0.21 — Spot On)
* Se `ROM_ANALYSIS/SPIN_WAND_CALIBRATION_LOCKED.md` (`70/256` topfart `13,125 Hz` @ `48`, kurve `(46/256)*u + (210/256)*u^5`, dybde `36/256 = 0.140625f`, `16 Hz` WAND `wandScale = 1.00f`, `outGain = 1.25f`).
