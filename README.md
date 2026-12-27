# Digital Synth PRA32-U2 v3.29.2

- 2026-12-25 ISGK Instruments
- <https://github.com/risgk/digital-synth-pra32-u2>
- [日本語版 README (抄訳)](./README.ja.md)


## Overview

- **PRA32-U2** is a 4-Voice Polyphonic Synthesizer for Raspberry Pi Pico 2/RP2350
    - Built-in Distortion, Chorus, and Delay/Reverb FX, followed by the Output Compressor (which also works as the limiter)
    - Controlled by MIDI -- PRA32-U2 is a MIDI sound module
    - Can write the parameters to the user programs and the flash
    - PRA32-U2 started as the successor to PRA32-U (for Raspberry Pi Pico/RP2040), and has since become a different synthesizer
- An **I2S DAC** hardware (e.g. Pimoroni Pico Audio Pack) is required
    - A case for Pico Audio Pack (3D printing data): [Pico Audio Pack Case by YuuichiAkagawa](https://www.thingiverse.com/thing:6404203) (Thingiverse)
- Prebuilt UF2 files (in the "bin" folder): Arduino IDE is not required to use PRA32-U2 without modification
    - Connect Raspberry Pi Pico 2 to a PC while pressing the BOOTSEL button, and copy a UF2 file to the "RP2350" drive
    - PRA32-U2/M (Recommended): "Digital-Synth-PRA32-U2-M-Pimoroni-Pico-Audio-Pack.uf2" is for Raspberry Pi Pico 2 and Pimoroni Pico Audio Pack
        - A superset of PRA32-U2: the Main Synth works the same as PRA32-U2, and the Sub Synths, the Layering, and the Round Robin (by Voice Group Mode) are added (see [PRA32-U2/M](#pra32-u2m-pra32-u2-multi-timbre-edition))
        - NOTE: It also responds to MIDI Channels 2-5 and 16 (by default, by Voice Group Mode RR3 of the presets; 6 too by Ly2 and RR2); with Voice Group Mode Off (a parameter of the programs of the Main Synth), only Channel 1 (see below); use PRA32-U2 if these channels are used for other devices
    - PRA32-U2/M/P Headless: "Digital-Synth-PRA32-U2-M-P-Headless-Pimoroni-Pico-Audio-Pack.uf2", PRA32-U2/M with the Step Sequencer and the Panel Parameters
      ([PRA32-U2/P Headless](./README-PRA32-U2-P.md#pra32-u2p-headless)), e.g. from "Panel & Step Sequencer" of PRA32-U2 Editor
        - NOTE: It also responds to the Control Changes, the Note Ons (Seq Transpose and Seq Pitch Ofst), Pitch Bend, and the Pressures on MIDI Channel 15 (the Panel Channel, by default)
    - PRA32-U2: "Digital-Synth-PRA32-U2-Pimoroni-Pico-Audio-Pack.uf2" is for Raspberry Pi Pico 2 and Pimoroni Pico Audio Pack
- Modifiable with Arduino IDE and Arduino-Pico (by Earle F. Philhower, III): see [Modification Guide](./docs/modification-guide.md) (e.g. for other I2S DACs, PWM Audio, or the panel)
- Optional: **[PRA32-U2/P](./README-PRA32-U2-P.md)** (PRA32-U2 with Panel) and **PRA32-U2/M/P** (PRA32-U2 Multi-Timbre Edition with Panel) can also be configured by adding certain parts
    - Or **[PRA32-U2/P Headless](./README-PRA32-U2-P.md#pra32-u2p-headless)** without the panel: the Step Sequencer by MIDI (e.g. from PRA32-U2 Editor), with no extra parts
- **[PRA32-U2 Native](./PRA32-U2-Native/README.md)**: a software synthesizer (VST3 plugin and standalone application) version of PRA32-U2 for PCs
- **[PRA32-U2 Web](./PRA32-U2-Web/README.md)**: a software synthesizer version of PRA32-U2 that runs in a Web browser, built into PRA32-U2 Editor

![PRA32-U2 (Pico Audio Pack)](./docs/images/pico-audio-pack.jpg)


## Getting Started

1. Plug Raspberry Pi Pico 2 H into Pico Audio Pack, and connect the line output of Pico Audio Pack to an amplifier or an active speaker
2. Copy a UF2 file to Raspberry Pi Pico 2 (see the prebuilt UF2 files above)
3. Connect it to a PC by USB: it appears as a USB MIDI device "PRA32-U2" ("PRA32-U2/M" for PRA32-U2/M, and "PRA32-U2/M/P" for PRA32-U2/M/P Headless)
4. Open [PRA32-U2 Editor](#pra32-u2-editor) in Google Chrome or Microsoft Edge, select "PRA32-U2" in "MIDI Out", and play the Software Keyboard (MIDI Channel 1)


## [Changelog](./CHANGELOG.md)


## [Parameter Guide](./docs/parameter-guide.md)

- See [Main Parameters](./docs/parameter-guide.md#main-parameters) first: the main parameters (and the Preset to start from: see [Programs and Presets](#programs-and-presets))


## [MIDI Implementation Chart](./docs/midi-implementation-chart.md)


## Synthesizer Block Diagram

Thick arrows carry the stereo audio (L / R), from the Panner on.
Each Voice has its own LFO; the LFO of Voice 1 drives all the Voices with LFO Trig Mode Aut, Off, or On,
and the LFO of each Voice drives the Voice with VOn, VOf, or VAu.

```mermaid
graph LR
    subgraph V1[Voice 1]
        V1O1[Osc 1 w/ Sub Osc] --> V1OM[Osc Mixer]
        V1O2[Osc 2] --> V1OM
        V1OM --> V1F[Filter]
        V1F --> V1A[Amp]
        E[EG] -.-> V1O1 & V1O2 & V1F & V1A
        V1AE[Amp EG] -.-> V1A
        L["LFO w/ S/H<br/>(also Voices 2-4 in<br/>Aut / Off / On)"] -.-> V1O1 & V1O2 & V1F
    end
    V1A --> VM[Voice Mixer]
    V2[Voice 2] & V3[Voice 3] & V4[Voice 4] --> VM
    N[Noise Gen]  --> V1O2 & V1OM & V2 & V3 & V4
    N -.-> L
    L -.-> V2 & V3 & V4
    VM --> J1((A))
```

```mermaid
graph LR
    J2((A)) --> P[Panner] ==> FR{FX Routing}
    FR ==>|Dst| DS[Distortion FX] ==> C
    FR ==>|Cho| C[Chorus FX] ==> D[Delay/Reverb FX] ==> OC[Output Compressor] ==> OG["x 0.75<br/>Soft Clip"] ==> AO[Audio Out]
    FR ==>|Dly| D
    FR ==>|Cmp| OC
    FR ==>|Dry| OG
```


## [Block Diagrams and Wave Table Graphs](./docs/block-diagrams.md)

- The diagrams of the Osc, the Filter, the Distortion FX, the Chorus FX, the Delay FX, the Reverb, the Output Compressor, and PRA32-U2/M, and the graphs of the Wave Tables


## [Modification Guide](./docs/modification-guide.md)

- Preparation for Modification (Arduino IDE, Arduino-Pico, and MIDI Library)
- MIDI (USB MIDI Device and UART MIDI) and Audio Output (I2S, Audio Buffer and latency, and PWM Audio) settings
- Simple Circuit for PWM Audio


## [Development](./docs/development.md)

- Notes for changing the code: Debug Print, how it runs on the two cores, keeping the processing time the same (e.g. branchless), the Load Estimate, writing to the flash, and the tools


## Files

- "Digital-Synth-PRA32-U2.ino" is an Arduino sketch for Raspberry Pi Pico/RP2040/RP2350 core
    - Modify `PRA32_U2_MIDI_CH` to change the MIDI Channel (0-based: 0 is MIDI Channel 1)
- "demo/pra32-u2-m-make-wav-file-from-smf.cc" renders a Standard MIDI File to a WAV file on PC, for debugging
  (e.g. "demo/pra32-u2-sample.mid", which "demo/pra32-u2-generate-sample-smf.rb" makes; see [PRA32-U2 Demo](./demo/README.md))
    - GCC (g++) for PC is required
    - "demo/pra32-u2-make-sample-wav-file-cc.bat" makes a sample WAV file from "pra32-u2-sample.mid" (working on Windows)
- "Digital-Synth-PRA32-U2/pra32-u2-generate-*.rb" generates source or header files
    - A Ruby execution environment is required


## PRA32-U2 Editor

- "pra32-u2-editor.html": Editor (MIDI Controller) Application for PRA32-U2, HTML App (Web App)
    - Select the MIDI Channel in "MIDI Ch" (1 by default, `PRA32_U2_MIDI_CH`)
- We recommend using Google Chrome or Microsoft Edge, which implement Web MIDI API
    - Refer to "Web browsers" in [PRA32-U2 Web](./PRA32-U2-Web/README.md) for the other Web browsers (e.g. Safari)
    - Safari (Mac, iPhone, iPad) and all the Web browsers on iPhone and iPad do not support Web MIDI API,
      so PRA32-U2 Editor can be used only with PRA32-U2 Web (Built-in), not with PRA32-U2 or other MIDI devices
- Select "PRA32-U2" (or "PRA32-U2/M", etc.) in the list "MIDI Out"
    - Select "PRA32-U2 Web (Built-in)" to use [PRA32-U2 Web](./PRA32-U2-Web/README.md), without PRA32-U2
        - "PRA32-U2 Web (Built-in, +6 dB)": 6 dB louder, closer to other sounds (the peaks above -2 dBFS rounded off)
            - Without "+6 dB", it sounds as PRA32-U2 does (e.g. to compare with it)
            - With a high Amp Gain, the peaks rounded off can be heard as a little distortion
    - Select "PRA32-U2/M/P Web (Built-in)" (or with "+6 dB") to use PRA32-U2/M (the 4 synths) in PRA32-U2 Web
        - The Basic Channel is 1 at first: select the synth to edit in "MIDI Ch" (see the channels of PRA32-U2/M below; 2-4 with Voice Group Mode not Off, RR3 in the presets)
        - The Main Synth starts with the program #0 and the Sub Synths 1-3 with #1-3, as PRA32-U2/M does;
          the Sub Synths sound only while the Main Synth is not in Poly
    - Nothing is sent when an output is selected (PRA32-U2 Web too): "Send Current" (on the heading of "MIDI") sends the parameters of PRA32-U2 Editor (one set) to the synth of "MIDI Ch"
    - "Get Current" gets the parameters now of the synth of "MIDI Ch" from PRA32-U2/P and PRA32-U2/M/P by MIDI In (see Dump Synth in [README-PRA32-U2-P.md](./README-PRA32-U2-P.md))


### Programs and Presets

- PRA32-U2 Editor sends the parameters to PRA32-U2 as Control Changes; its presets are its own, and PRA32-U2 keeps its own programs (#0-31)
- Program Changes via PRA32-U2 Editor (from "MIDI In" on the MIDI Ch of the Editor; also by CC, CC #112-119 and #111, whatever the value) are not passed to PRA32-U2:
  PRA32-U2 Editor recalls the preset instead, and sends its parameters as Control Changes
    - #0-15: the user presets of PRA32-U2 Editor (stored in the Web browser), not the programs #0-15 of PRA32-U2 (written by Write)
    - #16-31: the factory presets (the same as the programs #16-31 of PRA32-U2)
    - To select the programs of PRA32-U2 itself, send Program Changes to PRA32-U2 directly (without PRA32-U2 Editor),
      or use the Program Change buttons (in "Write & Program Change")
- To make a sound, we recommend starting from the Preset "#19 Plain Poly", rather than "#23 Initial"
    - "#19 Plain Poly" is a plain Saw Wave sound (Osc 1 Wave: Pulse Wave, with Osc 1 Morph: Saw 100%) in Poly, with the FX on (Chorus, and Reverb), while "#23 Initial" is in Mono, with the FX off
    - In "#19 Plain Poly", Osc 1 Morph changes the wave from the Saw: lower to a Pulse, higher to 2 Saws, with the pulse width (or the phase of the 2nd Saw) set by Osc 1 Shape (Osc 1 Shape has no effect while Osc 1 Morph is 64)
    - In both, EG Amp Mod is On: the EG also works as the Amp EG, so the Amp Attack/Decay/Sustain/Release are not used
- Sounds made with PRA32-U2 Editor can be written to PRA32-U2, and recalled later without PRA32-U2 Editor
    1. Write: press a Write button (#0-15, in "Write & Program Change") of PRA32-U2 Editor, to write the current parameters
       to the program of PRA32-U2 (also to the flash, so that they are kept after the power is turned off);
       the parameters shown in PRA32-U2 Editor are sent again before writing; "Undo Write" (next to "Write (to Device)") brings
       back what the last Write replaced, on PRA32-U2 with the panel parameters (PRA32-U2/P, PRA32-U2/M/P, and the Headless)
    2. Send Program Change #0-15 to PRA32-U2 directly (not via PRA32-U2 Editor) to recall the program
- The Program Change buttons (in "Write & Program Change") of PRA32-U2 Editor also send Program Changes to PRA32-U2 directly
  (NOTE: The parameters shown in PRA32-U2 Editor are not updated)
- "Randomize Synth": processed when Program Change #127 is entered or Control Change #111 is changed from Off (63 or lower) to On (64 or higher);
  also by PRA32-U2 itself, when they are sent to it directly; it changes the first 32 parameters except Voice Mode and Amp Gain


### Without PRA32-U2 Editor

- PRA32-U2 can also be controlled by MIDI without using PRA32-U2 Editor (e.g. with a DAW or a MIDI keyboard)
- The default program (when the power is turned on) is #0; the programs written by Write are recalled by Program Change #0-15 (see above)
- Refer to [MIDI Implementation Chart](./docs/midi-implementation-chart.md) for the supported functions
- General Purpose Controller 1-4 (CC #16-19), e.g. the knobs of a MIDI keyboard, control the parameters that Assign #16-#19 (CC #48-51) set,
  a program each (Filter Cutoff, Filter Resonance, Osc 1 Shape, and Osc 1 Morph in the Presets), at once, or by Assign Mode (CC #42),
  from when each comes to the value of the parameter, so that it does not jump (e.g. live), or as relative values for endless encoders (see [Performance Controllers](./docs/parameter-guide.md#performance-controllers) in the Parameter Guide)
    - Assign Range (CC #41) sets each of them to the whole range of the parameter, or to its lower (0-64) or upper (64-127) half
    - Since v3.22.0, EG Att/Dec Key Track, LFO Depth, Voice Mode, and Osc 1 Shape are CC #44-47 (CC #16-19 before), and EG Att/Dec Velo Sens is CC #43 (#51 before)
- Programs #0-31 can be modified by editing "pra32-u2-program-table.h"


### Functions

- PRA32-U2 Editor stores the current control values and the user presets (#0-15) in a Web browser (localStorage)
- Current parameter values and user presets (#0-15) can be imported/exported from/to JSON files
- User presets: a name of up to 10 ASCII letters, digits, and symbols can be given by Store (shown on the User Preset buttons and the Store buttons)
- Undo: back to the parameters before the last change (a preset, Randomize, Import, or a move of a slider), up to 200 steps; Redo: forward again (also by Ctrl+Z and Ctrl+Y or Ctrl+Shift+Z, or Command on a Mac)
- "MIDI", "Actions & Presets", "Store & File", and "Write & Program Change" can each be hidden, to give the parameters more of the window (Send Current is on the heading of "MIDI", shown while it is hidden too)
- "Synth Parameters" (the first 32), "More Synth Parameters" (the others), and "FX Parameters" can each be hidden too
- Assign #16-#19 can be selected by the names of the parameters too (the list beside each)
- "Panel & Step Sequencer" for PRA32-U2/P (see [Panel Channel](./README-PRA32-U2-P.md#panel-channel))
- The controls look the same in every Web browser and OS (as in Chrome); on a touch screen, the thumbs of the sliders are larger, and the buttons taller
- Software Keyboard
    - Below the parameters, it stays at the bottom of the window while they scroll above it, so that they can be changed while playing; it can be hidden (its bar stays: the octave buttons, Velocity, Hold, and Panic; hiding keeps Hold)
    - While Hold is on, the keys released keep their notes on (pressing a key held again, turning Hold off, or Panic, turns them off)
    - The PC keyboard can also be played, while it is hidden too (A - K for C - C, W - U for the black keys, and Z / X for the octave;
      "PC Keys" shows the note of A, e.g. "A = C4");
      some PC keyboards cannot take many keys at the same time (e.g. a chord of 4 notes)
    - The velocities of Note On and Note Off can be entered (1-127, 64 and 64 by default)
    - Pitch Bend (springs back to the center), Modulation Wheel, Breath Controller, Expression, Sustain Pedal, Portamento Switch,
      Channel Pressure, and General Purpose Controller 1-4 can be sent from the sliders below the keyboard
      (beside them, the numbers of the parameters that they control, e.g. "[74]", with "<" or ">" before it with Assign Mode Cat until they come to
      the values of the parameters, and "=" while they follow them, e.g. "[< 74]" and "[= 74]") (Performance Controls, which can be hidden apart from the keyboard,
      e.g. on a phone)


## PRA32-U2/M (PRA32-U2 Multi-Timbre Edition)

- Features
    - 4 synths: the Main Synth (Poly or Mono) and the Sub Synths 1-3 (Mono)
        - The Sub Synths are processed only if the Main Synth is in Mono modes
        - The FX parameters (except FX Routing) of the Main Synth apply to all the synths
    - The channels are relative to the Basic Channel (the MIDI Channel of PRA32-U2, 1 by default, `PRA32_U2_MIDI_CH`):

        | Channel (Default) | Basic Channel | Function | Synths (Basic Channel +) | Program Change (Program # +) |
        | :-- | :-- | :-- | :-- | :-- |
        | 1 | + 0 | Main Synth | 0 | 0 |
        | 2 | + 1 | Sub Synth 1 (with Voice Group Mode not Off) | 1 | 0 |
        | 3 | + 2 | Sub Synth 2 (with Voice Group Mode not Off) | 2 | 0 |
        | 4 | + 3 | Sub Synth 3 (with Voice Group Mode not Off) | 3 | 0 |
        | 5, 6 | + 4, + 5 | By Voice Group Mode (below; RR3, + 4, in the presets) | | |
        | 16 | + 15 | Layering (with Voice Group Mode not Off) | 0, 1, 2, 3 | 0, 1, 2, 3 |

    - Voice Group Mode (CC #80): whether the Basic Channel + 1 to + 3 are used, and what + 4, + 5, and + 15 do (the groups and the Layering), by the value of the Main Synth
      (a parameter of its programs, RR3 in the presets); the other channels are free (e.g. for other instruments of a sequencer)

        | Voice Group Mode (CC #80) | + 4 (Channel 5) | + 5 (Channel 6) | Program Change (Program # +) |
        | :-- | :-- | :-- | :-- |
        | Off (0) | - | - | - |
        | Ly2 (26) | Layering of 0, 1 | Layering of 2, 3 | 0, 1 / 0, 1 |
        | RLy (51) | Round Robin (2 notes) of 0, 1 and of 2, 3, layered | - | 0, 0 / 1, 1 |
        | RR2 (77) | Round Robin (2 notes) of 0, 1 | Round Robin (2 notes) of 2, 3 | 0, 0 / 0, 0 |
        | RR4 (102) | Round Robin (4 notes) of 0, 1, 2, 3 | - | 0, 0, 0, 0 |
        | RR3 (127, the presets) | Round Robin (3 notes) of 1, 2, 3 | - | 0, 0, 0 |

        - Off: only the Basic Channel (as PRA32-U2; not + 1 to + 3 either), so that the other channels are free (e.g. for a sequencer;
          with PRA32-U2/M/P, Headless too, the Panel Channel, + 14, too)
        - The others: the Sub Synths play on + 1 to + 3, and + 15 is the Layering of all too
        - The Sub Synths sound only while the Main Synth is in the Mono modes: while it is in Poly, the notes of a group go only to the Main Synth
          (e.g. + 15 and RR4 play the Main Synth in Poly), and none without it (e.g. RR3); the other messages (e.g. Control Changes) go to all of the group,
          so that the Sub Synths can be set up then too
        - E.g. RR3 (the presets) with the Main Synth in Mono: Channel 1 plays a lead, and Channel 5 plays 3 notes (the Round Robin of the Sub Synths)
        - E.g. RR4: Channel 5 plays 4 notes (the Round Robin), and Channel 16 a lead of the 4 synths layered, with the sounds of one program
          (+ 15 sets #n to #n + 3, and + 4 sets #n to all)
        - In PRA32-U2 Editor, its slider sends it on the Basic Channel (Basic Ch of "Panel & Step Sequencer", 1 by default), whatever "MIDI Ch" is

    - Layering: a note (and every other message) goes to all the synths of the channel
        - Program # + 1 to + 3 wrap around in the user programs (#0-15) and in the presets (#16-31) each; Program Change #127 (Randomize Synth) is for all the synths
        - So the 4 sounds stored as the user programs in a row (e.g. #4-7) are set at once by a Program Change on the Basic Channel + 15 (e.g. #4), as a setup of the 4 synths
          (with Voice Group Mode not Off)
        - The Program Change sets the Main Synth too, and so Voice Group Mode (that of #n): keep it not Off in #n to use + 1 to + 5 and + 15 after it;
          (while the Main Synth is in Poly too)
        - E.g. a unison of 4: the same sound in the 4 programs, with Fine Tune (the detune) and Pan a little different in each,
          and Voice Mode Mon, LP, or Lgt (the Sub Synths sound only then), played on the Basic Channel + 15
    - Round Robin: the notes go to the synths of the channel in turn, as the voices of a polyphonic synth (the other messages go to all of them)
        - The synths are assigned by the Voice Assign Mode of the first synth, as the voices of the Polyphonic Mode, and kept by the Sustain Pedal
        - Unlike the Polyphonic Mode, each synth has its own LFO, and a note is as loud as a voice of the Polyphonic Mode
    - MPE (MIDI Polyphonic Expression) controllers: each synth works as a member channel, with its own pitch bend, pressure, and CC #74 (Filter Cutoff) (not fully supported)
        - With Voice Group Mode not Off (e.g. RR3 of the presets) and the Main Synth in the Mono modes (the Sub Synths sound only then)
        - Basic Channel 1 (default): Channels 2-4 play 3 notes
        - Basic Channel 2: Channels 2-5 play 4 notes, and Channel 1 (the Layering of all, with Voice Group Mode not Off) works as the Master Channel
        - Set Pitch Bend Range to that of the controller (e.g. 48 semitones)
    - Program Change: processed over 2 loops (about 2.7 ms) for each synth, and the messages after it wait for it
      (up to about 11 ms with the Layering, which sets the 4 synths); with more than 64 of them waiting (a flood),
      the oldest is processed at once, in the program being set
    - With the panel (PRA32-U2/M/P), the channels above can be selected (see [PRA32-U2/P](./README-PRA32-U2-P.md))
    - Not to use the Layering and the Round Robin, comment out `#define PRA32_U2_ENABLE_LAYERING` in "Digital-Synth-PRA32-U2-M.ino" (the Basic Channel + 4, + 5, and + 15 not used, with no Voice Group Mode)
- How to modify (with Arduino IDE)
    - Copy all files in the "Digital-Synth-PRA32-U2" folder, except for "Digital-Synth-PRA32-U2.ino", to the "Digital-Synth-PRA32-U2-M" folder
    - "Digital-Synth-PRA32-U2-M.ino" is an Arduino sketch


## [PRA32-U2/P](./README-PRA32-U2-P.md) (PRA32-U2 with Panel) (Optional)


## [PRA32-U2 Native](./PRA32-U2-Native/README.md)


## [PRA32-U2 Web](./PRA32-U2-Web/README.md)


## Customization Examples

- Files in the "customization-examples" folder: each is a sketch, to be used in place of "Digital-Synth-PRA32-U2.ino" (or "Digital-Synth-PRA32-U2-M.ino" for PRA32-U2/M)
- **Digital Synth PRA32-U2 (Lite)** and **Digital Synth PRA32-U2/M (Lite)**: Osc 1 Shape and Morph are disabled in Saw, Sqr, Tri, and WT, the Distortion FX passes its input through (Dst as Cho), Delay Mode Rev is the Stereo Delay (Ste), Filter Drive is 0 (x 1.0) always and the Filter output is hard-clipped (a loud chord with many partials near the cutoff, e.g. of M Saw Pad, breaks up at a Resonance of about 80 and up), and the synth is processed on a single core (core 0)
    - "Digital-Synth-PRA32-U2.ino.Lite-Core-0-Only.txt" and "Digital-Synth-PRA32-U2-M.ino.Lite-Core-0-Only.txt":
      with MIDI (USB MIDI and UART MIDI), the panel, and Debug Print, as the sketch; core 1 only updates the panel and prints the debug print
    - "Digital-Synth-PRA32-U2.ino.Lite-Core-1-Only.txt" and "Digital-Synth-PRA32-U2-M.ino.Lite-Core-1-Only.txt":
      only the synth and the audio output, without MIDI, the panel, and Debug Print (no sound as it is): a base to play the synth from code of your own, at `// TODO` in `loop()`
    - PRA32-U2/M (Lite): with the 4 synths of heavy sounds, the load is near the limit
      (e.g. #30 PWM Lead: up to 98% on the device, with chords played fast; up to 95% estimated, with MIDI messages back to back)
    - PWM Audio is not recommended with these, as it takes more of the load than I2S


## Troubleshooting

- The "RP2350" drive does not appear
    - Use a USB cable that supports data transfer (not a charge-only cable)
    - Keep pressing the BOOTSEL button while connecting the USB cable, and release it after connecting
- "PRA32-U2" (or "PRA32-U2/M", etc.) does not appear in the list "MIDI Out" of PRA32-U2 Editor
    - Use Google Chrome or Microsoft Edge, and allow access to MIDI devices
    - PRA32-U2 Editor makes the list of MIDI ports when it is opened; reload the page if PRA32-U2 is connected after opening PRA32-U2 Editor
- No sound
    - Check the wiring of the I2S DAC (for GY-PCM5102, also check that SCK is connected to GND, and the solder jumpers on the back)
    - Check that "MIDI Ch" of PRA32-U2 Editor matches the MIDI Channel of PRA32-U2 (1 by default)
- Noise
    - The output may be affected by USB communication noise; try [UART MIDI](./docs/modification-guide.md#uart-midi)
    - With PWM Audio without the RC filters, reduce the level: see [PWM Audio (Optional)](./docs/modification-guide.md#pwm-audio-optional)
- Distortion
    - Check that "Distortion Drive" is 0 (or that FX Routing is not Dst)
    - Lower "Amp Gain" (a high Filter Resonance or a high Osc 1 Shape/Morph makes the sound louder)
    - With FX Routing Dry, the output does not go through the Output Compressor, and loud sounds are distorted by the soft clipping; choose another FX Routing (e.g. Cmp)
- No portamento
    - Check that Portamento Time is not 0
    - Check that Portamento Mode is EAu or LAu, or that Portamento Switch (Control Change #65) is On if Portamento Mode is ESw or LSw
    - In Legato Portamento (Voice Mode: LP), the Portamento is effective only for the legato notes
    - In the Polyphonic Mode, the Portamento is effective only when Voice Assign Mode is 2 or 4


## License

![CC0](http://i.creativecommons.org/p/zero/1.0/88x31.png)

**Digital Synth PRA32-U2 v3.29.2 by ISGK Instruments (Ryo Ishigaki)**

To the extent possible under law, ISGK Instruments (Ryo Ishigaki)
has waived all copyright and related or neighboring rights
to Digital Synth PRA32-U2 v3.29.2.

You should have received a copy of the CC0 legalcode along with this
work.  If not, see <http://creativecommons.org/publicdomain/zero/1.0/>.


### Software in the Prebuilt Files

The prebuilt files contain the following software under their own licenses:

- The UF2 files (the licenses are in the "bin/licenses" folder)
    - [Arduino-Pico](https://github.com/earlephilhower/arduino-pico) (with ArduinoCore-API): LGPL 2.1
    - [Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk): BSD 3-Clause
    - [TinyUSB](https://github.com/hathach/tinyusb) and [Adafruit TinyUSB Library for Arduino](https://github.com/adafruit/Adafruit_TinyUSB_Arduino): MIT
    - [Arduino MIDI Library](https://github.com/FortySevenEffects/arduino_midi_library): MIT
    - [newlib](https://sourceware.org/newlib/): BSD and others
    - They can be built again with other versions of these, from the source files in this repository (see [Modification Guide](./docs/modification-guide.md))
- PRA32-U2 Web ("pra32-u2-web-synth.js"): see [PRA32-U2 Web](./PRA32-U2-Web/README.md#license)
- PRA32-U2 Native: see [PRA32-U2 Native](./PRA32-U2-Native/README.md#license)


### For Your Information

If PRA32-U2 is to be embedded in instruments or others, it would be nice
(but not required) to display the following:

- Powered by ISGK Instruments PRA32-U2
- Powered by PRA32-U2
