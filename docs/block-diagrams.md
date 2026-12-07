# Digital Synth PRA32-U2 Block Diagrams

- <https://github.com/risgk/digital-synth-pra32-u2>

The diagrams of the Osc, the Filter, the FX (Distortion FX, Chorus FX, Delay FX, and Reverb), the Output Compressor, and PRA32-U2/M,
and the graphs of the Wave Tables.
For the whole synthesizer, see [Synthesizer Block Diagram](../README.md#synthesizer-block-diagram) in README.md.
Solid arrows carry audio (thick ones the stereo audio, L / R), dashed arrows carry control.


## Osc

The oscillators of one voice: Osc 1 with the Sub Osc, Osc 2, and the mixer, which feed the Filter.
The pitch goes from the left to the right, with each block added to it.

```mermaid
flowchart LR
    NOTE([Note]) --> PORT["Portamento"]
    PORT --> PT["Pitch Bend<br/>Coarse Tune, Fine Tune<br/>Stretch Tune"]
    PT --> P1["EG / LFO Mod<br/>Dst: P"]
    PT --> P2["EG / LFO Mod<br/>Dst: P, 2P<br/>Osc 2 Coarse, Pitch"]
    P1 -.-> O1["Osc 1<br/>Saw / Sqr / Tri / Sin / WT / Pls"]
    P2 -.-> O2["Osc 2<br/>Saw / Sqr / Tri / Sin / RM / Noise"]
    DR["Osc/Filter Drift<br/>each oscillator"] -.-> O1 & O2
    SH["Osc 1 Shape<br/>EG / LFO Mod, Dst: 1S"] -.-> O1
    MO["Osc 1 Morph<br/>EG / LFO Mod, Dst: 1M"] -.-> O1
    O1 -.->|"phase / 2"| SUB["Sub Osc<br/>Sine, 1 oct down"]
    O1 --> G1["× Osc 1 level"]
    O1 -.->|"RM"| O2
    O2 --> G2["× Osc 2 level"]
    MIX["Mixer Osc Mix<br/>equal-power crossfade"] -.-> G1 & G2
    SUB --> NS["Mixer Noise/Sub Osc<br/>−: Noise, +: Sub Osc"]
    NG([Noise Gen]) --> NS
    NG --> O2
    DNG([Drift Noise Gen<br/>its own]) -.-> DR
    G1 --> SUM((Σ))
    G2 --> SUM
    NS --> SUM
    SUM --> OUT([to the Filter])
```

- The pitch is followed by the frequency of each oscillator, by the linear interpolation of a
  table, and the wave tables are band-limited (mipmapped) by the pitch, so that the waves do
  not alias
- Osc 2 RM (Ring Mod) is Osc 1 (as it sounds, without the Sub Osc and the Noise) times the Sine
  of Osc 2, the sidebands at n f1 + f2 and |n f1 - f2|; not band-limited, as the FM of the Osc 1 Sin
  (by design): the upper sidebands above about 28 kHz fold back below 20 kHz, with Osc 2 above about 5 kHz
  for an Osc 1 rich in harmonics (e.g. Saw), but only above about 28 kHz less f1 for Osc 1 Sin
- The Sub Osc is a sine wave read at half the phase of Osc 1, so that it stays locked to Osc 1
  one octave below; the Mixer Noise/Sub Osc sets the level of the Sub Osc on the plus side, and
  of the noise on the minus side, apart from the Mixer Osc Mix
- The Osc/Filter Drift drifts the frequency of each oscillator (and the Filter Cutoff of each
  voice by the same amount) by a slow random signal, a low-passed noise of a generator of its own;
  it starts from a random value (the same at every start), and goes back to it at All Sound Off

How each Osc 1 Wave is made, and what the Osc 1 Shape and the Osc 1 Morph do:

| Osc 1 Wave | Made of | Osc 1 Shape | Osc 1 Morph |
| ---------- | ------- | ----------- | ----------- |
| Saw | A Saw, and a Multi Saw (7 Saws, detuned) | The detune of the Multi Saw | The mix of the Saw and the Multi Saw |
| Sqr | A Square, and a Sync Square (16 Saws, alternately added and subtracted at shifted phases) | The pitch of the Sync Square | The mix of the Square and the Sync Square |
| Tri | A Triangle, and a Folded Triangle (a Triangle of the gain times the frequency, whose phase follows the Triangle, and so turns back at its peaks) | The gain of the fold (x1 to x9) | The mix of the Triangle and the Folded Triangle |
| Sin | A Sine (the carrier), whose phase is modulated by another Sine (the modulator) | The modulation depth | The frequency ratio of the modulator |
| WT | 16 Saws, alternately added and subtracted at the phases in a wave table | The position in the wave table | The wave table |
| Pls | A Saw, and a second Saw at a shifted phase, added or subtracted (a subtracted one makes a pulse) | The phase of the second Saw (the pulse width) | The level of the second Saw (−100% to +100%) |

The fold of Tri: folding at +1 and -1 is itself a Triangle of the input (a period of 4), so the Triangle x folded by a gain g
is the Triangle read at the phase g x / 4, which turns back at each peak of x (a reverse sync); the Triangle Wave tables
band-limit the folds, and only the 2 turns a period are corrected (the polyBLAMP, and the 3rd derivative), 2x oversampled
(taken back by a half-band filter), so that the corrections hold with the gain times the frequency up to 18 kHz (since v3.28.0; 12 kHz before)


## Filter

A zero-delay feedback state variable filter. The band pass integrator leaks, more and more as
the band pass bends into a soft clip curve (ceiling 8.0), and that is what holds the resonance
down; at small levels the leak is next to nothing, so the pass band passes nearly clean. The
loop equation, leak included, is solved every sample by the one-step simplified Newton method
(the chord method, with the slope held at the linear part) from the linear solution,
which needs no division and lands close to the root. The leak's rate is fixed in time, so the sound
does not change with the sampling rate. The low pass integrator leaks too (since v3.25.0), by the
same curve with a bias that grows with the level the Drive brings into the loop ((gain - 1) / 64,
0 at the Drive 0, 0.48 at 120: the 2nd harmonic about 6 dB below the 3rd; (gain - 1) / 16 in v3.25.0, the 2nd as much as the 3rd), at a step in proportion to the cutoff (4 * g, as what the
integrator takes in, so that it saturates about the same at any cutoff up to about 1.9 kHz, as the OTA of an analog
filter does: at a fixed step it would be far stronger at a low cutoff), so that it saturates as
Filter Drive goes up (next to nothing at 0): within the integrator, what the leak adds
(mostly the 2nd and 3rd harmonics of the low pass, already rounded off by the cutoff) comes out integrated,
rolled off by the cutoff again, which keeps the aliasing low, and it fades down to a quarter at a high cutoff as
the self-oscillation fades out (to 0 before v3.27.0; kappa raised to make up for what it takes out of the self-oscillation).
Above about 1.9 kHz (Cutoff 87), the step is held at 0.5 (the step of the leak of the band pass), so the saturation gets milder
as the cutoff goes up from there (the step a half of 4 * g at 4 kHz, Cutoff 99), before the fade from f_s / 6 (8 kHz).
At a low cutoff, the step is small (0.0034 at Cutoff 0), and what it rounds stays far below the output
(the inharmonic part -118 dBFS or lower at Cutoff 0-16, with any Drive).
Both states have a clamp at 16 as a guard that ordinary use never reaches. The curve is biased by 1/4 (and a little more with the
Drive, an eighth of the low pass's, 0.5 at most, since v3.25.0), so that the leak adds even
harmonics as the band pass is driven (at a high Resonance or near the cutoff), with its
small-signal gain made up for, so that the resonance is kept; a DC blocker on the output
removes the DC that comes with it. The output clip comes last, a soft clip (linear up to 0.75, a knee
to 1.0 at 1.25; since v3.25.0, a hard clip at +-1.0 before): the Oscs stay below 0.75, but the
resonance of a loud input with many partials near the cutoff (e.g. a chord of M Saw Pad at the
Resonance 108-118) and the peaks of the Noise at a high Resonance do reach it. Above the Filter
Resonance 122, k turns negative and the loop oscillates. Filter Drive multiplies the input by
2^(value / 24), 1.0 at 0, 4.0 at 48, and 32.0 at 120, held there to 127 (since v3.25.0; 39.2 at 127 before),
which drives the loop and its leaks harder, and divides
what leaves the loop by the same ahead of the output clip, so that the level stays and the Drive
changes the tone (the low pass saturating, and the resonant peak held down); the Presets are at 0 (1.0). With it, the output is lowered by the
Resonance above 96 (-6.7 dB at 122, and -10.4 dB at 127, where the self-oscillation, 1.0 in the
loop, comes out at 0.3), so that a high Resonance is about as loud as 96, while the loop is as
it was. The ceiling and the bias were 4.0 and 1/8 before v3.25.0: twice as wide now, the same
shape, so the band pass goes twice as high before the leak holds it down (the resonance of a loud
input stands out more), and the self-oscillation, by the same k, has the same pitch and tone,
twice as high in the loop and as loud out of the Filter as before.

The two leaks differ on purpose, as they do different jobs. The leak of the band pass holds the resonance and the
self-oscillation down, as a limiter (e.g. diodes) across the capacitor of an analog filter, whose time constant does not
follow the cutoff: its rate fixed in time keeps the self-oscillation steady and the loop light (a shift at 48 kHz), and it
bends sooner the lower the cutoff (about 6 dB more of the harmonics an octave down: a resonant bass at a low cutoff gets a
little rough). The leak of the low pass makes the tone of the Drive, as the saturation of the OTAs whose gain sets the
cutoff, in proportion to it, so that the Drive sounds about the same at any cutoff up to about 1.9 kHz (at the fixed rate of the band pass, it
would be far stronger at a low cutoff, the level and the tone changing with the cutoff, and fold back more).

```mermaid
flowchart LR
    IN([Input]) --> DRV["× Drive<br/>2^(value / 24), 1.0 at 0"]
    DRV --> SUM((Σ))
    SUM -->|HP| I1["Integrator 1<br/>BP, state s1"]
    I1 -->|BP| I2["Integrator 2<br/>LP, state s2"]
    SUM -->|HP| MS["Filter Mode<br/>LP / BR / HP / BP, crossfaded"]
    I1 -->|BP| MS
    I2 -->|LP| MS
    MS --> DC["DC blocker<br/>7.5 Hz"]
    DC --> DIV["÷ Drive<br/>× level by the Resonance"]
    DIV --> OC["Output clip<br/>soft, linear up to 0.75"]
    OC --> OUT([Output])
    SC["Nonlinear leak<br/>biased 1/4, ceiling 8.0, one-step simplified Newton"] -.- I1
    L2["Nonlinear leak (since v3.25.0)<br/>biased by the Drive, step 4g (0.5 at most),<br/>faded to 1/4 at a high cutoff"] -.- I2
    I1 -->|"−k·BP"| SUM
    I2 -->|"−LP"| SUM
    classDef nl fill:#FAECE7,stroke:#D85A30,color:#712B13
    class SC,L2,OC nl
```

The same structure redrawn as an op-amp integrator filter. The asymmetric diode pairs stand for
the biased nonlinear leaks (the one across C2, since v3.25.0, for the saturation of the low pass by the Drive), the coupling capacitor for the DC blocker, and the output clipper for the
output clip. It is an interpretation, not a reproduction of an actual circuit.

```mermaid
flowchart LR
    IN([Input]) --> IA["Input amp<br/>gain = Drive"]
    IA --> A1["Summing amp Σ"]
    A1 -->|HP| A2["Integrator ∫<br/>C1"]
    D["Diode pair<br/>asymmetric"] -.-|across C1| A2
    A2 -->|BP| A3["Integrator ∫<br/>C2"]
    D2["Diode pair<br/>biased by the Drive, scaled by the cutoff"] -.-|across C2| A3
    A1 -->|HP| MS["Filter Mode<br/>LP / BR / HP / BP, crossfaded"]
    A2 -->|BP| MS
    A3 -->|LP| MS
    MS --> CC["Coupling capacitor"]
    CC --> OA["Attenuator<br/>1 / Drive, lower at a high Resonance"]
    OA --> LIM["Output clipper"]
    LIM --> OUT([Output])
    A2 -->|"R/k (resonance)"| A1
    A3 -->|R| A1
    classDef nl fill:#FAECE7,stroke:#D85A30,color:#712B13
    class D,D2,LIM nl
```


## Distortion FX

At the head of the FX, for the synths whose FX Routing is Dst: the input is driven by
2^(value / 24), x 1 at 0 to x 32 at 120 (and x 39.2 at 127), into a curve that is a straight line up to 1.0 (full
scale) and a quadratic shoulder that lands on 2.0 at 3.0 (below zero, a shorter one that lands on
-1.5 at -2.0, so that even harmonics are added too), each side (L and R) on its own, and is taken
back down by 15/16 of the drive in dB up to 96 (x 16), and by as much as there above it, so that the level stays within about 2 dB as the drive
goes up (a little up halfway, and a little down where it saturates hard). The curve's part beyond the straight line goes through
first-order antiderivative anti-aliasing (ADAA), so a sample that reaches no shoulder passes
exactly, and the aliasing past it is lower, and its DC (from the shoulders not symmetric) is
taken off. After the curve, a 1-pole low pass (the tone) takes the edge off the harmonics, more
with more drive: none at 0, about 10 kHz at 64, and 5 kHz at 127. What comes out goes on to the
Chorus FX, with the input of FX Routing Cho.

```mermaid
flowchart LR
    IN([Input L / R<br/>FX Routing Dst]) ==> G["× Drive<br/>2^(value / 24)"]
    G ==> SC["Soft clip, ADAA<br/>linear up to 1.0,<br/>2.0 at 3.0, -1.5 at -2.0<br/>each side"]
    SC ==> T["Tone<br/>Low pass 1-pole<br/>none to 5 kHz"]
    T ==> M["× Drive^(−15/16)"]
    M ==> S((Σ))
    CHO([Input L / R<br/>FX Routing Cho]) ==> S
    S ==> OUT([To the Chorus FX])
    classDef nl fill:#FAECE7,stroke:#D85A30,color:#712B13
    class SC nl
```


## Chorus FX

A stereo chorus: the input is sent at the Chorus Level L, and the chorused signal is added to
the input, and the sum is lowered by about 1 / sqrt(1 + L^2) (0.707 at 127, where the two are
equal), so that the level stays about the same as the Chorus Level goes up, as the two are
nearly uncorrelated. Each side goes through a gentle low pass filter into a
short delay line of its own. A triangle LFO swings the two delay times in opposite directions
about 5.33 ms (by the Chorus Depth, at the Chorus Rate), so the left and right delayed signals
bend in pitch against each other, and a mono source comes out spread across the stereo field.

```mermaid
flowchart LR
    INL([Input L]) --> SL["× Chorus Level"]
    SL --> FL["Low pass<br/>1-pole"]
    FL --> DL["Delay line L<br/>5.33 ms − LFO"]
    DL --> ML((Σ))
    INL --> ML
    ML --> GL["× 1 / √(1 + L²)"]
    GL --> OUTL([Output L])
    INR([Input R]) --> SR["× Chorus Level"]
    SR --> FR["Low pass<br/>1-pole"]
    FR --> DR["Delay line R<br/>5.33 ms + LFO"]
    DR --> MR((Σ))
    INR --> MR
    MR --> GR["× 1 / √(1 + L²)"]
    GR --> OUTR([Output R])
    LFO["Triangle LFO<br/>Chorus Rate, Chorus Depth"] -.-> DL & DR
```

The delay lines are read between the samples by the 4-point cubic interpolation (since v3.28.0; the linear one before),
which keeps the high frequencies of the delayed signals from wavering as the delay times sweep (about 1 dB at 12 kHz at most; 0 to -3 dB before;
the fixed low pass filter on the delayed signals, about -3 dB at 12 kHz, does not change it),
and the delay times are interpolated over the samples between the control updates, so that the pitch bends smoothly.


## Delay FX

A stereo delay with feedback (Delay Mode: Stereo Delay or Ping Pong Delay), used as a send
effect: the input is sent at the Delay Level, and the delayed signal is added to the input.
The send joins the delayed signal, and the sum goes through the Delay Feedback gain and a gentle
low pass filter into the delay line, so the first echo comes at the Delay Level times the Delay
Feedback, and each echo after it at the Delay Feedback times the one before.

### Stereo Delay

Each side has a delay line and a loop of its own. The diagram is one side; the other is the same.

```mermaid
flowchart LR
    IN([Input L / R]) ==> S["× Delay Level"]
    S ==> SUM((Σ))
    SUM ==> FB["× Delay Feedback<br/>0 to 0.5"]
    FB ==> LPF["Low pass<br/>1-pole"]
    LPF ==> DL["Delay line<br/>Delay Time, up to 340 ms"]
    DL ==> SUM
    DL ==> M((Σ))
    IN ==> M
    M ==> OUT([Output L / R])
```

### Ping Pong Delay

The two sides are sent together, as mono, into the left delay line, which feeds the right one,
which feeds the left one again, so the echoes go back and forth between the left and the right.

```mermaid
flowchart LR
    INL([Input L]) --> SL["× Delay Level"]
    INR([Input R]) --> SR["× Delay Level"]
    SL --> H["(L + R) × 0.5"]
    SR --> H
    H --> SUML((Σ))
    SUML --> FBL["× Delay Feedback"]
    FBL --> LPFL["Low pass<br/>1-pole"]
    LPFL --> DLL["Delay line L<br/>Delay Time"]
    DLL --> FBR["× Delay Feedback"]
    FBR --> LPFR["Low pass<br/>1-pole"]
    LPFR --> DLR["Delay line R<br/>Delay Time"]
    DLR --> SUML
    DLL --> ML((Σ))
    INL --> ML
    ML --> OUTL([Output L])
    DLR --> MR((Σ))
    INR --> MR
    MR --> OUTR([Output R])
```

The delay lines are read between two samples (linear interpolation). When the Delay Time is
changed, the read position follows it at a limited speed, which bends the pitch of the echoes
(within +/-25%), as on a tape delay.


## Reverb

A feedback delay network (FDN) reverb (Delay Mode: Reverb), which reuses the delay lines of the
Delay FX (no extra RAM). It is a send effect as the Delay FX is, and the Delay Level, the Delay
Time, and the Delay Feedback work as they do for the Delay FX: the same values give about the
same length and loudness of the tail.

```mermaid
flowchart LR
    IN([Input L / R]) ==> S["× Delay Level<br/>× Delay Feedback"]
    S ==> AP["Input allpass × 2<br/>each side"]
    AP ==> SUM((Σ))
    SUM -->|"L to line 0, R to line 1"| LN["4 delay lines<br/>Delay Time / 3, and<br/>219, 187, 157 / 256 of it"]
    LN --> H["4 × 4 Hadamard"]
    H --> G["× Decay<br/>each line"]
    G --> LPF["Low pass<br/>1-pole, each line"]
    LPF --> LA["Loop allpass<br/>each line"]
    LA --> SUM
    LN --> OM["Output mix<br/>L: (line 0 + line 3) × 17/16<br/>R: (line 1 − line 2) × 17/16"]
    OM ==> M((Σ))
    IN ==> M
    M ==> OUT([Output L / R])
```

- It runs at half the sampling rate (24 kHz), every other sample, to halve its processing time:
  the input is the average of two samples, and the output is interpolated between the last two
  results; the lengths above are in 24 kHz samples
- Input diffusion: 2 Schroeder allpasses per side (gain 0.75; 113 and 83 samples for the left, 109
  and 89 for the right), which smear the input so that the tail starts dense; the right side is
  slightly detuned from the left, for decorrelation
- The 4 lines are mixed by an orthonormal Hadamard matrix (additions and subtractions only)
- Size: the line 0 is 1/3 of the Delay Time (the first reflection is a triplet of the delay),
  and the lines 1-3 are 219/256, 187/256, and 157/256 of it; when the Delay Time is changed,
  the lengths follow it slowly (within +/-3% of the pitch), read between two samples
- Decay: each line's gain is set so that the tail falls by the Delay Feedback / 256 over each
  1.5 x Delay Time, so that it sounds about as long as the Delay's echoes
- Damping: a light 1-pole low pass filter in each feedback path, so that the high frequencies
  decay about as fast as the Delay's echoes do
- Loop diffusion: a short allpass (gain 0.5; 73, 89, 107, and 127 samples) in each feedback path, lossless, which multiplies
  the echo density on every pass; the input is added after it, so that the first reflection stays
  in place
- Switching to or from the Reverb, which uses the delay lines differently, fades the wet signal
  out, and clears the delay lines before fading it in again


## Output Compressor

A feed-forward peak compressor for the final output, which also works as the limiter, followed by
the soft clip; always on. The input of FX Routing Dry is not compressed (or limited), but is delayed,
lowered by the output gain, and clipped with the output.

```mermaid
flowchart LR
    IN([Input L / R<br/>from the Delay FX<br/>and FX Routing Comp]) ==> DLY["Delay<br/>1 ms (look-ahead)"]
    DLY ==> VCA["× Gain"]
    VCA ==> SUM((Σ))
    DRY([Input L / R<br/>FX Routing Dry]) ==> DD["Delay<br/>1 ms"]
    DD ==> OG["× 0.75<br/>-2.5 dB"]
    OG ==> SUM
    SUM ==> SC["Soft clip<br/>linear up to 0.75, ceiling 1.0"]
    SC ==> OUT([Audio Out L / R])
    IN ==> PK["Peak<br/>max of |L| and |R|,<br/>held over 25-50 ms"]
    PK -.-> ENV["Envelope<br/>attack 1 ms, release 100 ms"]
    ENV -.-> GT["Gain table<br/>2:1 above -6 dB (soft knee -9 to -3 dB),<br/>ceiling at 1.0, × 0.75"]
    GT -.-> VCA
    classDef nl fill:#FAECE7,stroke:#D85A30,color:#712B13
    class SC nl
```

- The peak of both sides is held over the last 25-50 ms (in 2 blocks of 25 ms), which covers the
  look-ahead time, so that the gain is lowered before the peak comes out, and the left and the right
  are lowered together (the stereo image is kept); it is longer than a cycle of a note down to
  20 Hz, so that the envelope does not fall between the crests of a held note, and the gain does
  not waver at its pitch
- The gain is looked up in a table, by the envelope in a pseudo-logarithmic scale; it holds the
  soft-knee compression (2:1 above -6 dB at its input, with a soft knee from -9 dB to -3 dB), the
  ceiling (the peaks are limited to 1.0 at its input, reached at +6 dB), and the output gain
  (x 0.75, -2.5 dB); the table covers the envelope up to +24 dB, about the largest peak the Voices,
  the Chorus, and the Delay can reach, and above it, the gain stays at the last entry
- The gain is recalculated once per 4 samples, and interpolated over the samples in between


## PRA32-U2/M

PRA32-U2/M (PRA32-U2 Multi-Timbre Edition) has the Main Synth and 3 Sub Synths. Each synth has its
own program and its own FX Routing (each synth is the same as PRA32-U2 up to the Panner), and the
FX are shared by all synths, with the FX parameters of the Main Synth. The MIDI Channels below
are for the Basic Channel 1 (by default).

```mermaid
flowchart LR
    C1([MIDI Ch 1]) -.-> MS["Main Synth<br/>Poly or Mono"]
    C2([MIDI Ch 2<br/>Voice Group Mode not Off]) -.-> S1["Sub Synth 1<br/>Mono"]
    C3([MIDI Ch 3<br/>Voice Group Mode not Off]) -.-> S2["Sub Synth 2<br/>Mono"]
    C4([MIDI Ch 4<br/>Voice Group Mode not Off]) -.-> S3["Sub Synth 3<br/>Mono"]
    C5([MIDI Ch 5, 6<br/>by Voice Group Mode]) -.-> MS & S1 & S2 & S3
    C16([MIDI Ch 16<br/>Layering, Voice Group Mode not Off]) -.-> MS & S1 & S2 & S3
    MS & S1 & S2 & S3 ==> FR{"FX Routing<br/>of each synth"}
    FR ==>|Dst| DS[Distortion FX] ==> C
    FR ==>|Cho| C[Chorus FX] ==> D[Delay/Reverb FX] ==> OC[Output Compressor] ==> OG["x 0.75<br/>Soft Clip"] ==> AO[Audio Out]
    FR ==>|Dly| D
    FR ==>|Cmp| OC
    FR ==>|Dry| OG
```

- The Sub Synths are processed only while the Main Synth is in the Mono modes (the Main Synth in
  the Poly modes uses the processing time of all of them)
- Voice Group Mode (Control Change #80, of the Main Synth): MIDI Ch 5 and 6 are the Layering or the
  Round Robin of 2-4 synths, and MIDI Ch 16 the Layering of all 4 (none of them while it is Off,
  when MIDI Ch 2-4 are not used either); while the Main Synth is in the Poly modes, the notes of
  a group go only to the Main Synth (none without it, e.g. RR3), and the other messages to all
    - Layering: a Note On (and the other messages) goes to 2 or 4 synths at once; a Program Change
      selects the Program # + 0, + 1, + 2, and + 3 for them, in this order
    - Round Robin: the notes go to the synths in turn
- The outputs of the synths are added together at the inputs of the FX, by the FX Routing of each
  synth


## Wave Table Graphs

![Wave Table Graphs](./images/wave-table-graphs.png)

The source data of the graphs: [wave-table-graphs.ods](./images/wave-table-graphs.ods)
