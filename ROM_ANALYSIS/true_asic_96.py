import struct, numpy as np

u22 = open("/Users/rasmus/Desktop/GitHub/ContemPlate300/EPROM_bins/Version 3.x/U22_M300_v3.00.bin", "rb").read()

def load_bank(off):
    ins = struct.unpack(">96H", u22[off:off+192])
    cof = struct.unpack(">96H", u22[off+192:off+384])
    adr = struct.unpack(">96H", u22[off+384:off+576])
    prog = []
    for n in range(96):
        c_bs = ((cof[n]&0xFF)<<8)|(cof[n]>>8)
        c_inv = c_bs ^ 0xFFFF
        if c_inv & 0x8000: c_inv -= 0x10000
        a_bs = ((adr[n]&0xFF)<<8)|(adr[n]>>8)
        prog.append((ins[n], c_inv / 32768.0, a_bs))
    return prog

b0, b1 = load_bank(0x18942), load_bank(0x18B82)
progs = (b0, b1)

def run_asic_vm(n_samples=90000):
    reg_scale = np.ones(16, dtype=np.float64)
    for r in (0, 3, 5, 8, 9, 12):
        reg_scale[r] = 4.0
    reg_scale[11] = 32.0
    reg_scale[13] = 16.0
    reg_scale[15] = 16.0
    reg_scale[7]  = 1.0

    dram = np.zeros((2, 65536), dtype=np.float64)
    regs = np.zeros((2, 16), dtype=np.float64)
    crossA = list((0.0, 0.0))
    crossB = list((0.0, 0.0))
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
                        if b == 0: outL.put(n, acc)
                        else: outR.put(n, acc)

                off_p = 1 if prt == 0x01 else 0
                pipe[step + 3] = dram[b, (ptr + a + off_p) & 0xFFFF]

                if prt == 0x18: src = adc
                elif prt == 0x19:
                    src = regs[b, reg]
                    val = acc + (k * reg_scale[reg]) * src
                    if b == 0: outL.put(n, val)
                    else: outR.put(n, val)
                elif prt == 0x1A: src = crossA[1 - b]
                elif prt == 0x1B: src = crossB[1 - b]
                elif prt == 0x17 and we == 0: src = regs[b, reg]
                else: src = pipe[step]

                prod = (k * reg_scale[reg]) * src
                if alu == 0x6: acc = prod
                elif alu == 0x7: acc += prod
        ptr = (ptr + 1) & 0xFFFF
    return outL, outR

if __name__ == "__main__":
    L, R = run_asic_vm(90000)
    for name, sig in [("Left (Bank 0)", L), ("Right (Bank 1)", R)]:
        tail = sig[3000:]
        e = np.cumsum(tail[::-1]**2)[::-1]
        edb = 10*np.log10(np.maximum(e / max(e.item(0), 1e-30), 1e-12))
        rt60 = 2.0 * ((np.argmax(edb < -35) - np.argmax(edb < -5)) / 29761.0)
        print(f"{name:15s}: tail_pk={np.max(np.abs(tail)):.4e} | RT60={rt60:.2f}s (Facit: 2.21s)")
    corr = np.corrcoef(L[3000:60000], R[3000:60000]).item(1)
    print(f"Stereo L/R Corr (separate L/R DRAM banks): {corr:+.4f} (Facit: +0.01)")
