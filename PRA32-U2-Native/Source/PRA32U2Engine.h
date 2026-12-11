#pragma once

// A wrapper of the PRA32-U2 core, without JUCE.
// The core runs at 48 kHz only (see PRA32U2Resampler for other sampling rates)

#include <cstdint>
#include <memory>
#include <string>

class PRA32U2Engine {
public:
  static constexpr int kSamplingRate = 48000;

  struct ParameterInfo {
    uint8_t     controlNumber;
    const char* name;
  };

  // The sound parameters (the same as the parameters of the programs, s_program_table_parameters of the core)
  static int                  getNumParameters();
  static const ParameterInfo& getParameterInfo(int index);

  // The markers of the slider of a sound parameter, the same as PRA32-U2 Editor (e.g. 0, 26, 51, 77, 102, and 127
  // for "Osc 1 Wave"). Returns the number of the markers (0 if none), and sets markerValues to the values
  static int getMarkers(uint8_t controlNumber, const uint8_t** markerValues);

  // The markers that the slider of a sound parameter snaps to while dragged (within kSnapDistance), the same as
  // PRA32-U2 Editor: those of the switches of 2, 3, and 6 choices (e.g. "Osc 1 Wave"), and the wave tables of
  // "Osc 1 Morph" with Osc 1 Wave WT (osc1Wave: the value of Osc 1 Wave); not the others (e.g. the center of [- to +],
  // and "Filter Mode", which changes smoothly). Returns the number of the markers (0 if none)
  static constexpr int kSnapDistance = 4;
  static int getSnapMarkers(uint8_t controlNumber, uint8_t osc1Wave, const uint8_t** markerValues);
  static bool isOsc1Wave(uint8_t controlNumber);

  // Whether a sound parameter is randomized by "Randomize FX", the same as PRA32-U2 Editor (e.g. "Chorus Level")
  static bool isRandomizedAsFx(uint8_t controlNumber);

  // The text of a controller value, the same as PRA32-U2 Editor (e.g. "26 [Sqr]", "67 [+3]", or "100"); osc1Wave is
  // the value of Osc 1 Wave, by which Osc 1 Shape and Osc 1 Morph are shown (e.g. "64 [50%]" with Pls), and relatedValue
  // that of EG Mod Dst (for EG Mod Amt), LFO Mod Dst (for LFO Mod Amt), or LFO Wave (for LFO Rate), by which they are
  // shown (e.g. "97 [+2]" with P, and "64 [189]" with Nos)
  static std::string getValueText(uint8_t controlNumber, uint8_t value, uint8_t osc1Wave = 0, uint8_t relatedValue = 0);

  // The value of Osc 1 Wave now (for getValueText())
  uint8_t getOsc1Wave() const;

  // The value of EG Mod Dst (for EG Mod Amt), LFO Mod Dst (for LFO Mod Amt), or LFO Wave (for LFO Rate) now, 0 for the
  // others (for getValueText())
  uint8_t getRelatedValue(uint8_t controlNumber) const;

  // m: PRA32-U2/M, the 4 synths by the MIDI channels (only if built with PRA32_U2_ENGINE_M, for PRA32-U2/M/P Web;
  // one at most in a process)
  explicit PRA32U2Engine(bool m = false);
  ~PRA32U2Engine();

  PRA32U2Engine(const PRA32U2Engine&) = delete;
  PRA32U2Engine& operator=(const PRA32U2Engine&) = delete;

  // Handles a MIDI channel voice message (all channels are received, i.e. Omni On).
  // System messages (including SysEx) are ignored
  void handleMidiMessage(const uint8_t* data, int size);

  void controlChange(uint8_t controlNumber, uint8_t value);
  uint8_t getControllerValue(uint8_t controlNumber) const;

  // Processes 1 sample at 48 kHz (-1.0 to +1.0)
  void process(float& left, float& right);

#if !defined(PRA32_U2_ENGINE_M)
  // PRA32-U2 Native: the Synth ID (0-3, as the Main Synth and the Sub Synths 1-3 of PRA32-U2/M: their own drift,
  // start phases, LFOs, and noise), for the instances layered in the host; the parameters are kept when it changes
  int  getSynthId() const;
  void setSynthId(int synthId);
#endif  // !defined(PRA32_U2_ENGINE_M)

private:
  struct Impl;
  std::unique_ptr<Impl> m_impl;
};
