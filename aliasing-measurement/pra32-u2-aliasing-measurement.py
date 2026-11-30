# PRA32-U2 Aliasing Measurement: renders single notes with "pra32-u2-render-note" (PRA32-U2 Native) and measures the
# inharmonic part (the aliasing) of the output, and prints the tables of README.md
#
#   python3 pra32-u2-aliasing-measurement.py <render> [<render of another version>]
#
# The inharmonic part: the power out of the harmonics (+-8 bins of each, the 4-term Blackman-Harris window, 65536 points,
# 0.73 Hz a bin) and above 20 Hz, against the whole output, in dB, in the bands 0-5 kHz and 12-24 kHz; the worst of the
# notes. The fundamental is found from the spectrum (within +-0.5% of the note), as the tuning may differ a little.
# With another version, its values are shown in parentheses. Needs numpy
import itertools, subprocess, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np

WAVES = [  # name, Osc 1 Wave, Shape, Morph, notes
    ("Saw", 0, 0, 0, [48, 60, 72]),
    ("Pls (Morph 127)", 127, 0, 127, [48, 60, 72]),
    ("Sin", 77, 0, 0, [60, 72, 84, 96]),
]
CUTOFFS = [64, 100, 120]  # about 520 Hz, 4.2 kHz, 13.3 kHz
RESONANCES = [0, 64, 100, 120]
DRIVES = [0, 48, 96, 120]
BANDS = [(0, 5000), (12000, 24000)]

def cutoff_freq(cutoff):
    return (440.0 / 32.0) * 2.0 ** ((cutoff - 1.0) / 12.0)

def measure(job):
    render, wave, shape, morph, note, cutoff, resonance, drive = job
    raw = subprocess.run([render] + [str(v) for v in (wave, shape, morph, note, cutoff, resonance, drive)],
                         capture_output=True, check=True).stdout
    x = np.frombuffer(raw, dtype=np.float32).astype(np.float64)
    n = np.arange(len(x)); t = 2 * np.pi * n / len(x)
    window = 0.35875 - 0.48829 * np.cos(t) + 0.14128 * np.cos(2 * t) - 0.01168 * np.cos(3 * t)
    power = np.abs(np.fft.rfft((x - x.mean()) * window)) ** 2
    df = 48000 / len(x)
    f0_note = 440.0 * 2.0 ** ((note - 69) / 12)
    best = (-1.0, f0_note)
    for f0 in np.linspace(f0_note * 0.995, f0_note * 1.005, 2001):
        k = np.arange(1, int(24000 // f0) + 1)
        s = power[np.round(k * f0 / df).astype(int)].sum()
        if s > best[0]: best = (s, f0)
    # Refined by the peaks of the strong harmonics (interpolated), as the high harmonics need it within a bin
    num = den = 0.0
    for k in range(1, int(24000 // best[1]) + 1):
        c = int(round(k * best[1] / df)); lo = max(1, c - 12); seg = power[lo:c + 13]
        i = lo + int(np.argmax(seg))
        if power[i] < power.sum() * 1e-8 or i + 1 >= len(power): continue
        a, b, g = np.log(power[i - 1] + 1e-300), np.log(power[i]), np.log(power[i + 1] + 1e-300)
        peak = (i + 0.5 * (a - g) / (a - 2 * b + g)) * df
        num += k * peak * power[i]; den += k * k * power[i]
    f0 = num / den if den > 0 else best[1]
    mask = np.ones(len(power), bool); mask[:int(20 / df) + 1] = False
    for k in range(1, int(24000 // f0) + 1):
        c = int(round(k * f0 / df)); mask[max(0, c - 8):c + 9] = False
    f = np.arange(len(power)) * df
    return [10 * np.log10(power[mask & (f >= lo) & (f < hi)].sum() / power.sum() + 1e-30) for lo, hi in BANDS]

def skipped(note, cutoff, resonance):
    # A note far above the cutoff (an octave or more) with a high Resonance leaves the resonance ringing at the cutoff
    # (not the aliasing, and not harmonic): left out
    return resonance >= 120 and 440.0 * 2.0 ** ((note - 69) / 12) >= 1.9 * cutoff_freq(cutoff)

def run(render):
    jobs = [(render, w, s, m, n, c, r, d) for (_, w, s, m, notes) in WAVES
            for n, c, r, d in itertools.product(notes, CUTOFFS, RESONANCES, DRIVES)]
    with ProcessPoolExecutor() as ex:
        results = list(ex.map(measure, jobs, chunksize=4))
    table = {}
    for job, values in zip(jobs, results):
        _, w, s, m, n, c, r, d = job
        if skipped(n, c, r): continue
        name = next(name for (name, w2, s2, m2, _) in WAVES if (w2, s2, m2) == (w, s, m))
        key = (name, c, r, d)
        table[key] = [max(a, b) for a, b in zip(table.get(key, [-999.0] * len(BANDS)), values)]
    return table

def cell(table, other, key, band):
    v = table.get(key)
    if v is None: return "-"
    text = "%.0f" % v[band]
    if other is not None and key in other: text += " (%.0f)" % other[key][band]
    return text

def main():
    table = run(sys.argv[1])
    other = run(sys.argv[2]) if len(sys.argv) > 2 else None
    for band, (lo, hi) in enumerate(BANDS):
        print("\n### %g-%g kHz (dB, the worst of the notes)\n" % (lo / 1000, hi / 1000))
        print("| Wave, Cutoff, Resonance | " + " | ".join("Drive %d" % d for d in DRIVES) + " |")
        print("| :-- | " + " | ".join("--:" for _ in DRIVES) + " |")
        for (name, *_ ) in WAVES:
            for c in CUTOFFS:
                for r in RESONANCES:
                    if all((name, c, r, d) not in table for d in DRIVES): continue
                    print("| %s, %d, %d | " % (name, c, r) + " | ".join(cell(table, other, (name, c, r, d), band) for d in DRIVES) + " |")

if __name__ == "__main__":
    main()
