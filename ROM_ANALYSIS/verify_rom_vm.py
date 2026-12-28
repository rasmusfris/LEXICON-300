import numpy as np

sr = 29761.0
N = int(sr * 3.0)
imp = np.zeros(N); imp.put(0, 1.0)

apC = (215, 338); dC = (285, 428)
apB = (228, 226); dB = (372, 477)
apA = (129, 117); dA = (601, 766)

tA = ((336, 601, 154, 456, 744), (412, 766, 205, 567, 944))
tB = ((65, 372, 833, 218, 616), (77, 477, 784, 255, 614))
tC = ((271, 639, 11, 460, 728), (243, 605, 77, 428, 752))
sA = ((1, -1, 1, -1, 1), (-1, 1, -1, 1, -1))
sB = ((1, -1, 1, -1, 1), (1, -1, 1, 1, -1))
sC = ((-1, 1, 1, -1, 1), (1, -1, -1, 1, 1))

inD = ((45, 74, 156, 241), (39, 61, 169, 259))
inG = (0.625, -0.75, -0.658, 0.687)

def read_frac(buf, p, d):
    i0 = int(d); fr = d - i0
    return (1.0 - fr) * buf.item((p - i0) & 2047) + fr * buf.item((p - i0 - 1) & 2047)

def run_sim(sig, mod_depth=0.0):
    L = len(sig)
    bIn = [[np.zeros(512) for _ in range(4)] for _ in range(2)]
    pIn = [[0]*4 for _ in range(2)]
    bApC, bApB, bApA = [np.zeros(1024), np.zeros(1024)], [np.zeros(1024), np.zeros(1024)], [np.zeros(1024), np.zeros(1024)]
    bA, bB, bC = [np.zeros(2048), np.zeros(2048)], [np.zeros(2048), np.zeros(2048)], [np.zeros(2048), np.zeros(2048)]
    pApC, pApB, pApA = list((0, 0)), list((0, 0)), list((0, 0))
    pA, pB, pC = list((0, 0)), list((0, 0)), list((0, 0))
    lp1, lp2, lp3 = list((0.0, 0.0)), list((0.0, 0.0)), list((0.0, 0.0))
    cfb = list((0.0, 0.0))
    g_had = 0.833 * 0.70710678
    a_d = np.exp(-2*np.pi*7112.0/sr)
    outL, outR = np.zeros(L), np.zeros(L)
    for n in range(L):
        t = n / sr
        m0 = mod_depth * (0.65*np.sin(2*np.pi*1.22*t) + 0.35*np.sin(2*np.pi*2.44*t))
        m1 = mod_depth * (0.65*np.cos(2*np.pi*1.22*t) + 0.35*np.cos(2*np.pi*2.44*t))
        ms = (m0, m1)
        fb0 = g_had * (cfb[0] + cfb[1])
        fb1 = g_had * (cfb[0] - cfb[1])
        fbs = (fb0, fb1)
        for b in range(2):
            x = sig.item(n) * 0.5
            for i in range(4):
                d = inD[b][i]
                r = bIn[b][i].item((pIn[b][i] - d) & 511)
                v = x - inG[i] * 0.72 * r
                bIn[b][i].put(pIn[b][i], v)
                pIn[b][i] = (pIn[b][i] + 1) & 511
                x = r + inG[i] * 0.72 * v
            u = x + fbs[b]
            rC = bApC[b].item((pApC[b] - apC[b]) & 1023)
            vC = u + 0.50 * rC
            bApC[b].put(pApC[b], vC)
            bC[b].put(pC[b], rC - 0.50 * vC)
            yC = read_frac(bC[b], pC[b], dC[b] + ms[b] * 0.45)
            lp1[b] = (1 - a_d) * yC + a_d * lp1[b]
            rB = bApB[b].item((pApB[b] - apB[b]) & 1023)
            vB = lp1[b] + 0.50 * rB
            bApB[b].put(pApB[b], vB)
            bB[b].put(pB[b], rB - 0.50 * vB)
            yB = read_frac(bB[b], pB[b], dB[b] - ms[b] * 0.35)
            lp2[b] = (1 - a_d) * yB + a_d * lp2[b]
            rA = bApA[b].item((pApA[b] - apA[b]) & 1023)
            vA = lp2[b] - 0.59 * rA
            bApA[b].put(pApA[b], vA)
            bA[b].put(pA[b], rA + 0.59 * vA)
            yA = read_frac(bA[b], pA[b], dA[b] + ms[b] * 0.25)
            lp3[b] = (1 - a_d) * yA + a_d * lp3[b]
            cfb[b] = lp3[b]
            s = 0.0
            for k in range(5):
                s += sA[b][k] * read_frac(bA[b], pA[b], tA[b][k] + ms[b])
                s += sB[b][k] * read_frac(bB[b], pB[b], tB[b][k] - ms[b])
                s += sC[b][k] * read_frac(bC[b], pC[b], tC[b][k] + ms[b])
            if b == 0: outL.put(n, s * 0.25)
            else: outR.put(n, s * 0.25)
            pApC[b] = (pApC[b] + 1) & 1023; pApB[b] = (pApB[b] + 1) & 1023; pApA[b] = (pApA[b] + 1) & 1023
            pA[b] = (pA[b] + 1) & 2047; pB[b] = (pB[b] + 1) & 2047; pC[b] = (pC[b] + 1) & 2047
    return outL, outR

outL, outR = run_sim(imp, mod_depth=0.0)
e = np.cumsum(outL[::-1]**2)[::-1]
edb = 10*np.log10(np.maximum(e / e.item(0), 1e-12))
rt60 = 2.0 * ((np.argmax(edb < -35) - np.argmax(edb < -5)) / sr)
corr = np.corrcoef(outL[:int(sr)], outR[:int(sr)]).item(1)
print(f"Static Impulse: RT60={rt60:.2f}s (Facit: 2.21s) | L/R Corr={corr:+.2f} (Facit: +0.01)")

t4 = np.arange(int(sr*4.0)) / sr
sine2k = np.sin(2*np.pi*2000.0*t4)
sL, sR = run_sim(sine2k, mod_depth=4.2)
seg = sL[int(sr*1.0):]
env = np.abs(seg)
spec = 20*np.log10(np.abs(np.fft.rfft(env * np.hanning(len(env)))) + 1e-12)
freqs = np.fft.rfftfreq(len(env), 1.0/sr)
pk0 = spec.item(0)
for f in (1.22, 2.44):
    idx = np.argmin(np.abs(freqs - f))
    print(f"  2kHz sideband @ {f:.2f} Hz: {spec.item(idx)-pk0:+.1f} dB (Facit 02_P101_LIVE: -11.2 / -8.6 dB)")
