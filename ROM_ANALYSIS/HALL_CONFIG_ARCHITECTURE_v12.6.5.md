# Lexicon 300 Random Hall — `HallTankConfig` & Arkitektur (`v12.6.5`)

Denne dokumentation samler alle strukturelle, matematiske og fysiske opdagelser for `HallTankConfig` og `engines/RandomHallEngine.h` frem til **`v12.6.5`**, med klar skelnen mellem:
- **ROM / HW-verificeret** (`U22`/`U23` EPROM-analyse og 48 kHz / 24-bit WAV-målinger i `ROM_ANALYSIS/17_Hardware_Measurements_Analysis.md`)
- **Empirisk / kalibreret i C++** (matematiske tilpasninger i `RandomHallEngine.h` for at genskabe HW-adfærd uden artifacts)

---

## 1. Oversigt over `HallTankConfig` (`v12.6.5`)

| Felt | Standardværdi (`v12.6.5`) | Rolle & fysisk effekt | Status |
| :--- | :--- | :--- | :--- |
| `spinHzMult` | `0.2734375f` | Multiplikator for `SPIN`-LFO-frekvens | Kalibreret |
| `spinSamples` | `6.5f` | Nominel tap-modulation i samples | Kalibreret |
| `wandScale` | `0.75f` | Skalerer `WAND`-afvigelsen (`31×32` XOR-sekvens) | Kalibreret |
| `sinWanderMix` | `0.65f` | Balance mellem sinus-`SPIN` og `WAND`-drift | Kalibreret |
| `spinDepth` | `0.5625f` (`144/256`) | Modulation-dybde i `tickMasterClock` | Kalibreret |
| `tdcyScale` | `160.0f / 256.0f` | Skalerer `TDCY`-lavpasfiltrets knækfrekvens (`lp1/lp2/lp3`) | Kalibreret |
| `rollScale` | `1.00f` | Skalerer `ROLL`-dæmpning | Kalibreret |
| `roll2PoleMix` | `0.10f` | 2-polet mix-andel i roll-respons | Kalibreret |
| `sprdBase` | `0.95f` | Basis-bredde for Side-energi ved `SPRD = 0` (bevarer L/R-separation uden mono-rum) | Kalibreret / HW-målt |
| `sprdSpan` | `0.65f` | Ekstra Side-udvidelse fra `SPRD = 0` til `100 %` (`0.95f -> 1.60f`) | Kalibreret |
| `bloomGain` | `0.55f` | Vægtning af sen opblomstring ("hall bloom") | Kalibreret |
| `gApC` / `gApB` | `0.50f` | Nominelle allpass-koefficienter (i tanken skaleret med `diffNorm` i `v12.6.4+`) | ROM/HW-inspireret |
| `inDrive` / `outGain` | `1.00f` | Indgangs- og udgangs-gain | Kalibreret |
| `midDipDb` / `airShelfDb` | `0.0f` | Post-EQ / spektral finjustering | Kalibreret |
| `plateSizeBase`..`plateOutGain` | Diverse | Parametre til `Rich Plate`-grenen | Kalibreret |
| `ambSizeQ8`..`ambRollScale` | Diverse | Parametre til `Ambience`-grenen | Kalibreret |

---

## 2. Kritiske Arkitekturfund & Fejlrettelser (`v12.5.x` -> `v12.6.5`)

### 2.1 `DIFF` skal styre både input-diffusorer og tank-allpasser (`v12.6.4`)
- **Fund:** `diffNorm` (`lookupDiff(p.diffP) * (360/256)`) styrede oprindeligt kun de 4 input-allpasser (`inDiff`), mens tankens allpasser (`apC`, `apB`, `apA`) havde fastlåste koefficienter (`0.50f`, `0.50f`, `-0.59f`). Ved lav `DIFF` udjævnede tank-allpasserne stadig transienterne til en glat reverb i stedet for diskrete multitaps.
- **Løsning:** `gTankC = 0.50f * diffNorm`, `gTankB = 0.50f * diffNorm`, `gTankA = -0.59f * diffNorm`. Ved `P101` (`DIFF = 65 %`) bevares den tætte diffusion, mens lav `DIFF` åbner de rå multitaps i tanken.

### 2.2 `lp1` placeret før `dC` for autentisk highend-rolloff (`v12.6.5`)
- **Fund:** Når `SPIN = 0, WAND = 0, SHPE = 0, SPRD = 0, DIFF = 0`, havde HW mærkbart mere highend-rolloff end klonen. Årsagen var, at `sEarly` læste `kTC`-taps direkte fra `dC[b]` *før* `lp1[b]`-lavpasfilteret, så tidlige taps gik uden om `TDCY`-dæmpningen.
- **Løsning:** `apC`-udgangen (`rC - gTankC * vC`) filtreres gennem `lp1[b]` *før* `dC[b].push(...)`, så `kTC`-multitapsene arver `TDCY`-rolloffen.

### 2.3 Fjernelse af L/R-krydsblanding i `mtL`/`mtR` og mono-room ved `SPRD = 0` (`v12.6.5`)
- **Fund:** `mtL` og `mtR` kryds-læste modsatte pre-delay-kanaler (`preDelayR` ind i `mtL`, `preDelayL` ind i `mtR`), og kombineret med lav `sprdBase` skabte det et tydeligt mono-rum i center ved `DIFF = 0, SPRD = 0` — i modstrid med HW-målingerne (`L/R Corr` tæt på `0.00` til `+0.01`).
- **Løsning:** `mtL` læser udelukkende `preDelayL` (forskudte taps), `mtR` læser udelukkende `preDelayR`, og `sprdBase = 0.95f, sprdSpan = 0.65f` fastholder L/R-separationen.

### 2.4 `SHPE`, `gDecay` og stereo-ortogonalitet (`v12.5.6`–`v12.6.4`)
- **Shape (`SHPE`):** Styrer `earlyG = (288.0f - 248.0f * shpeNorm) / 256.0f`, mens `tailG = 272.0f / 256.0f` holder halen stabil.
- **Tap-fordeling til hall bloom:** `dB` (`0.25f` i `sEarly`, `0.75f` i `sTail`) og `dA` (`1.25f` i `sTail`) genskaber den sene opblomstring.
- **Feedback-matrix & DC-blocker:** Ortogonal `Q8`-rotation (`247/256` og `67/256`, `|λ| = 0.99971 < 1.0`), DC-blocker `0.9997f` (~2,3 Hz) for lavfrekvent bund og `gDecay`-eksponent `-3.12f` for naturlig udklingning.

### 2.5 `SPIN` & `WAND` modulationskæde (`v12.5.17`)
- **ROM-grundlag:** `U22`/`U23`-analyse (`kRomCurve` ved `0x05294E`, `31×32` XOR-wander ved `0x052A18 ^ 0x052A38`) samt 2 kHz FM-sidebåndsmålinger i `ROM_ANALYSIS/17_Hardware_Measurements_Analysis.md`.
- **C++-routing:** `+sp` på `kTC`, `-sp` på `kTB` og `kTA`, mens `WAND` modulerer `dB` via 2-polet smoothing (`cWander = 0.75 Hz`) for at undgå kammefilter-swirl.

---

## 3. Verifikation & Næste Skridt
1. Kør blind A/B-lytning over AES mod fysisk Lexicon 300 ved `DIFF = 0` og normal `P101`-indstilling.
2. Sammenlign `L/R Corr`, spektral rolloff ved `SHPE = 0` og tap-tider mod `04_DIFF_0.wav` og `01_P101_STATIC.wav`.
3. Først når de akustiske målinger stemmer, låses eventuelle yderligere `HallTankConfig`-konstanter.
