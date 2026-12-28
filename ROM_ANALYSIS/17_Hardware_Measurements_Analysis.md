# Hardware Measurements Analysis — Physical Lexicon 300 v3.5 (`v9.6.59`)

Målt via 48 kHz / 24-bit WAV dekonvolution, støj-burst og 2 kHz FM-sidebåndsanalyse (`TEST_OUTPUT/01..05`):

1. **Stereo-korrelation (`L/R Corr`):** `0.00` til `+0.01` på alle målte algoritmer (`Random Hall`, `Rich Plate`) — 100 % ortogonal, ukorreleret stereo.
2. **Efterklangstid (`RT60` på `P101 LARGE HALL`, `RTIM = 2.00 s`, `BASS = 1.20x`):** `2.21 s` (static) / `2.34 s` (live) / `2.08 s` ved `SIZE = 15.0 m`.
3. **`SIZE`-skalering (`15.0 m` vs. `37.1 m`):** Tap-afstande skalerer med `0.48x` ved `15.0 m`, og hall-bloom flytter fra `105–120 ms` (`37.1 m`) ind til `60–90 ms` (`15.0 m`).
4. **Rå tank-refleksioner (`04_DIFF_0.wav`, `DIFF = 0%`):** `0.0ms(+)`, `15.3ms(-)`, `24.9ms(+)`, `40.2ms(+)`, `42.0ms(-)`, `86.0ms(+)`, `111.2ms(-)`, `121.7ms(-)`, `129.9ms(+)`, `133.7ms(+)`, `156.2ms(+)`, `165.6ms(+)`.
5. **`P101` diffuserede tidlige refleksioner (`01_P101_STATIC.wav`, `DIFF = 65%`, `SHAP = 120`):** `0.0ms(+)`, `2.2ms(+)`, `5.6ms(-)`, `8.7ms(-)`, `10.8ms(+)`, `14.2ms(-)`, `16.4ms(+)`, `25.1ms(+)`, `29.7ms(+)`, `33.8ms(-)`, `35.3ms(+)`, `39.3ms(-)`, med sekundær opblomstring ("hall bloom") ved `105–120 ms` (`-1.7 dB`).
6. **`SPIN` & `WAND` 2 kHz FM-sidebånd:**
   - `01_P101_STATIC.wav` (`SPIN=0, WAND=0`): `-69.8 dB` (0 modulation).
   - `02_P101_LIVE.wav` (`SPIN=38, WAND=10100u`): `2.25 Hz (-8.6 dB)`, `2.50 Hz (-9.5 dB)`, `1.25 Hz (-11.2 dB)` -> `±62 µs` (`±3.0 samples` @ 48 kHz) ved `1.22 Hz` + 2. harmonisk `2.44 Hz`.
   - `05_P126_PLATE.wav` (`SPIN=14, WAND=1470u`): `0.50 Hz (-2.0 dB)` -> `±126 µs` (`±6.0 samples` @ 48 kHz).
