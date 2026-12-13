# PRA32-U2 Native

- <https://github.com/risgk/digital-synth-pra32-u2>

PRA32-U2 Native: a software synthesizer (VST3 plugin and standalone application) version of Digital Synth PRA32-U2

- PRA32-U2 for PCs: a VST3 plugin and a standalone application, built with [JUCE](https://juce.com)
- PRA32-U2 (the hardware) is the main, and PRA32-U2 Native follows it, so the sound may change in later versions
    - The changes of the sound are noted in "CHANGELOG.md" of PRA32-U2 as far as possible
- The signal processing is the same as PRA32-U2 (Digital-Synth-PRA32-U2/*.h are used as they are)
- Version: the same as PRA32-U2 (`PRA32_U2_VERSION` in "Digital-Synth-PRA32-U2.ino"), shown at the top of the editor
- Binaries: in the assets of each [GitHub Release](https://github.com/risgk/digital-synth-pra32-u2/releases) (from v3.9.0), built and validated (pluginval) by GitHub Actions ("PRA32-U2 Build (UF2, Native, and Web)" in ".github/workflows/pra32-u2.yml")
    - Windows (x64), VST3 and Standalone: "PRA32-U2-Native-v*-Windows-x64.zip"
        - Not signed, so Windows SmartScreen may warn
    - Mac (macOS 11 or later, Universal: Apple silicon and Intel), VST3, AU, and Standalone: "PRA32-U2-Native-v*-macOS-Universal.zip"
        - Not signed with a Developer ID and not notarized, so Gatekeeper blocks them
          (e.g. "cannot be opened because Apple cannot check it for malicious software", or "is damaged", and the host fails to load the plugin)
        - Remove the quarantine attribute in Terminal, in the folder of the extracted files (not needed for the binaries built on your Mac):
          `xattr -dr com.apple.quarantine "PRA32-U2 Native.vst3" "PRA32-U2 Native.component" "PRA32-U2 Native.app"`
        - AU is also validated with auval
    - Linux (x64, glibc 2.35 or later, e.g. Ubuntu 22.04 or later), VST3 and Standalone: "PRA32-U2-Native-v*-Linux-x64.zip"
    - Developed mainly with Cubase on Windows (not every version is tested with every host)
        - The Mac and Linux binaries are not tested (only validated by GitHub Actions)
    - Or build from the source (see "How to Build")


## Features

- No GUI of its own (only the standard JUCE components)
    - VST3, AU, and Standalone: a generic parameter editor (sliders and values, the same as JUCE's,
      with wider parameter names, and the names and the values left-justified)
        - The sound parameters are shown in the same order as PRA32-U2 Editor, with the supplements in [] in the names
        - The sliders have the markers and the thumbs (16 px) as in PRA32-U2 Editor, 2 px a step (e.g. 6 markers for "Osc 1 Wave"); dragged near a marker
          of a switch (e.g. "Osc 1 Wave", and "Osc 1 Morph" with Osc 1 Wave WT), the thumb snaps to it, as in PRA32-U2 Editor
        - The header shows the name and the version, and the "Program Change"
          button (the same style as the "Options" button of the Standalone) sends Program Change #16-31 (the Factory Presets, e.g. "#16 Synth Pad")
          to itself (not the host's presets, so that the host does not change the sound when it loads the project)
        - The "Randomize Synth" and "Randomize FX" buttons in the header work as in PRA32-U2 Editor
          ("Randomize Synth" sends Program Change #127 to itself)
        - The "Synth ID" button in the header selects the Synth ID (0-3, 0 by default) of the instance, as the Main Synth and
          the Sub Synths 1-3 of PRA32-U2/M: their own drift, start phases, LFOs, and noise, so that the instances layered in the host
          are not all the same; kept in the plugin state (not a parameter), with the parameters kept when it changes
        - All Sound Off (e.g. "Panic" of PRA32-U2 Editor) brings the drift, the start phases, and the LFOs of the instance back to the start,
          so that the instances layered in the host go the same way from there, however apart they were started
          (nearly: not the FX, e.g. the Chorus and the Delay, nor the noise, nor in the Open modes of Breath Amp Mode; the host's effect plugins may be used instead)
        - The parameters named "---" can be moved in the host's generic parameter editor, but do nothing
        - The host's generic parameter editor can also be used (the parameters are in the order of the control numbers)
    - Standalone: the "Options" menu (JUCE's): "Audio/MIDI Settings...", "Save current state...", "Load a saved state...",
      and "Reset to default state"
- MIDI input: all channels are received (Omni On)
    - Note On/Off, Control Change, Program Change, Pitch Bend, Polyphonic/Channel After Touch
    - SysEx and system messages are ignored
- Parameters: the sound parameters of PRA32-U2 (the same as the parameters of the programs)
    - The names are the same as in PRA32-U2 Editor, after the control numbers,
      so that the hosts that show only the beginning of the names show the control numbers
        - VST3 and AU: without the supplements in [] (e.g. "CC#102 Osc 1 Wave"), so that the names are not too long
          (e.g. Cubase omits the middle of a long name); the values show them (e.g. "0 [Saw]")
        - Standalone: with the supplements (e.g. "CC#102 Osc 1 Wave [Saw|Sqr|Tri|Sin|WT|Pls]")
    - Each parameter has the same value as its Control Change (0-127; the normalized value is CC / 127, i.e. 127 = 1.0)
    - The control numbers are the base of the compatibility, the same as PRA32-U2 (and PRA32-U2 Editor)
        - The parameter numbers (indices, and the VST3 parameter IDs) are the same as the control numbers (CC#0-127)
        - The plugin state (the host's project, and the Standalone's settings) stores the values by the control numbers
          (and the version of PRA32-U2 Native that stored it)
        - The parameters not in the plugin state (e.g. added in a later version) are set to the values of "#23 Initial",
          as in PRA32-U2 Editor
        - The control numbers that are not the sound parameters have the parameters named "---" (e.g. "CC#1 ---"),
          which do nothing and cannot be automated (these controls work by MIDI, e.g. CC#1 Modulation Wheel)
        - The hosts list the parameters in the order of the control numbers;
          the Standalone shows only the sound parameters, in the same order as PRA32-U2 Editor
    - The values are shown as in PRA32-U2 Editor (e.g. "26 [Sqr]", "67 [+3]")
    - The default values are the values of Program #0 (the synth is initialized with Program #0)
        - To reset all the parameters to Program #0: "Options" > "Reset to default state" (Standalone),
          or send Program Change #0 (e.g. from the host or PRA32-U2 Editor)
    - The parameter changes by the host are sent to the synth as Control Changes
    - The values changed by MIDI (Control Changes, Program Changes, PRA32-U2 Editor) are reflected to the parameters
    - The parameters are saved in the host's project (the plugin state)
    - One synth, as PRA32-U2 (not PRA32-U2/M): no Voice Group Mode (CC#80 is "---");
      for a unison or layers, use 2-4 instances with the same MIDI in the host, each with its own "Synth ID" (and e.g. Fine Tune and Pan a little apart)
- Sampling rate: the signal processing runs at 48 kHz only, and its output is resampled to the host sampling rate
    - At 48 kHz, no resampling (no latency)
    - At other sampling rates, a windowed sinc resampler (48 taps at 48 kHz) is used,
      with a latency of 24 samples at 48 kHz (0.5 ms; reported to the host)
    - The MIDI events are handled at the corresponding samples at 48 kHz


## Using with PRA32-U2 Editor

- Connect "pra32-u2-editor.html" to PRA32-U2 Native with a virtual MIDI cable
    - On Windows, [loopMIDI](https://www.tobias-erichsen.de/software/loopmidi.html) is recommended
    - On Mac, a virtual MIDI bus (port) can be created by using the IAC bus
    - On Linux, "Midi Through Port-0" (ALSA) can be used (if it is not found, run `sudo modprobe snd-seq-dummy`)
- Standalone: select the virtual MIDI cable as the MIDI input in "Options" > "Audio/MIDI Settings..."
- VST3: route the virtual MIDI cable to the track of PRA32-U2 Native in the host


## Limitations

- "Write Parameters to Program" (CC #87 and #106) writes the program to the memory only,
  so the written programs are lost when the plugin (application) is closed
    - PRA32-U2 Editor stores the user programs in the Web browser
- The control panel (PRA32-U2/P) and the step sequencer are not supported
- PRA32-U2/M (Multi-Timbre Edition) is not supported
- MIDI output is not supported


## How to Build

- Requirements: CMake 3.22 or later, a C++17 compiler, and Git (JUCE is downloaded by CMake)
    - To use a local JUCE checkout, add `-DPRA32_U2_NATIVE_JUCE_DIR=<path to JUCE>` to the configure command
- Windows (Visual Studio 2022): run "PRA32-U2-Native-build-windows.bat" in this folder, or:

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

- macOS (Xcode):

```
cmake -S . -B build -G Xcode
cmake --build build --config Release
```

- Linux (e.g. Ubuntu; libasound2-dev, libfreetype-dev, libfontconfig1-dev, libx11-dev, libxrandr-dev,
  libxinerama-dev, libxcursor-dev, libxcomposite-dev, and libxext-dev are needed):

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

- The outputs are in "build/PRA32_U2_Native_artefacts/Release/" ("VST3/PRA32-U2 Native.vst3", "Standalone/", and "AU/" on Mac)
- The source files
    - "Source/PRA32U2Engine.cpp": the only file that includes the PRA32-U2 core
    - "Source/PRA32U2NativeCompat.h": the compatibility definitions for PCs
      (e.g. `__attribute__((...))` is removed, and `__builtin_clz()` is defined, for MSVC)
    - "Source/PRA32U2Resampler.*": the resampler from 48 kHz
    - "Source/PRA32U2Renderer.*": the engine at 48 kHz + the resampler + the MIDI event scheduling
    - "Source/PluginProcessor.*": the JUCE plugin (VST3 / AU / Standalone)
    - "Source/PluginEditor.*": the editor (the generic parameter editor, for all the formats)


## License

- The source files in this folder (as well as PRA32-U2): [CC0 1.0](../LICENSE)
- The binaries of PRA32-U2 Native: [GNU AGPLv3](LICENSE-AGPLv3.txt), because they include the JUCE framework
  (licensed under the AGPLv3; the commercial JUCE licence is not used)
    - The source code: this folder of <https://github.com/risgk/digital-synth-pra32-u2>
    - JUCE 8.0.15: <https://github.com/juce-framework/JUCE>
    - The VST3 SDK (included in JUCE): MIT License, Copyright (c) 2025, Steinberg Media Technologies GmbH
    - VST is a registered trademark of Steinberg Media Technologies GmbH
- The binary packages (zip files) include "LICENSE-AGPLv3.txt", this "README.md", the license of JUCE
  ("LICENSE-JUCE.md", "LICENSE.md" in JUCE), and the license of the VST3 SDK
  ("LICENSE-VST3-SDK.txt", "modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt" in JUCE)
