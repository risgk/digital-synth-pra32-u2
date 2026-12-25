# PRA32-U2 Web

- <https://github.com/risgk/digital-synth-pra32-u2>

PRA32-U2 Web: a software synthesizer version of Digital Synth PRA32-U2 that runs in a Web browser, built into PRA32-U2 Editor

- The signal processing is the same as PRA32-U2 (Digital-Synth-PRA32-U2/*.h are used as they are),
  compiled to WebAssembly with the renderer of [PRA32-U2 Native](../PRA32-U2-Native/README.md)
  (PRA32U2Engine, PRA32U2Renderer, and PRA32U2Resampler)
- Version: the same as PRA32-U2 (`PRA32_U2_VERSION` in "Digital-Synth-PRA32-U2.ino"), shown in the console of the Web browser
- "pra32-u2-web-synth.js" (in the parent folder, next to "pra32-u2-editor.html"): the built file
    - The WebAssembly binary (about 400 KB) and the AudioWorkletProcessor are embedded, so that it works
      both on a Web server (e.g. GitHub Pages) and with a local file ("file://")
    - Without this file, PRA32-U2 Editor works as before (MIDI Out only)


## How to Use

- Open "pra32-u2-editor.html" (a local file, or on a Web server) with Google Chrome or Microsoft Edge (recommended)
- Select "PRA32-U2 Web (Built-in)" in the list "MIDI Out"
    - Or "PRA32-U2 Web (Built-in, +6 dB)": 6 dB louder (x 2), closer to other sounds, with a soft clip that rounds off the peaks above -2 dBFS
        - Without "+6 dB", it sounds as PRA32-U2 does (e.g. to compare with it)
        - With a high Amp Gain, the peaks rounded off can be heard as a little distortion
    - PRA32-U2 Web starts with the program #0, as PRA32-U2 does; "Send Current" sends the current parameters of PRA32-U2 Editor to it
    - Or "PRA32-U2/M/P Web (Built-in)" (or with "+6 dB"): PRA32-U2/M, the 4 synths by the MIDI channels (the Basic Channel 1 at first),
      with the Layering and the Round Robin, as "Digital-Synth-PRA32-U2-M.ino" (by "pra32-u2-m-midi.h" of the core)
        - Select the synth in "MIDI Ch" of PRA32-U2 Editor: e.g. 2 for the Sub Synth 1, with Voice Group Mode not Off (RR3 in the presets) (see PRA32-U2/M in the README.md of PRA32-U2)
        - The Main Synth starts with the program #0 and the Sub Synths 1-3 with #1-3; the Sub Synths sound only while the Main Synth is not in Poly
        - PRA32-U2 Web and PRA32-U2/M/P Web keep their own states; the one selected sounds
        - With the Panel Channel of PRA32-U2/M/P, for "Panel & Step Sequencer" of PRA32-U2 Editor (see "Panel Channel" in README-PRA32-U2-P.md)
    - The user programs (#0-15) start as they are at first on PRA32-U2 (the same as the Presets #16-31) at each load of the page:
      not those of PRA32-U2, nor the User Presets of PRA32-U2 Editor; those written by "Write" are kept until the page is closed
- Play the keyboard of PRA32-U2 Editor, or a MIDI keyboard selected in "MIDI In 1-4"
    - Web browsers start the audio only after a user operation in the page (e.g. a click, a tap, or a key press),
      so click the page once before playing a MIDI keyboard (clicking the keyboard of PRA32-U2 Editor also starts the audio)
    - While the audio is not started, "PRA32-U2 Web: Click (or tap) to start the audio" is shown at the bottom of the page
      (from when PRA32-U2 Web is chosen in MIDI Out, e.g. as PRA32-U2 Editor opens with it chosen; nothing is sent to it then)
- Web browsers
    - Google Chrome, Microsoft Edge (Windows, Mac, Linux, Android): recommended
      (Web MIDI API, i.e. "MIDI In" and "MIDI Out" to the devices, needs a permission)
    - Firefox: Web MIDI API needs a permission (a site permission add-on)
    - Safari (Mac, iPhone, iPad) and all the Web browsers on iPhone and iPad: Web MIDI API is not supported,
      so only the keyboard of PRA32-U2 Editor can be used to play PRA32-U2 Web (MIDI devices cannot be used)
- Multiple windows (tabs) can be opened, and each of them has its own PRA32-U2 Web
    - PRA32-U2 Editor receives all the MIDI channels from "MIDI In" and sends them to "MIDI Out" (Omni On)
    - The windows share the current parameters and the user presets stored in the Web browser (localStorage)


## Specifications

- The same as PRA32-U2 Native (MIDI, parameters, and sampling rate), except:
    - Sampling rate: 48 kHz is requested to the Web browser (no resampling);
      at other sampling rates, the output is resampled as in PRA32-U2 Native
    - The MIDI messages are handled at the beginning of the next audio block (128 samples, about 2.7 ms at 48 kHz)


## Limitations

- "Write Parameters to Program" (CC #87 and #106) writes the program to the memory only,
  so the written programs are lost when the window is closed or reloaded
    - PRA32-U2 Editor stores the user programs in the Web browser
- The control panel of PRA32-U2/P (the keys, the VRs, and the display) is not supported; the Panel and Step Sequencer Parameters only by the Panel Channel of PRA32-U2/M/P Web
- PRA32-U2/M (Multi-Timbre Edition): only as PRA32-U2/M/P Web (Built-in)


## How to Build

- Requirements: [Emscripten](https://emscripten.org) (em++ and Node.js; installed with emsdk) and Git
    - Built with Emscripten 6.0.12 (`EMSDK_VERSION` in ".github/workflows/pra32-u2.yml")
- Install Emscripten (emsdk), once (in any folder, outside this repository):

```
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install 6.0.12
./emsdk activate 6.0.12
```

- On Windows (Command Prompt): `emsdk install 6.0.12` and `emsdk activate 6.0.12` (without "./")
- Set up the environment variables (PATH, etc.) in each new terminal:
    - Linux and macOS: `source <emsdk folder>/emsdk_env.sh`
    - Windows (Command Prompt): `<emsdk folder>\emsdk_env.bat`
- Build in this folder ("PRA32-U2-Web"), and test (optional):

```
node pra32-u2-web-build.js
node pra32-u2-web-test.js
```

- The output: "../pra32-u2-web-synth.js"
- GitHub Actions: "PRA32-U2 Build (UF2, Native, and Web)" in ".github/workflows/pra32-u2.yml"
  builds and tests "pra32-u2-web-synth.js" (and commits it with "commit_package")
- The source files
    - "Source/PRA32U2WebMain.cpp": the C API for the AudioWorkletProcessor
      (the source files of PRA32-U2 Native in "../PRA32-U2-Native/Source/" are used as they are)
    - "pra32-u2-web-synth-processor.js": the AudioWorkletProcessor (runs the WebAssembly)
    - "pra32-u2-web-synth-main.js": the main thread part (the virtual MIDI output for PRA32-U2 Editor)
    - "pra32-u2-web-build.js": the build script
    - "licenses": the licenses of the software in the WebAssembly binary, which the build script puts at the beginning of the output
    - "pra32-u2-web-test.js": the test of the built file with Node.js (plays the Factory Presets
      at 48 kHz, 44.1 kHz, and 96 kHz, and checks that they are silent after the note off; and PRA32-U2/M/P Web by the channels,
      its Step Sequencer by the Panel Channel, and a flood of Program Changes: no stuck notes, and the last program set)


## License

- [CC0 1.0](../LICENSE) (the same as PRA32-U2; JUCE is not used)
- "../pra32-u2-web-synth.js" contains parts of the C and C++ libraries of Emscripten, under their own licenses:
  Emscripten, musl, and LLVM (libc++ and libc++abi). They are in the "licenses" folder, and at the beginning of the file
