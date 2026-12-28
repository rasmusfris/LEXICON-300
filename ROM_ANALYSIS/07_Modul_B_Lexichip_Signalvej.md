# MODUL B: Lexichip Signalvej & Arkitektur-kortlægning (U22)
===========================================================

## 1. Strukturel oversigt over de 3 algoritme-blokke i U22
### Random Hall (P101..P115) @ CPU 0x58942 (U22+0x18942, 333 ord)
  - Serial-In læsninger (reg 0x18):          6
  - Input-diffusor MAC-trin (reg 0x20/0x21): 19 (0x20=19, 0x21=0)
  - Direkte tap-akkumuleringer (7337 7F00):  10
  - Serial-Out frame-synk (7F19/7F1A):       1
  - Start-sekvens (0..15):                   ['0x6039', '0x7b18', '0x303b', '0x7f01', '0x6320', '0x7837', '0x6b00', '0x7021', '0x7f37', '0x6720', '0x7b00', '0x6037', '0x7b1a', '0x6520', '0x7b00', '0x6b37']
  - Slut-sekvens  (-16..):                   ['0x7f00', '0x7f00', '0x6000', '0x7b20', '0x6720', '0x7b00', '0x6000', '0x7b20', '0x6720', '0x7b00', '0x6000', '0x7920', '0x7337', '0x7f00', '0x7f00', '0x7f00']

### Ambience    (P116..P125) @ CPU 0x59A00 (U22+0x19A00, 96 ord)
  - Serial-In læsninger (reg 0x18):          1
  - Input-diffusor MAC-trin (reg 0x20/0x21): 5 (0x20=1, 0x21=4)
  - Direkte tap-akkumuleringer (7337 7F00):  7
  - Serial-Out frame-synk (7F19/7F1A):       4
  - Start-sekvens (0..15):                   ['0x6037', '0x7b18', '0x3037', '0x7f01', '0x6321', '0x7b01', '0x6021', '0x7b37', '0x6721', '0x7b01', '0x7037', '0x7f37', '0x6721', '0x7b01', '0x6b37', '0x7f00']
  - Slut-sekvens  (-16..):                   ['0x7337', '0x7f00', '0x6b37', '0x7f37', '0x6f20', '0x7f20', '0x7f37', '0x7f37', '0x7f37', '0x7f37', '0x7f37', '0x7f37', '0x7f37', '0x7f37', '0x7f37', '0x7f19']

### Rich Plate  (P126..P133) @ CPU 0x5A592 (U22+0x1A592, 333 ord)
  - Serial-In læsninger (reg 0x18):          4
  - Input-diffusor MAC-trin (reg 0x20/0x21): 18 (0x20=16, 0x21=2)
  - Direkte tap-akkumuleringer (7337 7F00):  4
  - Serial-Out frame-synk (7F19/7F1A):       1
  - Start-sekvens (0..15):                   ['0x6039', '0x7b18', '0x303b', '0x7f00', '0x6320', '0x7d01', '0x6337', '0x7837', '0x6321', '0x7b00', '0x7037', '0x7f37', '0x6720', '0x7b00', '0x6037', '0x7b37']
  - Slut-sekvens  (-16..):                   ['0x6020', '0x7b37', '0x6720', '0x7b00', '0x6000', '0x7920', '0x7337', '0x7f00', '0x7f00', '0x6037', '0x7f37', '0x6720', '0x7b37', '0x6f37', '0x7f20', '0x7f00']

## 2. Samlet C++ DSP-specifikation (udledt af Modul A + Modul B)
1. **Random Hall (P101..P115):** 4 input-diffusorer + figur-8 feedback-tank + U22 DIFF/SHPE/SPRD-kurver + ROLL på tankudgang (direkte DLY1..4 ekkotaps uden om ROLL) + 2-polet S-kurve random-walk (0.35..1.35 Hz).
2. **Ambience (P116..P125):** Kompakt 96-ords topologi: 2 input-diffusorer + 4 center-vægtede refleksions-taps skaleret efter PDLY/DDLY/SIZE + krydskoblet tank med DIFF+RTIM-skaleret bloom og 0.36x TDCY treble-dæmpning.
3. **Rich Plate (P126..P133):** 4 input-diffusorer + Dattorro/Griesinger 2-grenet pladetank + direkte DLY3..6 slapbacks + 2-polet S-kurve random-walk (0.48..1.32 Hz).