import struct, warnings
import numpy as np

warnings.filterwarnings("ignore", category=RuntimeWarning)

u22 = open("/Users/rasmus/Desktop/GitHub/ContemPlate300/EPROM_bins/Version 3.x/U22_M300_v3.00.bin", "rb").read()

# Find alle 96-trins programblokke i U22 (starter altid med 0x6039 eller 0x6037)
print("=== Scanner U22 efter 96-trins mikrocode-blokke ===")
found_offsets = []
for off in range(0x18000, 0x1C000, 2):
    w0, w1 = struct.unpack(">2H", u22[off:off+4])
    if w0 in (0x6039, 0x6037) and w1 == 0x7B18:
        found_offsets.append(off)
        print(f"  Fundet mikrocode-bank ved 0x{off:05X} (w0={w0:04X}, w1={w1:04X})")

ALGOS = [
    ("Random Hall", 0x18942, 0x18B82, 2.21),
    ("Ambience",    0x19A00, 0x19C40, 1.20),
    ("Rich Plate",  0x1A592, 0x1A7D2, 1.70),
]

def load_bank(off):
    ins = struct.unpack(">96H", u22[off:off+192])
    cof = struct.unpack(">96H", u22[off+192:off+384])
    adr = struct.unpack(">96H", u22[off+384:off+576])
    prog = []
    for n in range(96):
        c_bs = ((cof[n] & 0xFF) << 8) | (cof[n] >> 8)
        c_inv = c_bs ^ 0xFFFF
        if c_inv & 0x8000:
            c_inv -= 0x10000
        a_bs = ((adr[n] & 0xFF) << 8) | (adr[n] >> 8)
        prog.append((ins[n], c_inv / 32768.0, a_bs))
    return prog

def run_algo_vm(b0, b1, s035=4.0, s11=32.0, s13_15=16.0, n_samples=60000):
    reg_scale = np.ones(16, dtype=np.float64)
    for r in (0, 3, 5, 8, 9, 12):
        reg_scale[r] = s035
    reg_scale[11] = s11
    reg_scale[13] = s13_15
    reg_scale[15] = s13_15
    reg_scale[7]  = 1.0

    progs = (b0, b1)
    dram = np.zeros((2, 65536), dtype=np.float64)
    regs = np.zeros((2, 16), dtype=np.float64)
    crossA = [0.0, 0.0]
    crossB = [0.0, 0.0]
    outL = np.zeros(n_samples)
    outR = np.zeros(n_samples)
    ptr = 0

    for n in range(n_samples):
        adc = 0.5 if n == 0 else 0.0
        for b in range(2):
            acc = 0.0
            pipe = np.zeros(100, dtype=np.float64)
            for step, (op, k, a) in enumerate(progs[b]):
                alu = (op >> 12) & 0xF
                reg = (op >> 8) & 0xF
                we  = (op >> 5) & 1
                prt = op & 0x1F

                if we:
                    if prt in (0, 1): dram[b, (ptr + a) & 0xFFFF] = acc
                    elif prt == 0x17: regs[b, reg] = acc
                    elif prt == 0x1A: crossA[b] = acc
                    elif prt == 0x1B: crossB[b] = acc
                    elif prt == 0x19:
                        if b == 0: outL[n] = acc
                        else: outR[n] = acc

                off_p = 1 if prt == 0x01 else 0
                pipe[step + 3] = dram[b, (ptr + a + off_p) & 0xFFFF]

                if prt == 0x18: src = adc
                elif prt == 0x19:
                    src = regs[b, reg]
                    val = acc + (k * reg_scale[reg]) * src
                    if b == 0: outL[n] = val
                    else: outR[n] = val
                elif prt == 0x1A: src = crossA[1 - b]
                elif prt == 0x1B: src = crossB[1 - b]
                elif prt == 0x17 and we == 0: src = regs[b, reg]
                else: src = pipe[step]

                prod = (k * reg_scale[reg]) * src
                if alu == 0x6: acc = prod
                elif alu == 0x7: acc += prod

            if not np.isfinite(acc) or abs(acc) > 1e4:
                return None, None
        ptr = (ptr + 1) & 0xFFFF
    return outL, outR

print("\n=== Auto-Kalibrering af R035 / R11 / R13-15 pr. Algoritme ===")
for name, off0, off1, ref_rt in ALGOS:
    b0, b1 = load_bank(off0), load_bank(off1)
    best = None
    for s035 in (1.0, 2.0, 4.0):
        for s11 in (4.0, 8.0, 16.0, 32.0):
            for s13_15 in (1.0, 2.0, 4.0, 8.0, 16.0, 20.0):
                L, R = run_algo_vm(b0, b1, s035=s035, s11=s11, s13_15=s13_15, n_samples=60000)
                if L is None:
                    continue
                pk = float(np.max(np.abs(L)))
                if pk < 1e-5 or pk > 5.0:
                    continue
                tail = L[3000:]
                e = np.cumsum(tail[::-1]**2)[::-1]
                if e[0] <= 1e-24:
                    continue
                edb = 10.0 * np.log10(np.maximum(e / e[0], 1e-12))
                i5, i35 = int(np.argmax(edb < -5.0)), int(np.argmax(edb < -35.0))
                rt60 = 2.0 * ((i35 - i5) / 29761.0) if i35 > i5 else -1.0
                if 0.25 <= rt60 <= 5.0:
                    corr = float(np.corrcoef(L[3000:40000], R[3000:40000])[0, 1]) if np.std(L[3000:40000]) > 1e-12 and np.std(R[3000:40000]) > 1e-12 else 0.0
                    err = abs(rt60 - ref_rt) + abs(corr) * 0.5
                    if best is None or err < best[0]:
                        best = (err, s035, s11, s13_15, pk, rt60, corr)
    if best:
        _, s035, s11, s13_15, pk, rt60, corr = best
        print(f"  {name:12s} | R035={s035:3.0f}x R11={s11:4.0f}x R13/15={s13_15:4.0f}x | Pk={pk:.3e} | RT60={rt60:.2f}s (ref ~{ref_rt:.2f}s) | Corr={corr:+.3f} -> PASS")
    else:
        print(f"  {name:12s} -> Ingen stabil kombination i (1..32x) — inspicer opcodes for {name}")
