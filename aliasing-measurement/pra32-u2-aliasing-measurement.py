# PRA32-U2 Aliasing Measurement: renders single notes with "pra32-u2-render-note" (PRA32-U2 Native) and measures the
# inharmonic part (the aliasing) of the output, and prints the tables of README.md
#
#   python3 pra32-u2-aliasing-measurement.py [--lite <render of the Lite versions>] <render> [<render of another version>]
#
# The inharmonic part: the power out of the harmonics (+-8 bins of each, the 4-term Blackman-Harris window, 65536 points,
# 0.73 Hz a bin) and above 20 Hz, in the bands 0-5 kHz and 12-24 kHz, against the whole output (dB), and as it is (dBFS,
# 0 dBFS a full-scale sine); the worst of the notes for each. The fundamental is found from the spectrum (within +-0.5% of
# the note, refined by the peaks of the harmonics), as the tuning may differ a little. With another version, its values
# against the whole output are shown in parentheses. Needs numpy
import itertools, subprocess, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np

SAW = ("Saw", 0, 0, 0, [48, 60, 72])
PLS = ("Pls (Morph 127)", 127, 0, 127, [48, 60, 72])
SIN = ("Sin", 77, 0, 0, [60, 72, 84, 96])
DRIVES = [0, 48, 96, 120]
BANDS = [(0, 5000), (12000, 24000)]
DRY = -1

# Sections: title, waves, Filter Modes, Cutoffs, Resonances, Filter Drives (columns), Distortion Drives (columns, if any)
# The Osc alone (Filter Cutoff 127, Resonance 0, Drive 0), a column a note: name, Osc 1 Wave, Shape, Morph
# (the Multi Saw, detuned, and Sin with its modulation, the FM, are left out: not harmonic, as they are meant)
OSC_WAVES = [
    ("Saw", 0, 0, 0),
    ("Sqr", 26, 0, 0),
    ("Sqr (Sync Square, ratio 2.0, Morph 127)", 26, 64, 127),
    ("Sqr (Sync Square, ratio 2.8, Morph 127)", 26, 80, 127),
    ("Sqr (Sync Square, ratio 8.0, Morph 127)", 26, 127, 127),
    ("Pls (Shape 64: Pulse 50%, Morph 0)", 127, 64, 0),
    ("Pls (Shape 8: Pulse 6%, Morph 0)", 127, 8, 0),
    ("Pls (Morph 127)", 127, 0, 127),
    ("Sin", 77, 0, 0),
    ("Tri", 51, 0, 0),
    ("Tri (Fold Gain x4.5, Morph 127)", 51, 56, 127),
    ("Tri (Fold Gain x5, Morph 127)", 51, 64, 127),
    ("Tri (Fold Gain x8.5, Morph 127)", 51, 120, 127),
    ("Tri (Fold Gain x9, Morph 127)", 51, 127, 127),
] + [("WT %d (Position 64)" % i, 102, 64, m) for i, m in enumerate([0, 26, 51, 77, 102, 127])]
OSC_NOTES = [48, 60, 72, 84, 96]
NOTE_NAMES = {48: "C3", 60: "C4", 72: "C5", 84: "C6", 96: "C7"}

SECTIONS = [
    ("Filter Mode LP", [SAW, PLS, SIN], [("LP", 0)], [16, 64, 100, 120, 127], [0, 120], DRIVES, None),
    ("Filter Mode HP and BP", [SAW], [("HP", 64), ("BP", 96)], [100, 127], [0, 120], DRIVES, None),
    ("Distortion (FX Routing Dst; Filter Mode LP, Drive 0)", [SAW, SIN], [("LP", 0)], [127, 100], [0, 120], [0],
     [0, 48, 96, 120, 127]),
]

def cutoff_freq(cutoff):
    return (440.0 / 32.0) * 2.0 ** ((cutoff - 1.0) / 12.0)

def note_freq(note):
    return 440.0 * 2.0 ** ((note - 69) / 12)

def measure(job):
    render, wave, shape, morph, note, cutoff, resonance, drive, mode, distortion = job[:10]
    noise_sub = job[10] if len(job) > 10 else 64  # Mixer Noise/Sub Osc: 64 none, above it the Sub Osc (an octave down)
    raw = subprocess.run([render] + [str(v) for v in (wave, shape, morph, note, cutoff, resonance, drive, mode, distortion, noise_sub)],
                         capture_output=True, check=True).stdout
    x = np.frombuffer(raw, dtype=np.float32).astype(np.float64)
    n = np.arange(len(x)); t = 2 * np.pi * n / len(x)
    window = 0.35875 - 0.48829 * np.cos(t) + 0.14128 * np.cos(2 * t) - 0.01168 * np.cos(3 * t)
    power = np.abs(np.fft.rfft((x - x.mean()) * window)) ** 2
    df = 48000 / len(x)
    f0_note = note_freq(note - 12) if noise_sub > 64 else note_freq(note)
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
    # 0 dBFS: a full-scale sine (its mean square 0.5)
    level = 10 * np.log10(np.mean((x - x.mean()) ** 2) / 0.5 + 1e-30)
    result = []
    for lo, hi in BANDS:
        relative = 10 * np.log10(power[mask & (f >= lo) & (f < hi)].sum() / power.sum() + 1e-30)
        result.append((relative, relative + level))
    return result

# The self-oscillation (Resonance 124 and 127) at the Cutoffs, with no input to speak of (Sin at note 0, 8.2 Hz, Key Track 0),
# at Drive 0 (a Drive would bring the input up to beat with it): the inharmonic part against the self-oscillation, out of its
# harmonics (+-24 bins, as the input beats with it) and above 50 Hz
SELF_OSC_CUTOFFS = [96, 104, 108, 111, 113, 116, 120, 124, 127]
SELF_OSC_RESONANCES = [124, 127]
SELF_OSC_DRIVES = [0]

def measure_self_osc(job):
    render, wave, shape, morph, note, cutoff, resonance, drive, mode, distortion = job
    raw = subprocess.run([render] + [str(v) for v in (wave, shape, morph, note, cutoff, resonance, drive, mode, distortion)],
                         capture_output=True, check=True).stdout
    x = np.frombuffer(raw, dtype=np.float32).astype(np.float64)
    n = np.arange(len(x)); t = 2 * np.pi * n / len(x)
    window = 0.35875 - 0.48829 * np.cos(t) + 0.14128 * np.cos(2 * t) - 0.01168 * np.cos(3 * t)
    power = np.abs(np.fft.rfft((x - x.mean()) * window)) ** 2
    df = 48000 / len(x)
    f = np.arange(len(power)) * df
    power[f < 50] = 0.0
    i = int(np.argmax(power))
    a, b, g = np.log(power[i - 1] + 1e-300), np.log(power[i]), np.log(power[i + 1] + 1e-300)
    fs = (i + 0.5 * (a - g) / (a - 2 * b + g)) * df
    mask = f >= 50
    for k in range(1, int(24000 // fs) + 1):
        c = int(round(k * fs / df)); mask[max(0, c - 24):c + 25] = False
    level = 10 * np.log10(power.sum() / (np.sum(window ** 2) * len(x) * 0.5) + 1e-30)
    result = []
    for lo, hi in BANDS:
        relative = 10 * np.log10(power[mask & (f >= lo) & (f < hi)].sum() / power.sum() + 1e-30)
        result.append((relative, relative + level))
    return result

# Loud notes with a high Resonance near their harmonics, into the output clip of the Filter (Drive 0), against the Lite versions
# (PRA32_U2_DISABLE_FILTER_DRIVE: the hard clip on the output), a column each: name, Osc 1 Wave, Shape, Morph, Mixer Noise/Sub Osc
LOUD_WAVES = [("Saw", 0, 0, 0, 64), ("Pls (Morph 127)", 127, 0, 127, 64), ("Pls (Morph 127) and Sub Osc 100%", 127, 0, 127, 127)]
LOUD_NOTES = [24, 36, 48, 60]
LOUD_CUTOFFS = [64, 76, 88, 100]
LOUD_RESONANCES = [100, 116, 120]

def measure_any(job):
    return measure_self_osc(job[1]) if job[0] else measure(job[1])

def skipped(note, cutoff, resonance):
    # A note far above the cutoff (about an octave or more) with a high Resonance leaves the resonance ringing at the cutoff
    # (not the aliasing, and not harmonic): left out
    return resonance >= 120 and note_freq(note) >= 1.9 * cutoff_freq(cutoff)

def jobs_of(render, section):
    _, waves, modes, cutoffs, resonances, drives, distortions = section
    for (name, w, s, m, notes) in waves:
        for (mode_name, mode), c, r, d, x, n in itertools.product(modes, cutoffs, resonances, drives, distortions or [DRY], notes):
            if not skipped(n, c, r):
                yield (name, mode_name, c, r, d, x), (render, w, s, m, n, c, r, d, mode, x)

def run(render):
    keyed = [kj for section in SECTIONS for kj in jobs_of(render, section)]
    keyed = [(key, (False, job)) for key, job in keyed]
    keyed += [(("Osc", name, n), (False, (render, w, s, m, n, 127, 0, 0, 0, DRY))) for (name, w, s, m) in OSC_WAVES for n in OSC_NOTES]
    keyed += [(("Self-osc", c, r, d), (True, (render, 77, 0, 0, 0, c, r, d, 0, DRY)))
              for c, r, d in itertools.product(SELF_OSC_CUTOFFS, SELF_OSC_RESONANCES, SELF_OSC_DRIVES)]
    with ProcessPoolExecutor() as ex:
        results = list(ex.map(measure_any, [job for _, job in keyed], chunksize=4))
    table = {}
    for (key, _), values in zip(keyed, results):
        worst = table.get(key, [(-999.0, -999.0)] * len(BANDS))
        table[key] = [(max(a[0], b[0]), max(a[1], b[1])) for a, b in zip(worst, values)]
    return table

def cell(table, other, key, band):
    if key not in table: return "-"
    relative, absolute = table[key][band]
    text = "%.0f / %.0f" % (relative, absolute)
    if other is not None and key in other: text += " (%.0f)" % other[key][band][0]
    return text

def run_loud(render):
    keyed = [((name, c, r), (False, (render, w, s, m, n, c, r, 0, 0, DRY, sub)))
             for (name, w, s, m, sub), c, r, n in itertools.product(LOUD_WAVES, LOUD_CUTOFFS, LOUD_RESONANCES, LOUD_NOTES)
             if not skipped(n, c, r)]
    with ProcessPoolExecutor() as ex:
        results = list(ex.map(measure_any, [job for _, job in keyed], chunksize=4))
    table = {}
    for (key, _), values in zip(keyed, results):
        worst = table.get(key, [(-999.0, -999.0)] * len(BANDS))
        table[key] = [(max(a[0], b[0]), max(a[1], b[1])) for a, b in zip(worst, values)]
    return table

def main():
    args = sys.argv[1:]
    lite = None
    if "--lite" in args:
        i = args.index("--lite"); lite = args[i + 1]; del args[i:i + 2]
    table = run(args[0])
    other = run(args[1]) if len(args) > 1 else None
    if lite is not None:
        loud, loud_other, loud_lite = run_loud(args[0]), (run_loud(args[1]) if len(args) > 1 else None), run_loud(lite)
        for band, (lo, hi) in enumerate(BANDS):
            print("\n### Loud notes into the output clip of the Filter (Filter Mode LP, Drive 0; C1 to C4), %g-%g kHz\n" % (lo / 1000, hi / 1000))
            print("| Wave, Cutoff, Resonance | This version | The Lite versions |")
            print("| :-- | --: | --: |")
            for (name, *_), c, r in itertools.product(LOUD_WAVES, LOUD_CUTOFFS, LOUD_RESONANCES):
                print("| %s, %d, %d | %s | %s |" % (name, c, r, cell(loud, loud_other, (name, c, r), band), cell(loud_lite, None, (name, c, r), band)))
    for band, (lo, hi) in enumerate(BANDS):
        print("\n### Osc 1 alone (Filter Mode LP, Cutoff 127, Resonance 0, Drive 0), %g-%g kHz\n" % (lo / 1000, hi / 1000))
        print("| Wave | " + " | ".join(NOTE_NAMES[n] for n in OSC_NOTES) + " |")
        print("| :-- | " + " | ".join("--:" for _ in OSC_NOTES) + " |")
        for (name, *_) in OSC_WAVES:
            print("| %s | " % name + " | ".join(cell(table, other, ("Osc", name, n), band) for n in OSC_NOTES) + " |")
    for band, (lo, hi) in enumerate(BANDS):
        print("\n### The self-oscillation (Filter Mode LP, no input to speak of, Drive 0), %g-%g kHz\n" % (lo / 1000, hi / 1000))
        print("| Cutoff | " + " | ".join("Resonance %d" % r for r in SELF_OSC_RESONANCES) + " |")
        print("| :-- | " + " | ".join("--:" for _ in SELF_OSC_RESONANCES) + " |")
        for c in SELF_OSC_CUTOFFS:
            print("| %d | " % c + " | ".join(cell(table, other, ("Self-osc", c, r, 0), band) for r in SELF_OSC_RESONANCES) + " |")
    for section in SECTIONS:
        title, waves, modes, cutoffs, resonances, drives, distortions = section
        for band, (lo, hi) in enumerate(BANDS):
            print("\n### %s, %g-%g kHz\n" % (title, lo / 1000, hi / 1000))
            if distortions:
                print("| Wave, Cutoff, Resonance | " + " | ".join("Distortion %d" % x for x in distortions) + " |")
                print("| :-- | " + " | ".join("--:" for _ in distortions) + " |")
                for (name, *_), c, r in itertools.product(waves, cutoffs, resonances):
                    keys = [(name, "LP", c, r, drives[0], x) for x in distortions]
                    if all(k not in table for k in keys): continue
                    print("| %s, %d, %d | " % (name, c, r) + " | ".join(cell(table, other, k, band) for k in keys) + " |")
                continue
            print("| Wave, Mode, Cutoff, Resonance | " + " | ".join("Drive %d" % d for d in drives) + " |")
            print("| :-- | " + " | ".join("--:" for _ in drives) + " |")
            for (name, *_), (mode_name, _), c, r in itertools.product(waves, modes, cutoffs, resonances):
                keys = [(name, mode_name, c, r, d, DRY) for d in drives]
                if all(k not in table for k in keys): continue
                print("| %s, %s, %d, %d | " % (name, mode_name, c, r) + " | ".join(cell(table, other, k, band) for k in keys) + " |")

if __name__ == "__main__":
    main()
