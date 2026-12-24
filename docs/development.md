# Digital Synth PRA32-U2 Development

- <https://github.com/risgk/digital-synth-pra32-u2>
- Notes for changing the code of PRA32-U2: how it runs and how to measure it; for the settings, see [Modification Guide](./modification-guide.md)


## Debug Print

- Uncomment `//#define PRA32_U2_USE_DEBUG_PRINT` in "Digital-Synth-PRA32-U2.ino"
- USB Serial (CDC) by default; comment out `PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL` to use UART0 (GP0: TX, GP1: RX, 115200 bps)
- The times in us, since the last report, against the 1333 us that a loop of 64 frames lasts at 48 kHz:
    - `min(audio)` and `max(audio)`: the processing of the 64 frames by the synth
    - `min(loop)` and `max(loop)`: from the start of the loop (MIDI and the panel) to the end of that processing
    - Both are of the primary core (core 0); what core 1 takes is in them only as the waits of core 0 for it
- `underruns`: the times the output buffer was found empty (the DMA had played all of it, and plays it again: heard as a glitch),
  since the start; not counted after a write to the flash (e.g. Write Program), where the output stops for a while
- It is printed by the secondary core (core 1), a line at a time, and skipped while the host is not reading
- To measure PRA32-U2/M, /P, or /M/P, build it as "pra32-u2-load-estimate.sh" in "load-estimate" does with arduino-cli
  (a copy of the "Digital-Synth-PRA32-U2" folder, with "Digital-Synth-PRA32-U2-M.ino" as its .ino for /M, and `PRA32_U2_USE_CONTROL_PANEL` uncommented for /P,
  with `PRA32_U2_USE_DEBUG_PRINT` uncommented), or use the UF2 files that it builds into "load-estimate/build"


## Runtime

- `loop()` on the primary core (core 0) reads MIDI, and then processes 64 frames (`PRA32_U2_I2S_BUFFER_WORDS`)
  and writes them to the output, which blocks while the output buffer is full: the loop is paced by the audio output
- With `PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING`, core 1 (`loop1()`) takes a part of the processing of each frame on request from core 0, which waits for it
  (with the 4 Synths of PRA32-U2/M, without a request: see below); core 1 also updates the panel and prints the debug print. What each core processes:

    | Mode | Core 0 | Core 1 |
    | :-- | :-- | :-- |
    | Poly (PRA32-U2, PRA32-U2/M) | MIDI; the Voices 0 and 1 of the (Main) Synth | the Voices 2 and 3; all of the FX |
    | Mono and Legato (PRA32-U2) | MIDI; the Synth; the back of the FX | the front of the FX |
    | The 4 Synths (PRA32-U2/M, not in Poly) | MIDI; the Main Synth and the Sub Synth 2; the back of the FX | the Sub Synths 1 and 3; the front of the FX |

    - The FX are in two halves: the front (`process_fx_front()`: Distortion and Chorus) and the back (`process_fx_back()`: Delay and the Output Compressor).
      They are processed a frame after the synths and between them: core 0 puts the FX input of each frame with the count of the synth for it,
      and at the end of the loop waits until all are done (and does the backs left), so the output is the same, with no more latency
    - The back goes to the core that has more time to spare: in Poly, core 0 has the low-rate updates of all the Voices and MIDI, and little wait for core 1,
      so all of the FX are on core 1, the front and the back of a frame in two calls (between them, a request of core 0 waits for half of them at most;
      in PRA32-U2/M, also while core 1 waits for the request of the Voices 2 and 3);
      not in Poly, core 0 processes the back of a frame whose front is done, one a frame, before the (Main) Synth, and the rest (a few) at the end
      (so a loop takes a little more or less with how many are left; making core 0 wait for the fronts, one a frame, took more, with core 1 doing them first)
    - In PRA32-U2/M with the 4 Synths, the two cores do not wait for each other at every frame, but each goes on as far as what it needs is done
      (at v3.18.0, with a request and a wait at every frame, core 0 waited for core 1 for about 11% of a loop, also while core 1 finished a front of
      the FX that it had started: 87% / 75% estimated, and on the device `max(loop)` 1272 us; now 82% / 79% estimated (the cost model of v3.21.0), and on the device
      `max(loop)` 1091 us, `min(loop)` 1078 us). What the work is, and when it is done, are the same; the RAM is about 3 KB more (the buffer below)
        - The Main Synth does not request its Voices 2 and 3 of core 1 when not in Poly (`PRA32_U2_SECONDARY_CORE_IN_POLY_ONLY`, which PRA32-U2/M defines)
        - Core 1 (`processSubSynthsOrFxFront()`) processes the Sub Synths 1 and 3 of the frames one after another into `s_sub_fx_buses` (their FX inputs,
          by their FX Routing), and tells how many are done (`s_sub_frames_done`); it does not wait for core 0 for them, and goes `SUB_FRAMES_AHEAD` (2)
          frames ahead of the front of the FX at most, doing the front of a frame that core 0 has put (`s_fx_frames_put`) instead, as soon as it is put.
          It updates the panel once for each frame of the Sub Synths, 64 times a loop, as with the requests
        - Core 0 processes the Sub Synth 2 and the Main Synth of a frame, waits for the Sub Synths 1 and 3 of the frame only if they are not done yet
          (they are, mostly), adds them, and puts the FX input; it processes the back of a frame whose front is done, one a frame, as before,
          and at the end of the loop waits until all of the fronts are done. The sum of the FX input is the same (the order of the integer additions
          differs: Sub Synth 2, Main Synth, Sub Synths 3 and 1, from Sub Synth 2, Sub Synths 3 and 1, Main Synth)
        - The loops do not overlap: core 1 starts the Sub Synths of a loop only after core 0 has read and processed the MIDI of it
          (`s_sub_frames_pending`), so a Note On takes effect on all of the synths from the first frame of the loop, as before; and it ends the loop
          before it tells the last front done, after which core 0 may start the next one
    - The Customization Examples (Lite) process all of it on one core, with `process_fx()` (the front and the back in one)
- MIDI is read at the start of each loop: 5 bytes in all, more than the about 4.2 bytes that 31250 bps brings in a loop, UART MIDI first,
  and USB MIDI in the rest (all 5 without UART MIDI), as the sender of USB MIDI waits while it is not read (the flow control of USB);
  the messages are processed there, so a burst of MIDI makes that loop a little longer, but USB MIDI and UART MIDI at the same time about as long as UART MIDI alone
- The output buffer is a ring buffer read by DMA without interrupts ("pra32-u2-audio-ring-buffer.h"): 2 * 64 frames (2.7 ms) by default
- The code that runs while playing is put in RAM (`__not_in_flash_func`), so that an XIP cache miss (e.g. after a burst of MIDI or USB) does not delay it


## Processing Time

- A loop should end within 1333 us on average, and later only now and then, whatever the parameters, the notes, and the MIDI messages:
  the output buffer (2 * 64 frames) takes up the delay of a slow loop, but not for long.
  As the processing takes about the same time every loop (below), the maximum is what to watch
- So the processing is kept about the same every sample, as far as possible:
    - Branchless: a select rather than a branch (e.g. `branchless_conditional()`), and an index rather than a switch (e.g. the FX Routing into the FX bus)
    - Always calculated: e.g. the gain of the Output Fader, the division of the Output Limiter, and the Reverb lengths even while the Delay Time does not move;
      the Output Compressor has no division, and no branch that skips or adds work
    - Spread: the control processing (12 kHz, once per 4 samples) is shared out among the 4 samples by `m_count`,
      and the smoothing at 6 kHz takes the amounts and the balances by turns
- Some settings still take more than others (e.g. Osc 1 Wave Sqr and WT, Delay Mode Rev, and PRA32-U2/M with 4 Synths in Mono): check the heaviest with the Load Estimate below
- The wave table lookups of the Osc (the most of the load) use INTERP0 of the SIO for the linear interpolation (`setup_interp()`: lane 0 blend, both lanes signed):
  the two samples are read as one 32-bit word (unaligned, which the Cortex-M33 allows) and written to BASE_1AND0 at once, each half sign-extended,
  and the weight is written as it is, as the blend uses only its 8 LSBs; the Load Estimate models INTERP0 the same way
- The products of the Filter, the Panner, and the Distortion FX (per sample) are the high words (x * y / 2^32: `smmul`, `smmulr`, `smmlar`, `smmlsr`, a single instruction each),
  with the operands scaled so that the shift is 32 (e.g. g in Q29, the gains of the Filter Mode in Q30): a shift other than 32 takes 2 more instructions,
  and a sum of two products in 64 bits with the saturation about 10; a division by a constant is a product too (`sdiv` is 2-11 cycles)


## Load Estimate

- [PRA32-U2 Load Estimate](../load-estimate/README.md) estimates the load of each core without the hardware, from the UF2 build,
  in a few cases (e.g. the heaviest Osc 1 Wave and Delay Mode), and keeps the estimates of each version


## Aliasing Measurement

- [PRA32-U2 Aliasing Measurement](../aliasing-measurement/README.md) measures the aliasing of the Osc, the Filter, and the Distortion FX
  with PRA32-U2 Native on PC, at the Filter Cutoff, Resonance, Drive, and Mode, and the Distortion Drive of a few values, with Saw, Pls (Morph 127), and Sin,
  and keeps the latest measurement (v3.27.0); in short, the aliasing is low enough in almost all cases (-54 dB or lower below 5 kHz),
  the higher values being above 12 kHz at extreme settings, the Osc's own, or against a very low output
  (the exception: a high Resonance at Cutoff 127 into a high Distortion Drive, -34 dB below 5 kHz):
    - Filter Mode LP, below 5 kHz, -55 dB or lower almost everywhere: the Filter adds next to nothing by itself (Sin -67 dB or lower with any Drive from Cutoff 64 up),
      and a high Drive is lower than v3.24.0 (the leaks of the integrators rolled off by the integrators);
      about -57 dB near the cutoff with a high Resonance is the Osc's own aliasing, raised by the resonance
    - 12-24 kHz, the most at a high Cutoff (120-127) with a high Resonance and Drive 96-120 (Saw -25 dB, Pls -23 dB):
      without oversampling, the cubic soft clip makes up to the 3rd harmonic, which folds back once it is above 24 kHz;
      at Cutoff 127 with Resonance 120 and Drive 96, about 10 dB higher than v3.24.0 (the ceiling of the leak 8.0;
      with 4.0, it comes back, but Drive 120 at Cutoff 100 goes up to -25 to -32 dB below 5 kHz)
    - A note far above a low cutoff is very low, so that the values against it look high: as it is, the inharmonic part stays at about -110 dBFS or lower;
      HP at a high cutoff leaves the Osc's own aliasing near 24 kHz as it is
    - The Distortion FX (ADAA): Sin -85 dB or lower below 5 kHz with any Distortion Drive; Saw -52 dB at the most (127)
    - The Osc alone (all the waves but the Multi Saw and Sin with its modulation, the FM, whose aliasing is a part of the sound): -57 dB or lower;
      Tri folded -82 dB or lower below 5 kHz, with a little more above 12 kHz at a high note with a high Fold Gain (C7: -45 dB, near 24 kHz)
    - The self-oscillation: its 3rd harmonic folding back -88 dB or lower, as it fades out from Cutoff 111 to 116
    - A high Resonance at Cutoff 127 into a high Distortion Drive (120-127) folds back the most: -34 dB below 5 kHz (as v3.24.0)


## Writing to the Flash

- Writing the user programs (Write Program) writes the tables in the RAM at once, and defers the writing of the flash (about 50-100 ms, which stops both cores)
  to the Output Fader ("pra32-u2-output-fader.h"):
    - Fades out the output (>= 3 ms), writes the silence to the whole ring buffer (the DMA keeps playing it), and mutes the I2S DAC (`PRA32_U2_I2S_DAC_MUTE_OFF_PIN`)
    - Writes the flash (`PRA32_U2_ProgramFlash_commit()` of "pra32-u2-program-flash.h"), and then unmutes the I2S DAC and fades in the output
- The user programs and the panel parameters are kept at the end of the flash (`PRA32_U2_USE_EMULATED_EEPROM`), in the sector and the layout
  of the emulated EEPROM of Arduino-Pico (used before), without a copy of them in the RAM ("pra32-u2-program-flash.h"):
    - Read directly from the flash at power-on; written by erasing the sector and programming its first 12 pages of 256 bytes,
      each made on the stack from the tables (the bytes that the parameters do not use are 0xFF, not kept)
    - The synths of PRA32-U2/M share the program table (as the flash), so that a user program written by one of them is the same in all
    - Copying a UF2 file (e.g. a new version) keeps them, as the UF2 file does not write that part of the flash
- A program read at power-on is checked only by its first 2 bytes ('U' and its number) and by each value being below 128:
  there is no version or checksum, so a version that changed the meaning of a parameter would read the old programs in the new meaning


## Files and Tools

- [PRA32-U2 Demo](../demo/README.md): "pra32-u2-m-make-wav-file-from-smf.cc" (GCC) renders a Standard MIDI File with PRA32-U2/M to a WAV file on PC
  ("pra32-u2-m-make-wav-file-from-smf-cc.bat" on Windows), for checking a change of the sound:
    - "pra32-u2-sample.mid", which "pra32-u2-generate-sample-smf.rb" (Ruby) makes: the sample of PRA32-U2 (MIDI Channel 1 only, which the Main Synth plays as PRA32-U2 does);
      "pra32-u2-make-sample-wav-file-cc.bat" renders it on Windows
    - The demo song "pra32-u2-m-demo-ode-to-joy.mid": PRA32-U2/M (the 4 synths)

    ```
    cd demo
    g++ -O2 -std=gnu++17 pra32-u2-m-make-wav-file-from-smf.cc -o pra32-u2-m-make-wav-file-from-smf
    ./pra32-u2-m-make-wav-file-from-smf pra32-u2-sample.mid pra32-u2-sample.wav
    ```

- GitHub Actions "PRA32-U2 Build (UF2, Native, and Web)" (".github/workflows/pra32-u2.yml", manual runs): builds the UF2 files and PRA32-U2 Web, and PRA32-U2 Native
  only with `native` or `release_tag` (it takes the longest, about 10 min); commits the UF2 files and PRA32-U2 Web to the selected branch
  with `commit_package`, and attaches the PRA32-U2 Native packages to the GitHub Release of `release_tag` (they are not committed, as each is about 22 MB in the history; those of every run are in the artifacts of the run)


## Release

Basically, a release goes as follows:

1. Check it on the device: PRA32-U2, PRA32-U2/M, and PRA32-U2/M/P Headless, whose UF2 files are released (/P and /M/P with the panel are built by the users)
2. In CHANGELOG.md, set the date of the version (instead of "2026-??-??"), and "Tested with Arduino-Pico version"
3. Change the version: `PRA32_U2_VERSION` in "Digital-Synth-PRA32-U2.ino", "Digital-Synth-PRA32-U2-M.ino", and the 4 files in "customization-examples";
   `APP_NAME_VERSION` in "pra32-u2-editor.html"; `_version` in the 3 program JSON files (the 2 files in "presets" and "demo/pra32-u2-m-demo-ode-to-joy.json"); the headings of README.md and README.ja.md,
   and the dates under them ("YYYY-MM-DD ISGK Instruments"); the License of README.md; the Info page in README-PRA32-U2-P.md;
   and the Version and the Date of "docs/midi-implementation-chart.md", all of them at every release
   (the other documents have no version or date);
   if Arduino-Pico, the Arduino MIDI Library, or Emscripten was updated, also check the licenses in "bin/licenses" and "PRA32-U2-Web/licenses"
4. Estimate the load with `sh load-estimate/pra32-u2-load-estimate.sh` (it takes the version from "Digital-Synth-PRA32-U2.ino"),
   and replace the tables in [PRA32-U2 Load Estimate](../load-estimate/README.md) with those printed;
   if the sound of the Osc, the Filter, or the Distortion FX changed, also measure the aliasing with `sh aliasing-measurement/pra32-u2-aliasing-measurement.sh`
   and the worktree of the last release, and replace the tables (and the results) in [PRA32-U2 Aliasing Measurement](../aliasing-measurement/README.md)
5. Commit them all as "vX.Y.Z"
6. Run "PRA32-U2 Build" on develop with `commit_package` only, for the UF2 files and PRA32-U2 Web
   (`load_estimate` is for an estimate without arduino-cli at hand: the tables are in the summary of the run, and they are committed by hand)
7. Merge develop into main by a pull request
8. Make the GitHub Release as a draft ("Save draft"): the tag "vX.Y.Z" on main (made when the release is published), and the notes "# Digital Synth PRA32-U2 vX.Y.Z", the line of what it is,
   and "## Changelog" with the version of this release only; write "#N" (a program, a CC, ...) as "#&#8203;N" (with a zero-width space),
   so that GitHub does not link it to an issue or a pull request
9. Run "PRA32-U2 Build" on main with `release_tag` "vX.Y.Z", which attaches the PRA32-U2 Native packages to the draft;
   check them in the draft, and publish the release (so that it is published with the packages)
10. Add the next version to CHANGELOG.md ("vX.Y.Z (2026-??-??)", with "Tested with Arduino-Pico version")

- In the commit messages too, "#N" is linked to an issue or a pull request: write the name of a program instead (e.g. "Sync Lead"), or "CC 112"
- For the maintainer: after a release, update PRA32-U2 Editor and PRA32-U2 Web on the official page
  ([risgk.github.io](https://github.com/risgk/risgk.github.io)): copy "pra32-u2-editor.html" and "pra32-u2-web-synth.js"
  of main to "digital-synth-pra32-u2" there, and the development version too, "pra32-u2-editor-dev.html" (the copy with
  "pra32-u2-web-synth-dev.js" in place of "pra32-u2-web-synth.js") and "pra32-u2-web-synth-dev.js" (not needed for a fork)
