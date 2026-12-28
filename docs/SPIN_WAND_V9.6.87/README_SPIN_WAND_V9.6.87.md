# TEKNISK DOKUMENTATION: Lexicon 300 SPIN & WAND Modulations-Subrutine (v9.6.87)

Dato: 24. december 2026
Status: Verificeret 1:1 mod original Lexicon 300 hardware (P101 LARGE HALL over 48 kHz AES/EBU)

Filer i repository:
- /Users/rasmus/Desktop/GitHub/ContemPlate300/engines/LexiconModSubroutine.h
- /Users/rasmus/Desktop/GitHub/ContemPlate300/engines/RandomHallEngine.h
- /Users/rasmus/Desktop/GitHub/ContemPlate300/docs/SPIN_WAND_V9.6.87/LexiconModSubroutine.h
- /Users/rasmus/Desktop/GitHub/ContemPlate300/docs/SPIN_WAND_V9.6.87/README_SPIN_WAND_V9.6.87.md

1. Hardware-Arkitektur (EPROM U22/U23 v1.01 + Lexichip ASIC):
- Master-Clock: 29.761,0 Hz (1 sample = 33,601 us, Nyquist = 14.880,5 Hz).
- Master-Gate (CPU 0x038FDE): SPIN <= 0 fryser baade SPIN-rotation og WAND-delayvandring 100%.
- Gren 1 - SPIN (SUB_038F28 @ 0x038F64..0x039108):
  - 800-punkts kvartboelge-sinus (ROM 0x0005294E, 201 bytes) i 0 / 90 deg kvadratur.
  - Frekvens: f_SPIN = SPIN * 0.106 Hz (P101 SPIN = 38 -> 4.028 Hz).
  - Stereo-rotationsmatrix foer mid/side:
    sA = spinGainL - 1.0, sB = spinGainR - 1.0
    modRawL = rawL * (1 + sA) + rawR * sB
    modRawR = rawR * (1 - sA) - rawL * sB
  - Fast dybde: fixedSpinDepth = 0.58f (modulerer ikke delay-laengder, ingen kamfilter-swirl).
- Gren 2 - WAND (SUB_038F28 @ 0x039158 & SUB_039400 @ 0x039436):
  - 16 Hz XOR mellem ROM 0x00052A18 (mod 31) og 0x00052A38 (mod 32) gennem 1-polet slew-filter ved 1.15 Hz.
  - Eksakt ROM-udsving (CPU 0x04A1D2 #00.07):
    delta_t_pp (us) = wandUs * 0.07
    halfPeakSamples = (wandUs * 1e-6 * 29761.0) * 0.035 * wandScale
    P101 (WAND = 16.200 us, wandScale = 1.00f): +-16.87 samples = 33.75 samples peak-to-peak (1.134 ms).
  - Anvendt med ens fortegn paa del1 og del2 (+modDel og +modDel * 0.85f).

2. Verificerede Standardparametre (HallTankConfig v9.6.87):
- spinHzMult = 0.106f
- spinDepth  = 0.58f
- wandScale  = 1.00f
- midDipDb   = -3.0f
- airShelfDb = 6.5f

3. Algoritmer med aktiv v9.6.87 modulationskerne:
- Random Hall (algo = 1, P101 LARGE HALL)
- Concert Hall (algo = 2)
- Rich Chamber (algo = 3)
- Ambience (algo = 4)
- Split Chamber (algo = 5)
