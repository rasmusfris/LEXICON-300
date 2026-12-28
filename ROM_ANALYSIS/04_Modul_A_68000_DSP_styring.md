# MODUL A (OPDATERET): Memory Map, 68000 Hardware-I/O & Display/Koefficient-tabeller
===================================================================================

## 1. Bekræftet Memory Map & Boot-sekvens
  U23 EPROM (128 KB): CPU 0x00020000 .. 0x0003FFFF (Reset PC = 0x00020008)
  U22 EPROM (128 KB): CPU 0x00040000 .. 0x0005FFFF
  Boot-instruktioner @ 0x00020008: ['0x46fc', '0x2700', '0x2e7c', '0x0', '0x8000', '0x6000', '0x2b1a', '0x60fe', '0x48e7', '0xc0c0', '0x6100', '0x39e', '0x4cdf', '0x303', '0x4e73', '0x40c0']

## 2. 68000 Hardware / Lexichip I/O-registre (hyppigste skrivninger i U23)
  0x000F2008 :  11 skrivninger
  0x000F2010 :   2 skrivninger
  0x000F2018 :   1 skrivninger

## 3. Mest kaldte 68000-subrutiner i U23 (JSR abs.l)
  0x00022E52 : 130 kald
  0x0002D9D0 : 100 kald
  0x0002C15C :  89 kald
  0x00021E50 :  73 kald
  0x0002DBD8 :  72 kald
  0x00021E2E :  54 kald
  0x0002D2B0 :  53 kald
  0x0002002E :  36 kald
  0x00025038 :  35 kald
  0x00022BB6 :  34 kald
  0x00024FE4 :  34 kald
  0x00024D5A :  33 kald
  0x0002EAD2 :  32 kald
  0x0003365C :  32 kald
  0x00020026 :  30 kald
  0x00025234 :  29 kald
  0x0002CF08 :  29 kald
  0x00022546 :  28 kald
  0x00022C7A :  26 kald
  0x0003B3BA :  26 kald
  0x00027808 :  25 kald
  0x00033562 :  24 kald
  0x00022E70 :  23 kald
  0x00029B24 :  22 kald
  0x0003051A :  21 kald

## 4. Fundne Hz / kHz / ms / sec tabeller i ROM (antal: 124)
  U23 0x3B942: '9&&Hz'
  U22 0x4D7CC: 'params'
  U22 0x4D7E0: 'params'
  U22 0x4DF52: 'cq: ms'
  U22 0x4DF64: 'cq: ms'
  U22 0x4DF76: 'cq: ms'
  U22 0x4DF88: 'cq: ms'
  U22 0x4DF9A: 'cq: ms'
  U22 0x4DFAC: 'cq: ms'
  U22 0x4DFBE: 'cq: ms'
  U22 0x4DFD0: 'cq: ms'
  U22 0x4DFE2: 'cq: ms'
  U22 0x4DFF4: 'cq: ms'
  U22 0x4E006: 'cq: ms'
  U22 0x4E018: 'cq: ms'
  U22 0x4E02A: 'cq: ms'
  U22 0x4E03C: 'cq: ms'
  U22 0x4E04E: 'cq: ms'
  U22 0x4E060: 'cq: ms'
  U22 0x4E072: 'cq: ms'
  U22 0x4E084: 'cq: ms'
  U22 0x4E096: 'cq: ms'
  U22 0x4E0A8: 'cq: ms'
  U22 0x4E0BA: 'cq: ms'
  U22 0x4E0CC: 'cq: ms'
  U22 0x4E0DE: 'cq: ms'
  U22 0x4E0F0: 'cq: ms'
  U22 0x4E102: 'cq: ms'
  U22 0x4E114: 'cq: ms'
  U22 0x4E126: 'cq: ms'
  U22 0x4E138: 'cq: ms'
  U22 0x4E14A: 'cq: ms'
  U22 0x4E15C: 'cq: ms'
  U22 0x4E16E: 'cq: ms'
  U22 0x4E180: 'cq: ms'
  U22 0x4E192: 'cq: ms'
  U22 0x4E1A4: 'cq: ms'
  U22 0x4E1B6: 'cq: ms'
  U22 0x4E1C8: 'cq: ms'
  U22 0x4E1DA: 'cq: ms'
  U22 0x4E1EC: 'cq: ms'
  U22 0x4E1FE: 'cq: ms'
  U22 0x4E210: 'cq: ms'
  U22 0x4E222: 'cq: ms'
  U22 0x4E234: 'cq: ms'