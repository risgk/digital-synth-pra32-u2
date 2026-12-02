# PRA32-U2 Aliasing Measurement

- Measures the aliasing of the Osc, the Filter, and the Distortion FX with PRA32-U2 Native on PC, and keeps the measurement
  of the latest change below (replaced when the Osc, the Filter, or the Distortion FX changes the sound; the earlier ones are in the history of this file)
- "pra32-u2-render-note.cc" renders a single note (from Program #0: Osc 1 alone, no modulation, the Amp at full Sustain, FX Routing Dry,
  or Dst for the Distortion FX with Chorus Mix 0 and Delay Level 0; 1 s after the note on, 65536 samples), and "pra32-u2-aliasing-measurement.py"
  measures the inharmonic part of it (the aliasing): the power out of the harmonics (+-8 bins of each, the 4-term Blackman-Harris window, 0.73 Hz a bin)
  and above 20 Hz, in the bands 0-5 kHz (heard the most) and 12-24 kHz, shown as "against the whole output (dB) / as it is (dBFS)",
  the worst of the notes for each (0 dBFS: a full-scale sine)
    - Osc 1 Wave Saw, Pls (Osc 1 Shape 0, Osc 1 Morph 127: the 2nd Saw half a period behind, a Saw an octave up), at C3, C4, and C5;
      and Sin at C4 to C7, which has next to no aliasing of its own, so that it shows what the Filter adds
    - Filter Cutoff 16, 64, 100, 120, and 127 (about 33 Hz, 520 Hz, 4.2 kHz, 13.3 kHz, and 19.9 kHz), Filter Resonance 0 and 120 (below the self-oscillation),
      and Filter Drive 0, 48, 96, and 120 (x 1, x 4, x 16, and x 32); Filter Mode LP, and HP and BP (Saw, Cutoff 100 and 127)
    - The Osc alone (the Filter open: Cutoff 127, Resonance 0, Drive 0), C3 to C7: Saw; Sqr, and the Sync Square (Morph 127) at the ratios
      2.0, 2.8, and 8.0; Pls, the Pulse 50% and 6% (Morph 0), and the 2nd Saw (Morph 127); Sin; Tri, with Osc 1 Shape (Fold Gain) 0, 56, 64, 120,
      and 127 (x1, x4.5, x5, x8.5, and x9) and Osc 1 Morph 127 (the folded wave alone); and the 6 Wave Tables (Position 64).
      Left out: the Multi Saw (detuned) and Sin with its modulation (the FM: what it folds back is a part of the sound, as in an FM synth),
      which are not harmonic, as they are meant
    - The self-oscillation (Resonance 124 and 127, Drive 0) at Cutoff 96 to 127, with no input to speak of (Sin at note 0, 8.2 Hz):
      against the self-oscillation, out of its harmonics (+-24 bins) and above 50 Hz (a Drive would bring the input up to beat with it)
    - Distortion Drive 0, 48, 96, 120, and 127 (x 1, x 4, x 16, x 32, and x 39.2), after the Filter at Cutoff 127 and 100, Resonance 0 and 120 (Drive 0)
    - Loud notes (Saw; Pls Morph 127, about 6 dB louder; and that with Sub Osc 100%, Mixer Noise/Sub Osc 127) at C1 to C4 with a high Resonance
      (100, 116, and 120) at Cutoff 64, 76, 88, and 100 (Drive 0), into the output clip of the Filter, against the Lite versions
      (built with `PRA32_U2_DISABLE_FILTER_DRIVE`: the hard clip on the output at 1.0)
    - Left out: a note an octave or more above the cutoff with Resonance 120 (e.g. at Cutoff 16), which leaves the resonance ringing at the cutoff
      (not the aliasing)
- "pra32-u2-aliasing-measurement.sh" builds them into "build" here, and measures; with the directory of another version
  (e.g. a worktree of a tag), it measures that too, against the whole output in parentheses (about 1 min with 4 CPUs)

    ```
    git worktree add ../pra32-u2-v3.24.0 v3.24.0
    sh aliasing-measurement/pra32-u2-aliasing-measurement.sh ../pra32-u2-v3.24.0
    ```

    - Needs g++ (C++17), python3, and numpy. Tested on Linux


## Results

- The next version after v3.26.0 (v3.24.0 in parentheses)
- Against v3.26.0 (a quarter of the saturation of the low pass left at the top of the cutoff, from Cutoff 116 up, so that the Drive adds a little there):
  the same up to Cutoff 110 and at Drive 0; at Cutoff 120 and 127 with Drive 96-120, higher where it adds the harmonics, below 5 kHz up to -54 dB
  (Pls at Cutoff 120, Resonance 120, and Drive 120; -55 dB in v3.26.0), and at Cutoff 127 with Resonance 120 up to -55 dB (-64 to -67 dB in v3.26.0),
  and in 12-24 kHz by up to 10 dB with Resonance 0 (Saw at Cutoff 127 and Drive 120: -55 dB, -65 dB in v3.26.0); with Resonance 120 in 12-24 kHz,
  as it holds the resonant peak down, lower in places (e.g. Saw at Cutoff 127 and Drive 96: -41 dB, -32 dB in v3.26.0).
  The products as the high words (smmul) change the rounding: about the same, but at Cutoff 16, against the very low output (below)
- In short, the aliasing is low enough in almost all cases: -54 dB or lower below 5 kHz (heard the most); the higher values are above 12 kHz
  at a high Cutoff with a high Resonance and Drive (hard to hear, and among the harmonics), the Osc's own (raised by the resonance), or against a very low output;
  the exception is a high Resonance at Cutoff 127 into a high Distortion Drive (-34 dB below 5 kHz, as v3.24.0)
- The Osc alone: -57 dB or lower in both bands at C3 to C7, but Tri folded at a high note above 12 kHz (below)
    - Below 5 kHz: Saw, Sqr, and Pls -63 dB or lower; the Sync Square -60 dB, and the Wave Tables -58 dB at the most (WT 5);
      Sin and Tri, the folded too, -76 dB or lower
    - Tri folded: -76 dB or lower below 5 kHz with any Fold Gain; above 12 kHz, -79 dB or lower up to C4, and with the odd gains up to C6
      (a Triangle of the gain times the pitch), and more at a high note with a high Fold Gain, where the folded wave goes up to near 24 kHz
      (x8.5: C5 -63 dB, C6 -58 dB, and C7 -47 dB; x4.5: C6 -59 dB and C7 -53 dB; x9: C7 -47 dB)
- The self-oscillation (Drive 0): its 3rd harmonic folding back is -88 dB or lower (12-24 kHz, Cutoff 108-113), the fade-out of it
  from Cutoff 111 to 116 working as meant; from 116 up there is no self-oscillation (about -100 dBFS or lower: the values against it look high)
- Filter Mode LP, below 5 kHz: -54 dB or lower almost everywhere, and -73 dB or lower at Cutoff 64
    - The Filter adds next to nothing by itself: Sin stays at -67 dB or lower with any Drive from Cutoff 64 up (a high Drive even lowers it a little)
    - About -57 dB near the cutoff (Cutoff 100, Resonance 120) at Drive 0 is the Osc's own aliasing, raised by the resonance
      (the same in v3.24.0)
    - A high Drive (96-120) is lower than v3.24.0, by up to about 18 dB: what the leaks of the integrators add is rolled off by the integrators
    - A low Cutoff (16) looks higher (up to -32 dB), with any Drive and in v3.24.0 too, only as the output is very low (a note far above the cutoff):
      as it is, the inharmonic part is about -110 dBFS or lower (the rounding of the fixed point, and the tiny noise that starts the self-oscillation)
- Filter Mode LP, 12-24 kHz: the most at a high Cutoff (120-127) with a high Resonance and Drive 96-120: Saw -28 dB (-55 dBFS), Pls -27 dB (-49 dBFS)
    - The cubic soft clip makes up to the 3rd harmonic below its ceiling (no oversampling), which folds back once it is above 24 kHz
    - At Cutoff 120 and below, lower than v3.24.0; at Cutoff 127 with Resonance 0 and Drive 120, higher (Saw -55 dB, v3.24.0 -65 dB), where the Drive adds a little;
      at Cutoff 127 with Resonance 120 and Drive 96, about the same (Saw -41 dB / -69 dBFS, v3.24.0 -42 dB; -32 dB in v3.26.0, before the saturation
      of the low pass left at the top held the peak down)
    - Pls at Drive 0 has a little of its own aliasing near 24 kHz (e.g. -59 dB at C5, Cutoff 100, Resonance 120), which differs a little between the versions
- Filter Mode HP and BP: about the same as LP, and as v3.24.0 or lower (a little higher in places);
  the most below 5 kHz, BP at Cutoff 127 with Resonance 120 and Drive 120: -46 dB (-80 dBFS; v3.24.0 -42 dB)
    - HP leaves the Osc's own aliasing near 24 kHz as it is (Saw at Cutoff 127: -12 dB in 12-24 kHz, -70 dBFS, the same with any Drive and in v3.24.0)
- Loud notes into the output clip: below 5 kHz, within 3 dB of the Lite versions (the most -55 dB, the Osc's own); above 12 kHz, Pls (Morph 127),
  the loudest, differs both ways, all at -77 dBFS or lower: where it goes past 1.0, the soft clip folds back much less than the hard clip
  (e.g. at Cutoff 88 and Resonance 116: -82 dB against -57 dB; with the Sub Osc at Cutoff 76: -98 dB against -64 dB), and where its peaks are
  between 0.75 and 1.0, the soft clip rounds them where the hard clip does nothing, and folds back a little more (e.g. at Cutoff 100 and
  Resonance 116: -64 dB against -94 dB at C4). Saw, and Sin with the Sub Osc (measured once), do not reach the clips (the same either way)
- Distortion FX (ADAA, the same as v3.24.0): Sin -85 dB or lower below 5 kHz with any Distortion Drive (-59 dB in 12-24 kHz at 127);
  Saw -67 dB up to 96, and -52 dB at 127 (-71 dBFS)
    - After a high Resonance: at Cutoff 100 (4.2 kHz) about as without the Distortion below 5 kHz (-56 dB at the most), and up to -35 dB
      above 12 kHz from 96; at Cutoff 127 (19.9 kHz), its peak near the top driven into the Distortion folds back the most, -34 dB below 5 kHz
      at 120 to 127 (-54 dBFS; v3.24.0 -33 dB): a resonance at the top and a high Distortion Drive together are best avoided
- The ceiling 8.0 against 4.0 (v3.25.0 with the ceiling and the bias of before, the other changes kept, measured once): with 4.0, Cutoff 127,
  Resonance 120, and Drive 96 come back to -42 dB (12-24 kHz) and BP to -66 dB (below 5 kHz), but Drive 120 at Cutoff 100 goes up a lot below 5 kHz
  (Saw -32 dB, Sin -59 dB, and HP and BP -26 and -25 dB, against -61, -81, -48, and -53 dB with 8.0 in v3.25.0): the Drive up to x 32 keeps the aliasing low with 8.0






### Loud notes into the output clip of the Filter (Filter Mode LP, Drive 0; C1 to C4), 0-5 kHz

| Wave, Cutoff, Resonance | This version | The Lite versions |
| :-- | --: | --: |
| Saw, 64, 100 | -73 / -92 (-73) | -73 / -92 |
| Saw, 64, 116 | -77 / -94 (-76) | -78 / -93 |
| Saw, 64, 120 | -78 / -96 (-77) | -79 / -95 |
| Saw, 76, 100 | -66 / -87 (-66) | -66 / -87 |
| Saw, 76, 116 | -69 / -86 (-69) | -70 / -86 |
| Saw, 76, 120 | -71 / -88 (-70) | -72 / -88 |
| Saw, 88, 100 | -62 / -84 (-62) | -62 / -84 |
| Saw, 88, 116 | -61 / -81 (-61) | -61 / -80 |
| Saw, 88, 120 | -63 / -82 (-63) | -64 / -82 |
| Saw, 100, 100 | -59 / -81 (-59) | -59 / -81 |
| Saw, 100, 116 | -55 / -76 (-55) | -54 / -76 |
| Saw, 100, 120 | -55 / -77 (-55) | -55 / -76 |
| Pls (Morph 127), 64, 100 | -72 / -86 (-72) | -73 / -86 |
| Pls (Morph 127), 64, 116 | -76 / -88 (-75) | -76 / -88 |
| Pls (Morph 127), 64, 120 | -76 / -90 (-75) | -77 / -90 |
| Pls (Morph 127), 76, 100 | -66 / -82 (-66) | -66 / -81 |
| Pls (Morph 127), 76, 116 | -68 / -81 (-68) | -69 / -81 |
| Pls (Morph 127), 76, 120 | -69 / -83 (-69) | -70 / -83 |
| Pls (Morph 127), 88, 100 | -62 / -78 (-62) | -62 / -78 |
| Pls (Morph 127), 88, 116 | -61 / -76 (-61) | -61 / -75 |
| Pls (Morph 127), 88, 120 | -62 / -78 (-62) | -63 / -77 |
| Pls (Morph 127), 100, 100 | -59 / -76 (-59) | -59 / -76 |
| Pls (Morph 127), 100, 116 | -55 / -71 (-55) | -54 / -70 |
| Pls (Morph 127), 100, 120 | -55 / -72 (-55) | -55 / -72 |
| Pls (Morph 127) and Sub Osc 100%, 64, 100 | -74 / -88 (-75) | -74 / -88 |
| Pls (Morph 127) and Sub Osc 100%, 64, 116 | -76 / -89 (-75) | -76 / -88 |
| Pls (Morph 127) and Sub Osc 100%, 64, 120 | -76 / -91 (-75) | -77 / -91 |
| Pls (Morph 127) and Sub Osc 100%, 76, 100 | -70 / -85 (-70) | -70 / -85 |
| Pls (Morph 127) and Sub Osc 100%, 76, 116 | -69 / -83 (-69) | -69 / -82 |
| Pls (Morph 127) and Sub Osc 100%, 76, 120 | -70 / -85 (-69) | -71 / -85 |
| Pls (Morph 127) and Sub Osc 100%, 88, 100 | -66 / -82 (-66) | -66 / -82 |
| Pls (Morph 127) and Sub Osc 100%, 88, 116 | -62 / -78 (-62) | -62 / -75 |
| Pls (Morph 127) and Sub Osc 100%, 88, 120 | -62 / -79 (-63) | -63 / -79 |
| Pls (Morph 127) and Sub Osc 100%, 100, 100 | -63 / -79 (-63) | -63 / -79 |
| Pls (Morph 127) and Sub Osc 100%, 100, 116 | -56 / -73 (-56) | -55 / -72 |
| Pls (Morph 127) and Sub Osc 100%, 100, 120 | -55 / -73 (-56) | -55 / -72 |

### Loud notes into the output clip of the Filter (Filter Mode LP, Drive 0; C1 to C4), 12-24 kHz

| Wave, Cutoff, Resonance | This version | The Lite versions |
| :-- | --: | --: |
| Saw, 64, 100 | -125 / -144 (-125) | -125 / -144 |
| Saw, 64, 116 | -126 / -142 (-125) | -126 / -141 |
| Saw, 64, 120 | -125 / -143 (-125) | -126 / -142 |
| Saw, 76, 100 | -118 / -141 (-118) | -118 / -141 |
| Saw, 76, 116 | -121 / -143 (-121) | -121 / -143 |
| Saw, 76, 120 | -123 / -144 (-122) | -124 / -144 |
| Saw, 88, 100 | -106 / -129 (-106) | -106 / -129 |
| Saw, 88, 116 | -108 / -132 (-108) | -109 / -132 |
| Saw, 88, 120 | -110 / -134 (-110) | -111 / -134 |
| Saw, 100, 100 | -93 / -117 (-93) | -94 / -117 |
| Saw, 100, 116 | -95 / -119 (-95) | -95 / -119 |
| Saw, 100, 120 | -96 / -121 (-96) | -96 / -121 |
| Pls (Morph 127), 64, 100 | -125 / -135 (-126) | -127 / -140 |
| Pls (Morph 127), 64, 116 | -120 / -129 (-127) | -77 / -85 |
| Pls (Morph 127), 64, 120 | -126 / -141 (-127) | -126 / -140 |
| Pls (Morph 127), 76, 100 | -110 / -124 (-118) | -118 / -136 |
| Pls (Morph 127), 76, 116 | -99 / -109 (-120) | -64 / -73 |
| Pls (Morph 127), 76, 120 | -112 / -123 (-121) | -123 / -140 |
| Pls (Morph 127), 88, 100 | -92 / -109 (-106) | -106 / -124 |
| Pls (Morph 127), 88, 116 | -82 / -94 (-108) | -57 / -67 |
| Pls (Morph 127), 88, 120 | -96 / -108 (-109) | -110 / -128 |
| Pls (Morph 127), 100, 100 | -72 / -89 (-93) | -93 / -111 |
| Pls (Morph 127), 100, 116 | -64 / -77 (-94) | -94 / -114 |
| Pls (Morph 127), 100, 120 | -76 / -89 (-95) | -96 / -116 |
| Pls (Morph 127) and Sub Osc 100%, 64, 100 | -122 / -132 (-130) | -78 / -87 |
| Pls (Morph 127) and Sub Osc 100%, 64, 116 | -119 / -128 (-131) | -75 / -83 |
| Pls (Morph 127) and Sub Osc 100%, 64, 120 | -130 / -140 (-131) | -129 / -142 |
| Pls (Morph 127) and Sub Osc 100%, 76, 100 | -108 / -121 (-127) | -127 / -140 |
| Pls (Morph 127) and Sub Osc 100%, 76, 116 | -98 / -108 (-129) | -64 / -73 |
| Pls (Morph 127) and Sub Osc 100%, 76, 120 | -110 / -122 (-130) | -131 / -141 |
| Pls (Morph 127) and Sub Osc 100%, 88, 100 | -92 / -106 (-115) | -92 / -108 |
| Pls (Morph 127) and Sub Osc 100%, 88, 116 | -82 / -93 (-119) | -57 / -67 |
| Pls (Morph 127) and Sub Osc 100%, 88, 120 | -94 / -106 (-75) | -70 / -81 |
| Pls (Morph 127) and Sub Osc 100%, 100, 100 | -73 / -88 (-102) | -97 / -113 |
| Pls (Morph 127) and Sub Osc 100%, 100, 116 | -65 / -77 (-105) | -82 / -94 |
| Pls (Morph 127) and Sub Osc 100%, 100, 120 | -76 / -89 (-62) | -109 / -121 |

### Osc 1 alone (Filter Mode LP, Cutoff 127, Resonance 0, Drive 0), 0-5 kHz

| Wave | C3 | C4 | C5 | C6 | C7 |
| :-- | --: | --: | --: | --: | --: |
| Saw | -67 / -90 (-67) | -74 / -97 (-74) | -71 / -94 (-71) | -67 / -90 (-67) | -77 / -101 (-77) |
| Sqr | -69 / -87 (-69) | -75 / -94 (-75) | -72 / -91 (-72) | -69 / -88 (-69) | -80 / -99 (-80) |
| Sqr (Sync Square, ratio 2.0, Morph 127) | -66 / -84 (-66) | -72 / -90 (-72) | -71 / -90 (-71) | -67 / -86 (-67) | -73 / -92 (-73) |
| Sqr (Sync Square, ratio 2.8, Morph 127) | -64 / -83 (-64) | -70 / -89 (-70) | -67 / -86 (-67) | -64 / -83 (-64) | -74 / -93 (-74) |
| Sqr (Sync Square, ratio 8.0, Morph 127) | -60 / -79 (-60) | -67 / -86 (-67) | -60 / -79 (-60) | -70 / -90 (-70) | -69 / -89 (-69) |
| Pls (Shape 64: Pulse 50%, Morph 0) | -69 / -87 (-69) | -75 / -94 (-75) | -72 / -91 (-72) | -69 / -88 (-69) | -80 / -99 (-80) |
| Pls (Shape 8: Pulse 6%, Morph 0) | -63 / -88 (-63) | -69 / -94 (-69) | -66 / -91 (-66) | -65 / -91 (-65) | -70 / -96 (-70) |
| Pls (Morph 127) | -67 / -84 (-67) | -73 / -91 (-73) | -70 / -88 (-70) | -67 / -84 (-67) | -77 / -95 (-77) |
| Sin | -89 / -110 (-89) | -90 / -112 (-90) | -91 / -113 (-91) | -89 / -111 (-89) | -88 / -110 (-88) |
| Tri | -86 / -110 (-86) | -81 / -105 (-81) | -86 / -110 (-86) | -87 / -111 (-87) | -86 / -110 (-86) |
| Tri (Fold Gain x4.5, Morph 127) | -84 / -107 (-84) | -86 / -110 (-86) | -84 / -108 (-84) | -82 / -106 (-82) | -80 / -104 (-80) |
| Tri (Fold Gain x5, Morph 127) | -87 / -111 (-87) | -85 / -109 (-85) | -86 / -110 (-86) | -87 / -110 (-87) | -87 / -111 (-87) |
| Tri (Fold Gain x8.5, Morph 127) | -86 / -109 (-86) | -85 / -109 (-85) | -84 / -107 (-84) | -84 / -108 (-84) | -76 / -98 (-76) |
| Tri (Fold Gain x9, Morph 127) | -85 / -109 (-85) | -87 / -111 (-87) | -87 / -111 (-87) | -88 / -112 (-88) | -76 / -98 (-76) |
| WT 0 (Position 64) | -62 / -85 (-62) | -68 / -91 (-68) | -66 / -89 (-66) | -64 / -87 (-64) | -69 / -92 (-69) |
| WT 1 (Position 64) | -64 / -84 (-64) | -70 / -90 (-70) | -69 / -89 (-69) | -63 / -84 (-63) | -73 / -93 (-73) |
| WT 2 (Position 64) | -63 / -83 (-63) | -70 / -89 (-70) | -67 / -86 (-67) | -64 / -83 (-64) | -72 / -92 (-72) |
| WT 3 (Position 64) | -68 / -87 (-68) | -75 / -94 (-75) | -72 / -90 (-72) | -69 / -88 (-69) | -80 / -99 (-80) |
| WT 4 (Position 64) | -60 / -79 (-60) | -67 / -86 (-67) | -60 / -79 (-60) | -70 / -90 (-70) | -69 / -89 (-69) |
| WT 5 (Position 64) | -59 / -78 (-59) | -67 / -86 (-67) | -63 / -82 (-63) | -58 / -78 (-58) | -69 / -90 (-69) |

### Osc 1 alone (Filter Mode LP, Cutoff 127, Resonance 0, Drive 0), 12-24 kHz

| Wave | C3 | C4 | C5 | C6 | C7 |
| :-- | --: | --: | --: | --: | --: |
| Saw | -65 / -88 (-65) | -73 / -96 (-73) | -70 / -93 (-70) | -67 / -90 (-67) | -74 / -97 (-74) |
| Sqr | -67 / -86 (-67) | -75 / -94 (-75) | -72 / -91 (-72) | -68 / -87 (-68) | -79 / -98 (-79) |
| Sqr (Sync Square, ratio 2.0, Morph 127) | -64 / -83 (-64) | -72 / -90 (-72) | -68 / -87 (-68) | -65 / -84 (-65) | -68 / -87 (-68) |
| Sqr (Sync Square, ratio 2.8, Morph 127) | -62 / -81 (-62) | -70 / -88 (-70) | -67 / -86 (-67) | -64 / -83 (-64) | -66 / -86 (-66) |
| Sqr (Sync Square, ratio 8.0, Morph 127) | -59 / -77 (-59) | -65 / -84 (-65) | -61 / -80 (-61) | -62 / -82 (-62) | -69 / -89 (-69) |
| Pls (Shape 64: Pulse 50%, Morph 0) | -67 / -86 (-67) | -75 / -94 (-75) | -72 / -91 (-72) | -68 / -87 (-68) | -79 / -98 (-79) |
| Pls (Shape 8: Pulse 6%, Morph 0) | -61 / -86 (-61) | -68 / -93 (-68) | -65 / -90 (-65) | -62 / -88 (-62) | -66 / -92 (-66) |
| Pls (Morph 127) | -65 / -82 (-65) | -73 / -90 (-73) | -70 / -87 (-70) | -67 / -84 (-67) | -73 / -91 (-73) |
| Sin | -91 / -112 (-91) | -89 / -111 (-90) | -89 / -111 (-89) | -88 / -110 (-88) | -89 / -111 (-89) |
| Tri | -80 / -104 (-80) | -81 / -105 (-81) | -84 / -107 (-84) | -84 / -108 (-84) | -86 / -109 (-86) |
| Tri (Fold Gain x4.5, Morph 127) | -84 / -108 (-84) | -84 / -108 (-84) | -79 / -103 (-79) | -59 / -83 (-59) | -53 / -77 (-53) |
| Tri (Fold Gain x5, Morph 127) | -83 / -106 (-83) | -86 / -109 (-86) | -86 / -109 (-86) | -86 / -110 (-86) | -86 / -110 (-86) |
| Tri (Fold Gain x8.5, Morph 127) | -84 / -108 (-84) | -82 / -106 (-82) | -63 / -87 (-63) | -58 / -81 (-58) | -47 / -70 (-47) |
| Tri (Fold Gain x9, Morph 127) | -85 / -108 (-85) | -86 / -109 (-86) | -87 / -110 (-87) | -87 / -110 (-87) | -47 / -70 (-47) |
| WT 0 (Position 64) | -60 / -83 (-60) | -67 / -90 (-67) | -64 / -87 (-64) | -62 / -85 (-62) | -64 / -87 (-64) |
| WT 1 (Position 64) | -62 / -82 (-62) | -70 / -90 (-70) | -67 / -87 (-67) | -63 / -84 (-63) | -69 / -89 (-69) |
| WT 2 (Position 64) | -62 / -81 (-62) | -70 / -89 (-70) | -66 / -85 (-66) | -63 / -82 (-63) | -72 / -92 (-72) |
| WT 3 (Position 64) | -67 / -86 (-67) | -75 / -94 (-75) | -72 / -91 (-72) | -68 / -87 (-68) | -79 / -98 (-79) |
| WT 4 (Position 64) | -59 / -77 (-59) | -65 / -84 (-65) | -61 / -80 (-61) | -62 / -82 (-62) | -69 / -89 (-69) |
| WT 5 (Position 64) | -57 / -76 (-57) | -65 / -84 (-65) | -62 / -81 (-62) | -58 / -78 (-58) | -66 / -87 (-66) |

### The self-oscillation (Filter Mode LP, no input to speak of, Drive 0), 0-5 kHz

| Cutoff | Resonance 124 | Resonance 127 |
| :-- | --: | --: |
| 96 | -62 / -86 (-81) | -68 / -88 (-85) |
| 104 | -94 / -118 (-88) | -98 / -119 (-92) |
| 108 | -96 / -120 (-91) | -101 / -121 (-95) |
| 111 | -97 / -120 (-91) | -101 / -121 (-95) |
| 113 | -94 / -120 (-89) | -98 / -121 (-92) |
| 116 | -20 / -118 (-20) | -20 / -118 (-20) |
| 120 | -22 / -118 (-22) | -22 / -118 (-22) |
| 124 | -21 / -118 (-21) | -21 / -118 (-21) |
| 127 | -20 / -118 (-20) | -20 / -118 (-20) |

### The self-oscillation (Filter Mode LP, no input to speak of, Drive 0), 12-24 kHz

| Cutoff | Resonance 124 | Resonance 127 |
| :-- | --: | --: |
| 96 | -125 / -149 (-124) | -127 / -148 (-127) |
| 104 | -120 / -143 (-118) | -121 / -141 (-121) |
| 108 | -100 / -123 (-113) | -100 / -121 (-116) |
| 111 | -103 / -126 (-109) | -103 / -124 (-113) |
| 113 | -95 / -122 (-102) | -87 / -109 (-102) |
| 116 | -28 / -125 (-28) | -28 / -125 (-28) |
| 120 | -3 / -99 (-3) | -3 / -99 (-3) |
| 124 | -5 / -101 (-5) | -5 / -101 (-5) |
| 127 | -8 / -106 (-8) | -8 / -106 (-8) |

### Filter Mode LP, 0-5 kHz

| Wave, Mode, Cutoff, Resonance | Drive 0 | Drive 48 | Drive 96 | Drive 120 |
| :-- | --: | --: | --: | --: |
| Saw, LP, 16, 0 | -48 / -117 (-57) | -57 / -118 (-57) | -58 / -118 (-59) | -59 / -120 (-63) |
| Saw, LP, 64, 0 | -75 / -100 (-75) | -75 / -100 (-75) | -75 / -101 (-76) | -76 / -104 (-76) |
| Saw, LP, 64, 120 | -77 / -87 (-77) | -75 / -95 (-74) | -75 / -103 (-73) | -77 / -106 (-77) |
| Saw, LP, 100, 0 | -68 / -91 (-68) | -68 / -91 (-68) | -69 / -92 (-69) | -69 / -94 (-66) |
| Saw, LP, 100, 120 | -58 / -77 (-57) | -56 / -80 (-56) | -65 / -92 (-55) | -67 / -96 (-49) |
| Saw, LP, 120, 0 | -67 / -90 (-67) | -67 / -90 (-67) | -67 / -90 (-67) | -68 / -91 (-67) |
| Saw, LP, 120, 120 | -69 / -95 (-69) | -69 / -95 (-68) | -67 / -94 (-61) | -59 / -87 (-52) |
| Saw, LP, 127, 0 | -67 / -90 (-67) | -67 / -90 (-67) | -67 / -90 (-67) | -68 / -91 (-67) |
| Saw, LP, 127, 120 | -67 / -95 (-67) | -67 / -95 (-67) | -62 / -87 (-67) | -57 / -84 (-61) |
| Pls (Morph 127), LP, 16, 0 | -55 / -112 (-56) | -56 / -112 (-57) | -58 / -113 (-61) | -61 / -117 (-67) |
| Pls (Morph 127), LP, 64, 0 | -74 / -94 (-74) | -75 / -94 (-75) | -76 / -97 (-76) | -78 / -101 (-77) |
| Pls (Morph 127), LP, 64, 120 | -76 / -84 (-75) | -73 / -92 (-72) | -76 / -100 (-76) | -78 / -104 (-77) |
| Pls (Morph 127), LP, 100, 0 | -68 / -85 (-68) | -68 / -85 (-68) | -69 / -88 (-66) | -70 / -92 (-57) |
| Pls (Morph 127), LP, 100, 120 | -56 / -72 (-56) | -57 / -78 (-57) | -67 / -90 (-49) | -58 / -83 (-49) |
| Pls (Morph 127), LP, 120, 0 | -67 / -84 (-67) | -67 / -84 (-67) | -67 / -85 (-67) | -67 / -86 (-59) |
| Pls (Morph 127), LP, 120, 120 | -68 / -89 (-68) | -68 / -89 (-67) | -58 / -80 (-52) | -54 / -76 (-46) |
| Pls (Morph 127), LP, 127, 0 | -67 / -84 (-67) | -67 / -84 (-67) | -67 / -85 (-67) | -56 / -74 (-56) |
| Pls (Morph 127), LP, 127, 120 | -67 / -89 (-67) | -67 / -87 (-67) | -55 / -77 (-60) | -57 / -80 (-60) |
| Sin, LP, 16, 0 | -32 / -123 (-36) | -40 / -134 (-42) | -44 / -138 (-44) | -43 / -138 (-44) |
| Sin, LP, 64, 0 | -75 / -117 (-76) | -76 / -117 (-76) | -76 / -118 (-76) | -76 / -120 (-78) |
| Sin, LP, 64, 120 | -87 / -111 (-87) | -90 / -114 (-91) | -94 / -119 (-95) | -95 / -122 (-94) |
| Sin, LP, 100, 0 | -88 / -110 (-88) | -89 / -111 (-88) | -89 / -111 (-89) | -89 / -113 (-89) |
| Sin, LP, 100, 120 | -68 / -94 (-68) | -71 / -97 (-69) | -81 / -108 (-71) | -85 / -112 (-73) |
| Sin, LP, 120, 0 | -88 / -110 (-88) | -88 / -110 (-88) | -88 / -110 (-88) | -88 / -110 (-88) |
| Sin, LP, 120, 120 | -88 / -115 (-88) | -88 / -115 (-88) | -88 / -115 (-88) | -88 / -115 (-88) |
| Sin, LP, 127, 0 | -88 / -110 (-88) | -88 / -110 (-88) | -88 / -110 (-88) | -88 / -110 (-88) |
| Sin, LP, 127, 120 | -88 / -115 (-88) | -88 / -115 (-88) | -88 / -115 (-88) | -88 / -115 (-88) |

### Filter Mode LP, 12-24 kHz

| Wave, Mode, Cutoff, Resonance | Drive 0 | Drive 48 | Drive 96 | Drive 120 |
| :-- | --: | --: | --: | --: |
| Saw, LP, 16, 0 | -74 / -147 (-74) | -74 / -147 (-74) | -74 / -147 (-74) | -74 / -147 (-74) |
| Saw, LP, 64, 0 | -119 / -145 (-119) | -119 / -146 (-118) | -118 / -146 (-117) | -117 / -146 (-115) |
| Saw, LP, 64, 120 | -130 / -143 (-129) | -124 / -146 (-123) | -118 / -147 (-119) | -116 / -147 (-115) |
| Saw, LP, 100, 0 | -97 / -120 (-97) | -97 / -120 (-97) | -96 / -120 (-93) | -91 / -117 (-81) |
| Saw, LP, 100, 120 | -108 / -125 (-107) | -102 / -125 (-101) | -90 / -118 (-76) | -75 / -104 (-70) |
| Saw, LP, 120, 0 | -75 / -98 (-75) | -75 / -98 (-75) | -73 / -96 (-72) | -64 / -88 (-62) |
| Saw, LP, 120, 120 | -49 / -74 (-50) | -51 / -76 (-52) | -46 / -72 (-41) | -47 / -75 (-34) |
| Saw, LP, 127, 0 | -65 / -88 (-65) | -65 / -88 (-65) | -65 / -88 (-65) | -55 / -79 (-65) |
| Saw, LP, 127, 120 | -42 / -70 (-42) | -42 / -70 (-42) | -41 / -69 (-42) | -28 / -55 (-27) |
| Pls (Morph 127), LP, 16, 0 | -79 / -147 (-79) | -79 / -147 (-79) | -79 / -147 (-79) | -79 / -147 (-79) |
| Pls (Morph 127), LP, 64, 0 | -123 / -143 (-123) | -123 / -144 (-122) | -121 / -145 (-119) | -119 / -145 (-116) |
| Pls (Morph 127), LP, 64, 120 | -128 / -136 (-129) | -125 / -145 (-125) | -122 / -146 (-120) | -118 / -146 (-116) |
| Pls (Morph 127), LP, 100, 0 | -96 / -114 (-96) | -96 / -114 (-96) | -92 / -112 (-80) | -81 / -102 (-75) |
| Pls (Morph 127), LP, 100, 120 | -59 / -69 (-47) | -98 / -118 (-94) | -76 / -99 (-69) | -66 / -90 (-70) |
| Pls (Morph 127), LP, 120, 0 | -75 / -92 (-75) | -74 / -92 (-74) | -65 / -83 (-62) | -58 / -76 (-60) |
| Pls (Morph 127), LP, 120, 120 | -49 / -69 (-50) | -52 / -71 (-50) | -42 / -64 (-33) | -27 / -49 (-25) |
| Pls (Morph 127), LP, 127, 0 | -65 / -82 (-65) | -65 / -82 (-65) | -56 / -74 (-65) | -49 / -67 (-43) |
| Pls (Morph 127), LP, 127, 120 | -42 / -64 (-42) | -41 / -64 (-42) | -30 / -51 (-29) | -27 / -50 (-25) |
| Sin, LP, 16, 0 | -53 / -147 (-53) | -53 / -147 (-53) | -53 / -147 (-53) | -53 / -147 (-53) |
| Sin, LP, 64, 0 | -101 / -146 (-101) | -101 / -146 (-101) | -101 / -146 (-101) | -101 / -147 (-101) |
| Sin, LP, 64, 120 | -122 / -145 (-123) | -122 / -146 (-124) | -122 / -146 (-121) | -118 / -147 (-116) |
| Sin, LP, 100, 0 | -116 / -138 (-116) | -116 / -138 (-116) | -115 / -138 (-116) | -114 / -138 (-116) |
| Sin, LP, 100, 120 | -115 / -141 (-116) | -115 / -141 (-115) | -115 / -141 (-116) | -95 / -121 (-106) |
| Sin, LP, 120, 0 | -94 / -116 (-94) | -94 / -116 (-94) | -94 / -116 (-94) | -94 / -116 (-94) |
| Sin, LP, 120, 120 | -65 / -92 (-65) | -65 / -92 (-65) | -69 / -95 (-65) | -73 / -100 (-65) |
| Sin, LP, 127, 0 | -88 / -110 (-88) | -88 / -110 (-88) | -88 / -110 (-88) | -88 / -110 (-88) |
| Sin, LP, 127, 120 | -69 / -95 (-68) | -69 / -95 (-68) | -69 / -96 (-69) | -71 / -98 (-69) |

### Filter Mode HP and BP, 0-5 kHz

| Wave, Mode, Cutoff, Resonance | Drive 0 | Drive 48 | Drive 96 | Drive 120 |
| :-- | --: | --: | --: | --: |
| Saw, HP, 100, 0 | -56 / -97 (-56) | -56 / -97 (-56) | -56 / -98 (-56) | -57 / -99 (-52) |
| Saw, HP, 100, 120 | -57 / -77 (-57) | -53 / -81 (-54) | -53 / -94 (-48) | -54 / -96 (-43) |
| Saw, HP, 127, 0 | -77 / -138 (-77) | -77 / -138 (-77) | -77 / -139 (-77) | -77 / -137 (-76) |
| Saw, HP, 127, 120 | -85 / -143 (-85) | -85 / -137 (-85) | -84 / -121 (-84) | -70 / -105 (-65) |
| Saw, BP, 100, 0 | -55 / -96 (-55) | -55 / -96 (-55) | -56 / -97 (-56) | -59 / -98 (-55) |
| Saw, BP, 100, 120 | -57 / -77 (-57) | -53 / -81 (-54) | -54 / -94 (-48) | -59 / -98 (-42) |
| Saw, BP, 127, 0 | -61 / -116 (-61) | -61 / -116 (-61) | -62 / -116 (-61) | -61 / -114 (-61) |
| Saw, BP, 127, 120 | -66 / -121 (-66) | -66 / -114 (-66) | -65 / -99 (-66) | -46 / -80 (-42) |

### Filter Mode HP and BP, 12-24 kHz

| Wave, Mode, Cutoff, Resonance | Drive 0 | Drive 48 | Drive 96 | Drive 120 |
| :-- | --: | --: | --: | --: |
| Saw, HP, 100, 0 | -42 / -84 (-42) | -42 / -84 (-42) | -42 / -84 (-41) | -41 / -83 (-37) |
| Saw, HP, 100, 120 | -69 / -89 (-68) | -61 / -89 (-61) | -48 / -88 (-51) | -45 / -87 (-47) |
| Saw, HP, 127, 0 | -24 / -86 (-24) | -24 / -86 (-24) | -24 / -85 (-24) | -21 / -79 (-24) |
| Saw, HP, 127, 120 | -12 / -70 (-12) | -12 / -70 (-12) | -11 / -68 (-12) | -10 / -55 (-12) |
| Saw, BP, 100, 0 | -65 / -106 (-65) | -65 / -106 (-65) | -65 / -106 (-63) | -65 / -101 (-52) |
| Saw, BP, 100, 120 | -90 / -110 (-90) | -83 / -110 (-82) | -69 / -107 (-55) | -54 / -90 (-46) |
| Saw, BP, 127, 0 | -35 / -89 (-35) | -35 / -89 (-35) | -34 / -89 (-35) | -32 / -83 (-35) |
| Saw, BP, 127, 120 | -15 / -70 (-15) | -15 / -70 (-15) | -14 / -69 (-15) | -13 / -55 (-15) |

### Distortion (FX Routing Dst; Filter Mode LP, Drive 0), 0-5 kHz

| Wave, Cutoff, Resonance | Distortion 0 | Distortion 48 | Distortion 96 | Distortion 120 | Distortion 127 |
| :-- | --: | --: | --: | --: | --: |
| Saw, 127, 0 | -67 / -90 (-67) | -67 / -90 (-67) | -70 / -92 (-70) | -54 / -73 (-54) | -52 / -71 (-52) |
| Saw, 127, 120 | -67 / -95 (-67) | -67 / -95 (-67) | -44 / -68 (-39) | -35 / -56 (-34) | -34 / -54 (-33) |
| Saw, 100, 0 | -68 / -91 (-68) | -68 / -91 (-68) | -69 / -91 (-69) | -71 / -90 (-71) | -71 / -89 (-71) |
| Saw, 100, 120 | -58 / -77 (-57) | -58 / -76 (-57) | -58 / -79 (-58) | -57 / -74 (-57) | -56 / -71 (-55) |
| Sin, 127, 0 | -88 / -110 (-88) | -88 / -109 (-88) | -89 / -110 (-89) | -86 / -105 (-86) | -85 / -104 (-85) |
| Sin, 127, 120 | -88 / -115 (-88) | -88 / -114 (-88) | -88 / -114 (-88) | -89 / -109 (-88) | -88 / -108 (-86) |
| Sin, 100, 0 | -88 / -110 (-88) | -88 / -110 (-88) | -89 / -110 (-89) | -86 / -105 (-86) | -87 / -106 (-87) |
| Sin, 100, 120 | -68 / -94 (-68) | -68 / -94 (-68) | -69 / -94 (-69) | -71 / -91 (-71) | -71 / -91 (-71) |

### Distortion (FX Routing Dst; Filter Mode LP, Drive 0), 12-24 kHz

| Wave, Cutoff, Resonance | Distortion 0 | Distortion 48 | Distortion 96 | Distortion 120 | Distortion 127 |
| :-- | --: | --: | --: | --: | --: |
| Saw, 127, 0 | -65 / -88 (-65) | -68 / -91 (-68) | -58 / -80 (-58) | -47 / -66 (-47) | -46 / -65 (-46) |
| Saw, 127, 120 | -42 / -70 (-42) | -45 / -73 (-45) | -49 / -75 (-47) | -39 / -61 (-36) | -37 / -57 (-34) |
| Saw, 100, 0 | -97 / -120 (-97) | -99 / -122 (-99) | -81 / -103 (-81) | -66 / -85 (-66) | -66 / -85 (-66) |
| Saw, 100, 120 | -108 / -125 (-107) | -69 / -82 (-65) | -42 / -61 (-40) | -35 / -52 (-35) | -35 / -51 (-35) |
| Sin, 127, 0 | -88 / -110 (-88) | -91 / -112 (-91) | -80 / -101 (-80) | -65 / -84 (-65) | -59 / -78 (-59) |
| Sin, 127, 120 | -69 / -95 (-68) | -72 / -98 (-72) | -75 / -101 (-75) | -74 / -94 (-72) | -73 / -93 (-69) |
| Sin, 100, 0 | -116 / -138 (-116) | -118 / -139 (-118) | -80 / -101 (-80) | -66 / -85 (-66) | -60 / -79 (-60) |
| Sin, 100, 120 | -115 / -141 (-116) | -117 / -142 (-117) | -86 / -109 (-77) | -76 / -96 (-63) | -67 / -87 (-60) |
