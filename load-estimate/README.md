# PRA32-U2 Load Estimate

- Estimates the load of PRA32-U2 on Raspberry Pi Pico 2 (RP2350) without the hardware, from the UF2 build of the sketch,
  and keeps the estimate of the latest version below, so that a change that makes PRA32-U2 heavier is seen
  (replaced at each release; the earlier ones are in the history of this file)
- "pra32-u2-load-estimate.sh" builds PRA32-U2, PRA32-U2/M, PRA32-U2/P, and PRA32-U2/M/P with arduino-cli (as the GitHub Actions workflow builds the UF2 files),
  estimates the load of PRA32-U2 (the lightest) and PRA32-U2/M/P (which has all of the editions) with "pra32-u2-load-estimate.py", and prints the tables below with the RAM of all 6 (the 4 and the Lite);
  PRA32-U2/M and PRA32-U2/P differ from these little (as estimated at v3.17.1)
    - And the Lite of the Customization Examples, PRA32-U2 (Lite) and PRA32-U2/M (Lite), Core 0 Only, which process the synth on one core;
      the Core 1 Only ones, without MIDI, cannot be played by the estimate, and process the synth the same.
      In the cases of #5 Sync Lead, the Lite have #30 PWM Lead (Osc 1 Wave Pls) instead, the heaviest there (Sqr is lighter without its Shape and Morph;
      Osc 1 Wave Sin in #5 before v3.30.0, about 3% lighter with the 4 Synths)
    - All of them are built with Debug Print (USB Serial), as measured on the device, so their RAM is a little more than that of the UF2 files (the buffer of Debug Print);
      PRA32-U2/P and PRA32-U2/M/P with all of the keys of the panel (SW0-5, with SW3-5 that the sketch leaves out by default), released
    - The paths of the files of the core in the asserts are built as "/rp2040/..." (`-ffile-prefix-map`), so that the estimate is the same wherever it is built
      (the length of the path shifts it by about 1%)
    - The builds run in parallel (all at once), and the estimates as many at a time as the CPUs (about 10 min with 4 CPUs)

    ```
    sh load-estimate/pra32-u2-load-estimate.sh
    ```

    - Tested on Linux (as on the GitHub Actions runners); macOS should work too, and Windows with WSL (the script is for `sh`)
    - Needs [arduino-cli](https://arduino.github.io/arduino-cli/) with the versions of [Modification Guide](../docs/modification-guide.md), as the workflow installs them:

        ```
        arduino-cli core update-index --additional-urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
        arduino-cli core install rp2040:rp2040@6.5.0 --additional-urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
        arduino-cli lib install "MIDI Library@5.0.2"
        ```

    - And Python 3 with `pip install unicorn capstone pyelftools` (Unicorn 2)
    - Or run the GitHub Actions workflow "PRA32-U2 Build" with `load_estimate`: the table is in the summary of the run
    - "pra32-u2-load-estimate.py" estimates a case of its own, e.g. `python3 load-estimate/pra32-u2-load-estimate.py load-estimate/build/u2/Digital-Synth-PRA32-U2.ino.elf --program 0 --cc 102=26,35=127 --profile`
        - For PRA32-U2/P (and /M/P), `--adc 8` turns the knobs all the way and back every 8 loops, and `--keys 19 --keys-held 21` presses Prog + (SW4)
          as fast as the panel takes it (16 loops of each 48) while holding Shift (SW5), with `--loops 64` (see `--help`);
          on PRA32-U2/M/P with the 4 Synths, they add only about 0.2% to the maximum (v3.17.4), so they are not in the cases below
- How it works
    - The sketch runs on two instances of Unicorn (an instruction emulator: Cortex-M33, Thumb-2, and the FPU), as core 0 and core 1, which share the flash and the SRAM;
      the cores run by turns, a few hundred cycles at a time, so that one waits for the other as on the device
    - The cycles are counted by a first-order cost model of Cortex-M33 (1 for most instructions, 2 for a load, 2 more after a taken branch, ...), at 150 MHz (153.6 MHz before v3.30.0, as the sketch)
    - Core 0: the cycles of `loop()`, from its start to its return, against the 1333 us that a loop (64 frames at 48 kHz) lasts; the output never blocks
    - Core 1: the cycles it is busy, but while it waits for core 0
    - The estimate is for comparison: it leaves out the waits of the flash (XIP), the contention of the cores on the bus, the interrupts (e.g. USB),
      and the I2C transfers of the display of PRA32-U2/P, and counts a load at 2 cycles; compare it with Debug Print on the device
      (see [Development](../docs/development.md)) when it matters
- The cases (MIDI Channel 1 is the Basic Channel)
    - The notes are 60, 64, 67, and 71 (velocity 100), held; the loops are measured after 8 of warm-up
    - Osc 1 Wave Sqr (but Pls on the Lite) and Delay Mode Rev are the heaviest of the waves and the Delay Modes, as in #5 Sync Lead (Osc 1 Wave Sqr) with Delay Mode Rev (CC #35 = 127)
    - "Poly": #5 Sync Lead in Poly (Voice Mode, CC #46 = 0), the heaviest for PRA32-U2
    - "4 Synths" (PRA32-U2/M/P only): the Main Synth and the 3 Sub Synths (Channels 1-4) with #5 Sync Lead in Mono, played together by MIDI Channel 16 (Layering, with Voice Group Mode Ly2, CC #80 = 26),
      the heaviest for PRA32-U2/M/P
    - "by UART MIDI (Running Status) and USB MIDI": the bytes arrive over and over, with no gap, while the loops run, by UART MIDI at 31250 bps (about 4.2 bytes a loop, in the time of the loops as on the device, since v3.23.0)
      with Running Status (the status byte once, and a Note Off as a Note On of velocity 0), the most messages a loop, and by USB MIDI
      as fast as PRA32-U2 reads them (the rest of 5 bytes a loop after UART MIDI, since v3.24.0), whose packets have the status byte each
        - Note On and Off of the note 72 are what a player sends
        - A Program Change, which sets all the parameters (of the 4 Synths, by MIDI Channel 16), is the heaviest message: back to back, the heaviest case,
          PRA32-U2 processes the last of them that arrive one after another, a loop (half a program of one synth a loop for PRA32-U2/M/P, since v3.23.0)
        - Program Change #0 and #16 (another program, #16 Synth Pad) by turns, each with Note On and Off right after it (without Running Status):
          PRA32-U2 processes the program in the loop of the note, and PRA32-U2/M/P keeps the note waiting until the programs are processed (since v3.23.0);
          measured for 64 loops after the warm-up, so that the messages waiting on PRA32-U2/M/P fill the space (after about 20 loops) and are processed one by one
        - Program Change by CC (#112-119, as the programs #0-7, when the value goes up to 64 or above), whose value goes 127 and 0 by turns,
          sets all the parameters too: PRA32-U2 processes it as a Program Change (since v3.17.5)
        - So that the sound stays the heaviest, "Poly" (or "4 Synths") is written to the user program #0 (and #1-3 for the Sub Synths) by Write Program first,
          for the time of the estimate only (`--write`, not into the flash)

## Estimates

The maximum of core 0 / core 1, of 1333 us. A maximum over 100% is marked with "⚠", and one over 95% with "△"
(and shown as a warning in the workflow): check such a case on the device with Debug Print.
On the device, it is measured basically in "4 Synths" on PRA32-U2/M/P (#5 Sync Lead, or #21, the same and never overwritten, on each of MIDI Channels 1-4, and then Delay Mode Rev), and in the others (e.g. the Lite, with #30 PWM Lead) as needed,
without notes since v3.28.0: all the voices are processed whether they sound or not, so the load is the same (as estimated: 4 notes, 1 note, or none),
and `max(loop)` is read at its second report after the last message (the first can have the processing of the messages).
The load of each module is the average of core 0 / core 1 (`--modules`), in "Poly" for PRA32-U2 and in "4 Synths" for PRA32-U2/M/P:
"Synth" is the rest of the synth (the voices, the parameters, and the mixing), "Sketch" is `loop()` and `loop1()` (MIDI and the panel),
and "Other" is the rest (e.g. Debug Print).

#### v3.30.0 (in development)

| Case (core 0 / core 1, max) | PRA32-U2 | PRA32-U2/M/P | PRA32-U2 (Lite) | PRA32-U2/M (Lite) |
| :-- | --: | --: | --: | --: |
| #0 Synth Pad, 4 notes | 70% / 66% | 75% / 71% | 74% / 1% | 90% / 1% |
| Poly: #5 Sync Lead (Osc 1 Wave Sqr) in Poly with Delay Mode Rev, 4 notes | 82% / 77% | 85% / 80% | 77% / 1% | 90% / 1% |
| Poly, with Note On and Off of another note by UART MIDI (Running Status) and USB MIDI | 83% / 77% | 86% / 80% | 78% / 1% | 92% / 1% |
| Poly, with Program Change #0 (Poly itself) back to back by UART MIDI (Running Status) and USB MIDI | 86% / 77% | 88% / 80% | 81% / 1% | 93% / 1% |
| Poly, with Program Change by CC #112 (#0) back to back by UART MIDI (Running Status) and USB MIDI | 86% / 77% | 88% / 80% | 81% / 1% | 93% / 1% |
| Poly, with Program Change #0 and #16 by turns, each with Note On and Off right after it, by UART MIDI and USB MIDI | 89% / 77% | 88% / 80% | 84% / 1% | 93% / 1% |
| 4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev) by MIDI Channel 16 (Layering), 4 notes | - | 85% / 83% | - | 91% / 1% |
| 4 Synths, with Note On and Off of another note by MIDI Channel 16 by UART MIDI (Running Status) and USB MIDI | - | 89% / 83% | - | 95% △ / 1% |
| 4 Synths, with Program Change #0 (4 Synths itself) by MIDI Channel 16 back to back by UART MIDI (Running Status) and USB MIDI | - | 89% / 83% | - | 95% / 1% |
| 4 Synths, with Program Change by CC #112 (#0) by MIDI Channel 16 back to back by UART MIDI (Running Status) and USB MIDI | - | 88% / 83% | - | 94% / 1% |
| 4 Synths, with Program Change #0 and #16 by MIDI Channel 16 by turns, each with Note On and Off right after it, by UART MIDI and USB MIDI | - | 93% / 84% | - | 95% △ / 1% |

⚠: over 100% (1333 us), △: over 95%

| Module (core 0 / core 1, avg) | PRA32-U2, Poly | PRA32-U2/M/P, 4 Synths |
| :-- | --: | --: |
| Osc | 40.5% / 23.5% | 33.2% / 33.1% |
| Filter | 18.8% / 8.7% | 15.6% / 15.6% |
| Synth | 9.1% / 18.0% | 5.5% / 14.0% |
| Sketch | 3.9% / 5.8% | 10.0% / 7.1% |
| DelayFx | 0.0% / 8.7% | 8.7% / 0.0% |
| ChorusFx | 0.0% / 5.9% | 0.0% / 5.9% |
| OutputCompressor | 0.0% / 4.3% | 4.3% / 0.0% |
| Amp | 2.3% / 1.2% | 2.2% / 2.2% |
| LFO | 3.4% / 0.0% | 2.1% / 1.8% |
| EG | 1.7% / 0.0% | 0.8% / 0.7% |
| NoiseGen | 0.6% / 0.0% | 0.8% / 0.8% |
| Panner | 0.6% / 0.0% | 1.2% / 1.1% |
| OutputFader | 0.3% / 0.0% | 0.6% / 0.0% |
| Other | 0.1% / 0.1% | 1.4% / 0.3% |

| RAM (global variables) | PRA32-U2 | PRA32-U2/M | PRA32-U2/P | PRA32-U2/M/P | PRA32-U2 (Lite) | PRA32-U2/M (Lite) |
| :-- | --: | --: | --: | --: | --: | --: |
| | 395584 (75%) | 445056 (84%) | 417332 (79%) | 467592 (89%) | 347740 (66%) | 381616 (72%) |

On the device on the way to v3.30.0 (at 150 MHz, with Arduino-Pico 6.5.0, Debug Print; `underruns` 0 in all):
PRA32-U2/M/P Headless, 4 Synths: #21 Sync Lead (Mono, and Delay Mode Rev), I2S: `max(loop)` 1122 us (84%; `min(loop)` 1096 us; `max(audio)` 1112 us), and
PWM Audio (GP20 and GP21): 1121 us (84%; `min(loop)` 1097 us; `max(audio)` 1113 us), and by the default pins (GP28 and GP27): 1160 us (87%; `min(loop)` 1097 us; `max(audio)` 1109 us);
PRA32-U2/M (Lite), I2S, 4 Synths: #30 PWM Lead (Legato, and Delay Mode Rev), with chords played fast by MIDI Channel 16: 1303 us (98%; `min(loop)` 1271 us; `max(audio)` 1280 us), against the estimate (91%).
`max(loop)` leaves out the writing of the output, which is more with PWM Audio (about 4% of a loop, as estimated), so see `underruns` too.

On the device on the way to v3.29.1 (3443a65, with Arduino-Pico 6.5.0, the synth the same as at v3.29.0, PRA32-U2/M/P, Debug Print `max(loop)`): 4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev), 1139 us (85%; `min(loop)` 1086 us; `max(audio)` 1099 us; `underruns` 0), `min(loop)` and `max(audio)` about the same as with Arduino-Pico 6.4.0 (below).

On the device on the way to v3.29.0 (d84655f6, with Seq Prm Mode, PRA32-U2/M/P, Debug Print `max(loop)`): 4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev) by MIDI Channel 16 (Layering), no notes, 1114 us (84%; `min(loop)` 1086 us; `max(audio)` 1097 us; `underruns` 0), about the same as at 2f4be36d below

On the device on the way to v3.28.0 (4067f482, PRA32-U2/M (Lite), Debug Print `max(loop)`): 4 Synths: #5 Sync Lead (Mono, and Osc 1 Wave Sin) by MIDI Channel 16 (Layering), no notes, 1223 us (92%; `min(loop)` 1211 us; `max(audio)` 1217 us; `underruns` 0), against the estimate (87%); the same with the linear interpolation of the Chorus (1223 us, the estimate 85%), and 1157 us with the Chorus bypassed (the estimate 81%): the Chorus takes more on the device (66 us; the estimate 47 us), and its cubic interpolation the same as the linear one in these builds, though about 26 instructions more a channel a sample (about 20 us, as the estimate's 24 us): most likely made up by the placement of the code in the RAM, which shifts the load on the device by tens of us

On the device on the way to v3.28.0 (2f4be36d, with the Ring Mod, the 2x oversampled Tri, and the cubic Chorus, PRA32-U2/M/P, Debug Print `max(loop)`): 4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev) by MIDI Channel 16 (Layering), 4 notes, 1118 us (84%; `min(loop)` 1086 us; `max(audio)` 1098 us; `underruns` 0; 1115 us with Osc 2 Wave RM), against the estimate (83% / 81%)

On the device on the way to v3.27.0 (24416745, with the products of the Filter, the Panner, and the Distortion FX as the high words, PRA32-U2/M/P, Debug Print `max(loop)`): 4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev) by MIDI Channel 16 (Layering), 4 notes, 1083 us (81%; `min(loop)` 1047 us; `max(audio)` 1053 us; `underruns` 0), against the estimate (80% / 78%)

On the device on the way to v3.26.0 (e22bc7c4, with the sums in the loop of the Filter saturated, PRA32-U2/M/P, Debug Print `max(loop)`): 4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev) by MIDI Channel 16 (Layering), 4 notes, 1125 us (84%; `min(loop)` 1094 us; `max(audio)` 1105 us; `underruns` 0), against the estimate (83% / 80%)

On the device on the way to v3.25.0 (d54965ea, PRA32-U2/M/P, Debug Print `max(loop)`): 4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev) by MIDI Channel 16 (Layering), 4 notes, 1109 us (83%; `min(loop)` 1071 us; `max(audio)` 1082 us; `underruns` 0), against the estimate (82% / 80%)

On the device on the way to v3.24.0 (4ef73b97, PRA32-U2/M/P, Debug Print `max(loop)`): 4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev) by MIDI Channel 16 (Layering), 4 notes, 1034 us (78%; `min(loop)` 1004 us; `max(audio)` 1013 us; `underruns` 0), against the estimate (78% / 75%)

On the device on the way to v3.21.0 (6ca67001, the same as at 2b41f301; PRA32-U2/M/P with the 6 keys and the Panel Channel, Debug Print `max(loop)`): 4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev) by MIDI Channel 16 (Layering), 4 notes, 1091 us (82%; `min(loop)` 1078 us; `max(audio)` 1066 us; `underruns` 0), about the same as at 331a179b (1087 us) and on the way to v3.19.0 below, against the estimate (81% / 79%)

On the device on the way to v3.19.0 (a5f1f60b, PRA32-U2/M/P, Debug Print `max(loop)`): 4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev) by MIDI Channel 16 (Layering), 4 notes, 1083 us (81%; `min(loop)` 1064 us; `max(audio)` 1052 us; `underruns` 0), more than the estimate (76% / 74%)

On the device (v3.18.0, PRA32-U2/M/P, Debug Print `max(loop)`): 4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev) by MIDI Channel 16 (Layering), 4 notes, 1272 us (95%; `min(loop)` 1248 us; `max(audio)` 1243 us; `underruns` 0), more than the estimate (87% / 75%)

On the device on the way to v3.18.0 (0fa95e2c, with the Distortion FX in fixed point and the wave table lookups by BASE_1AND0;
Debug Print `max(loop)`, against the estimate of it, core 0; `underruns` 0):
PRA32-U2, Poly: #5 Sync Lead, 4 notes, 1028 us (77%; `min(loop)` 1007 us), against 73%;
PRA32-U2/M/P, 4 Synths, 1249 us (94%; `min(loop)` 1226 us), against 85%;
PRA32-U2/M (Lite), Poly: #5 Sync Lead with Osc 1 Wave Sin, 4 notes, 1226 us (92%; `min(loop)` 1206 us), against 83%.
So the device takes about 6% more than the estimate on PRA32-U2, and about 10% more on PRA32-U2/M/P and the Lite
(at 236d481b, before those: 1058 us, 1251 us, and 1263 us with the 4 Synths of the Lite)
