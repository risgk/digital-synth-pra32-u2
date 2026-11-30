// PRA32-U2 Aliasing Measurement: renders a single note with PRA32-U2 Native to raw float (mono, the left, 48 kHz) on stdout
//
//   pra32-u2-render-note <Osc 1 Wave> <Osc 1 Shape> <Osc 1 Morph> <note> <Filter Cutoff> <Filter Resonance> <Filter Drive>
//                        [<Filter Mode> [<Distortion Drive> [<Mixer Noise/Sub Osc>]]]
//
// From Program #0, with Osc 1 alone, no modulation (no Osc Drift, LFO, EG Amt, or Key Track), the Amp at full Sustain,
// and FX Routing Dry, or Dst with a Distortion Drive (-1: Dry; Chorus Mix 0, Delay Level 0), and no Noise or Sub Osc
// unless given (64: none, 127: Sub Osc 100%); 1 s after the note on, 65536 samples (1.4 s)
#include "PRA32U2Engine.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

static PRA32U2Engine engine;
static void cc(int number, int value) { engine.controlChange(number, value); }
static void process(long n) { float l, r; for (long i = 0; i < n; i++) { engine.process(l, r); } }

int main(int argc, char** argv) {
  if (argc < 8) { fprintf(stderr, "usage: %s wave shape morph note cutoff resonance drive [mode [distortion [noise_sub]]]\n", argv[0]); return 1; }
  int a[10] = {0, 0, 0, 0, 0, 0, 0, 0, -1, 64}; for (int i = 0; i < argc - 1 && i < 10; i++) { a[i] = atoi(argv[i + 1]); }
  uint8_t program_change[2] = {0xC0, 0}; engine.handleMidiMessage(program_change, 2);
  process(4800);
  cc(102, a[0]); cc(47, a[1]); cc(20, a[2]);                  // Osc 1 Wave, Shape, Morph
  cc(21, 0); cc(23, a[9]); cc(82, 0);                         // Osc Mix: Osc 1 alone, Noise/Sub Osc, Osc Drift 0
  cc(45, 0); cc(13, 64); cc(25, 64); cc(1, 0);                // LFO Depth 0, LFO Osc/Filter Amt 0, Modulation 0
  cc(46, 0); cc(5, 0);                                        // Voice Mode Pol, Portamento 0
  cc(39, a[7]); cc(74, a[4]); cc(71, a[5]); cc(31, a[6]);     // Filter Mode, Cutoff, Resonance, Drive
  cc(24, 64); cc(9, 64);                                      // Filter EG Amt 0, Key Track 0
  cc(36, 0); cc(105, 0); cc(52, 0); cc(53, 64); cc(54, 127); cc(55, 64); cc(15, 100);  // Amp EG: A 0, S 127; Amp Gain 100
  if (a[8] >= 0) { cc(77, 0); cc(95, a[8]); cc(93, 0); cc(94, 0); } else { cc(77, 127); }  // FX Routing Dst (Distortion Drive), or Dry
  process(24000);
  uint8_t note_on[3] = {0x90, (uint8_t)a[3], 100}; engine.handleMidiMessage(note_on, 3);
  process(48000);
  std::vector<float> out(65536);
  for (float& v : out) { float r; engine.process(v, r); }
  fwrite(out.data(), sizeof(float), out.size(), stdout);
  return 0;
}
