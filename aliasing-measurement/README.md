# PRA32-U2 Aliasing Measurement

- Measures the aliasing of the Filter (with the Osc before it) with PRA32-U2 Native on PC, and keeps the measurement of the latest change below
  (replaced when the Filter or the Osc changes the sound; the earlier ones are in the history of this file)
- "pra32-u2-render-note.cc" renders a single note (from Program #0: Osc 1 alone, no modulation, the Amp at full Sustain, FX Routing Dry,
  1 s after the note on, 65536 samples), and "pra32-u2-aliasing-measurement.py" measures the inharmonic part of it (the aliasing),
  against the whole output: the power out of the harmonics (+-8 bins of each, the 4-term Blackman-Harris window, 0.73 Hz a bin) and above 20 Hz,
  in the bands 0-5 kHz (heard the most) and 12-24 kHz, the worst of the notes
    - Osc 1 Wave Saw, Pls (Osc 1 Shape 0, Osc 1 Morph 127: the 2nd Saw half a period behind, a Saw an octave up), at C3, C4, and C5;
      and Sin at C4 to C7, which has next to no aliasing of its own, so that it shows what the Filter adds
    - Filter Cutoff 64, 100, and 120 (about 520 Hz, 4.2 kHz, and 13.3 kHz), Filter Resonance 0, 64, 100, and 120 (below the self-oscillation),
      and Filter Drive 0, 48, 96, and 120 (x 1, x 4, x 16, and x 32)
    - Left out: a note an octave or more above the cutoff with Resonance 120 (Sin C6 and C7 at Cutoff 64), which leaves the resonance ringing at the cutoff
      (not the aliasing)
- "pra32-u2-aliasing-measurement.sh" builds them into "build" here, and measures; with the directory of another version
  (e.g. a worktree of a tag), it measures that too, in parentheses (about 1 min with 4 CPUs)

    ```
    git worktree add ../pra32-u2-v3.24.0 v3.24.0
    sh aliasing-measurement/pra32-u2-aliasing-measurement.sh ../pra32-u2-v3.24.0
    ```

    - Needs g++ (C++17), python3, and numpy. Tested on Linux


## Results

- v3.25.0 (v3.24.0 in parentheses)
- Below 5 kHz: -55 dB or lower almost everywhere, and -70 dB or lower at Cutoff 64
    - The Filter adds next to nothing by itself: Sin stays at -67 dB or lower with any Drive (a high Drive even lowers it a little)
    - About -57 dB near the cutoff (Cutoff 100, Resonance 100-120) at Drive 0 is the Osc's own aliasing, raised by the resonance
      (the same in v3.24.0, and with any Drive)
    - A high Drive (96-120) is lower than v3.24.0, by up to about 18 dB: what the leaks of the integrators add is rolled off by the integrators
- 12-24 kHz: the most at a high Cutoff (120) with a high Resonance and Drive 120: Saw -42 dB (-34 dB), Pls -23 dB (-25 dB)
    - The cubic soft clip makes up to the 3rd harmonic below its ceiling (no oversampling), which folds back once it is above 24 kHz
    - Pls at Drive 0 has a little of its own aliasing near 24 kHz (e.g. -59 dB at C5, Cutoff 100, Resonance 120), which differs a little between the versions

### 0-5 kHz (dB, the worst of the notes)

| Wave, Cutoff, Resonance | Drive 0 | Drive 48 | Drive 96 | Drive 120 |
| :-- | --: | --: | --: | --: |
| Saw, 64, 0 | -75 (-75) | -75 (-75) | -75 (-76) | -74 (-76) |
| Saw, 64, 64 | -73 (-73) | -73 (-74) | -76 (-76) | -77 (-77) |
| Saw, 64, 100 | -73 (-73) | -73 (-73) | -75 (-75) | -77 (-77) |
| Saw, 64, 120 | -77 (-77) | -75 (-74) | -75 (-73) | -76 (-77) |
| Saw, 100, 0 | -68 (-68) | -68 (-68) | -69 (-69) | -69 (-66) |
| Saw, 100, 64 | -62 (-62) | -63 (-63) | -66 (-65) | -68 (-57) |
| Saw, 100, 100 | -59 (-59) | -60 (-60) | -66 (-64) | -68 (-54) |
| Saw, 100, 120 | -58 (-57) | -56 (-56) | -65 (-55) | -61 (-49) |
| Saw, 120, 0 | -67 (-67) | -67 (-67) | -67 (-67) | -67 (-67) |
| Saw, 120, 64 | -67 (-67) | -67 (-67) | -67 (-66) | -66 (-57) |
| Saw, 120, 100 | -67 (-67) | -67 (-67) | -67 (-62) | -62 (-52) |
| Saw, 120, 120 | -69 (-69) | -69 (-68) | -68 (-61) | -61 (-52) |
| Pls (Morph 127), 64, 0 | -74 (-74) | -74 (-75) | -75 (-76) | -77 (-77) |
| Pls (Morph 127), 64, 64 | -72 (-73) | -73 (-74) | -76 (-77) | -78 (-77) |
| Pls (Morph 127), 64, 100 | -72 (-72) | -73 (-73) | -76 (-76) | -78 (-77) |
| Pls (Morph 127), 64, 120 | -76 (-75) | -73 (-72) | -76 (-76) | -78 (-77) |
| Pls (Morph 127), 100, 0 | -68 (-68) | -68 (-68) | -69 (-66) | -70 (-57) |
| Pls (Morph 127), 100, 64 | -62 (-62) | -63 (-63) | -68 (-56) | -59 (-53) |
| Pls (Morph 127), 100, 100 | -59 (-59) | -61 (-61) | -67 (-53) | -58 (-52) |
| Pls (Morph 127), 100, 120 | -56 (-56) | -58 (-57) | -67 (-49) | -57 (-49) |
| Pls (Morph 127), 120, 0 | -67 (-67) | -67 (-67) | -67 (-67) | -67 (-59) |
| Pls (Morph 127), 120, 64 | -67 (-67) | -67 (-66) | -65 (-57) | -55 (-46) |
| Pls (Morph 127), 120, 100 | -67 (-67) | -67 (-66) | -62 (-52) | -57 (-46) |
| Pls (Morph 127), 120, 120 | -68 (-68) | -68 (-67) | -61 (-52) | -55 (-46) |
| Sin, 64, 0 | -76 (-76) | -76 (-76) | -76 (-76) | -76 (-78) |
| Sin, 64, 64 | -70 (-70) | -70 (-71) | -71 (-73) | -72 (-76) |
| Sin, 64, 100 | -67 (-67) | -67 (-67) | -68 (-71) | -71 (-75) |
| Sin, 64, 120 | -87 (-87) | -90 (-91) | -94 (-95) | -95 (-94) |
| Sin, 100, 0 | -88 (-88) | -89 (-88) | -89 (-89) | -89 (-89) |
| Sin, 100, 64 | -86 (-86) | -86 (-86) | -87 (-86) | -88 (-86) |
| Sin, 100, 100 | -82 (-82) | -82 (-82) | -84 (-83) | -85 (-83) |
| Sin, 100, 120 | -68 (-68) | -71 (-69) | -79 (-71) | -81 (-73) |
| Sin, 120, 0 | -88 (-88) | -88 (-88) | -88 (-88) | -88 (-88) |
| Sin, 120, 64 | -88 (-88) | -88 (-88) | -88 (-88) | -88 (-88) |
| Sin, 120, 100 | -88 (-88) | -88 (-88) | -88 (-88) | -88 (-88) |
| Sin, 120, 120 | -88 (-88) | -88 (-88) | -88 (-88) | -88 (-88) |

### 12-24 kHz (dB, the worst of the notes)

| Wave, Cutoff, Resonance | Drive 0 | Drive 48 | Drive 96 | Drive 120 |
| :-- | --: | --: | --: | --: |
| Saw, 64, 0 | -119 (-119) | -119 (-118) | -118 (-117) | -117 (-115) |
| Saw, 64, 64 | -123 (-123) | -123 (-122) | -122 (-120) | -120 (-117) |
| Saw, 64, 100 | -125 (-125) | -124 (-123) | -122 (-121) | -121 (-117) |
| Saw, 64, 120 | -130 (-129) | -124 (-123) | -118 (-119) | -117 (-115) |
| Saw, 100, 0 | -97 (-97) | -97 (-97) | -96 (-93) | -90 (-81) |
| Saw, 100, 64 | -98 (-98) | -98 (-97) | -94 (-84) | -80 (-73) |
| Saw, 100, 100 | -99 (-99) | -99 (-98) | -92 (-80) | -78 (-72) |
| Saw, 100, 120 | -108 (-107) | -101 (-101) | -89 (-76) | -75 (-70) |
| Saw, 120, 0 | -75 (-75) | -75 (-75) | -75 (-72) | -71 (-62) |
| Saw, 120, 64 | -65 (-65) | -65 (-65) | -62 (-53) | -53 (-44) |
| Saw, 120, 100 | -60 (-60) | -60 (-60) | -56 (-46) | -46 (-38) |
| Saw, 120, 120 | -49 (-50) | -50 (-52) | -50 (-41) | -42 (-34) |
| Pls (Morph 127), 64, 0 | -123 (-123) | -123 (-122) | -121 (-119) | -119 (-116) |
| Pls (Morph 127), 64, 64 | -125 (-125) | -125 (-125) | -124 (-122) | -121 (-118) |
| Pls (Morph 127), 64, 100 | -112 (-126) | -126 (-125) | -125 (-122) | -121 (-117) |
| Pls (Morph 127), 64, 120 | -128 (-129) | -125 (-125) | -122 (-120) | -118 (-116) |
| Pls (Morph 127), 100, 0 | -96 (-96) | -96 (-96) | -92 (-80) | -80 (-75) |
| Pls (Morph 127), 100, 64 | -97 (-97) | -97 (-96) | -81 (-72) | -66 (-72) |
| Pls (Morph 127), 100, 100 | -72 (-98) | -98 (-96) | -77 (-71) | -64 (-71) |
| Pls (Morph 127), 100, 120 | -59 (-47) | -97 (-94) | -75 (-69) | -63 (-70) |
| Pls (Morph 127), 120, 0 | -75 (-75) | -75 (-74) | -71 (-62) | -61 (-60) |
| Pls (Morph 127), 120, 64 | -64 (-64) | -64 (-61) | -52 (-43) | -31 (-34) |
| Pls (Morph 127), 120, 100 | -60 (-60) | -59 (-55) | -46 (-38) | -28 (-30) |
| Pls (Morph 127), 120, 120 | -49 (-50) | -51 (-50) | -41 (-33) | -23 (-25) |
| Sin, 64, 0 | -101 (-101) | -101 (-101) | -101 (-101) | -101 (-101) |
| Sin, 64, 64 | -101 (-101) | -101 (-101) | -101 (-101) | -101 (-101) |
| Sin, 64, 100 | -101 (-101) | -101 (-101) | -101 (-101) | -101 (-101) |
| Sin, 64, 120 | -122 (-123) | -122 (-124) | -122 (-121) | -118 (-116) |
| Sin, 100, 0 | -116 (-116) | -116 (-116) | -115 (-116) | -115 (-116) |
| Sin, 100, 64 | -116 (-116) | -116 (-116) | -116 (-116) | -105 (-116) |
| Sin, 100, 100 | -116 (-116) | -116 (-116) | -116 (-116) | -96 (-114) |
| Sin, 100, 120 | -115 (-116) | -115 (-115) | -115 (-116) | -90 (-106) |
| Sin, 120, 0 | -94 (-94) | -94 (-94) | -94 (-94) | -94 (-94) |
| Sin, 120, 64 | -84 (-84) | -84 (-84) | -84 (-84) | -84 (-84) |
| Sin, 120, 100 | -80 (-80) | -80 (-80) | -80 (-80) | -80 (-80) |
| Sin, 120, 120 | -65 (-65) | -65 (-65) | -65 (-65) | -65 (-65) |
