// PRA32-U2 Panel Test: the Step Sequencer and the values shown of PRA32-U2/M/P (the core: "pra32-u2-control-panel.h"
// and "pra32-u2-m-midi.h"), built on a PC as PRA32-U2/M/P Web is (without the panel itself: no keys, no knobs, and no
// display), and driven by the Panel Channel and MIDI Clocks (Seq Clock Src Ext). The notes are taken as Panel MIDI Tx
// (Nte) transmits them, by UART MIDI (a stand-in here), with the clock that they come at.
//
//   mkdir -p tests/build && g++ -std=c++17 -O2 -o tests/build/pra32-u2-panel-test tests/pra32-u2-panel-test.cpp && tests/build/pra32-u2-panel-test
//
// (in the folder of the repository; "tests/build/" is not kept). Prints the results, and exits with 1 if a test fails

#define PRA32_U2_ENABLE_POLY_ON_1_CORE
#define PRA32_U2_USE_CONTROL_PANEL
#define PRA32_U2_USE_PANEL_CHANNEL
#define PRA32_U2_ENABLE_LAYERING
#define PRA32_U2_NUMBER_OF_SYNTHS              (4 + 3)
#define PRA32_U2_ANALOG_INPUT_DENOMINATOR      (480)
#define PRA32_U2_VERSION                       "v?.?.?    "
#define PRA32_U2_USE_UART_MIDI

#include "../PRA32-U2-Native/Source/PRA32U2NativeCompat.h"

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

// The notes transmitted (by the stand-in of UART MIDI), with the clock that they come at
struct TxNote {
  bool    on;  // a Note On of velocity 0 as a Note Off
  uint8_t pitch;
  uint8_t velocity;
  int     clock;
};
static std::vector<TxNote> s_tx_notes;
static int                 s_clock = 0;

namespace midi {
enum MidiType { Clock = 0xF8, Start = 0xFA, Stop = 0xFC };
}

struct UartMidiStandIn {
  void sendNoteOn(uint8_t pitch, uint8_t velocity, uint8_t) { s_tx_notes.push_back({ velocity > 0, pitch, velocity, s_clock }); }
  void sendNoteOff(uint8_t pitch, uint8_t, uint8_t) { s_tx_notes.push_back({ false, pitch, 0, s_clock }); }
  void sendRealTime(midi::MidiType) {}
  void sendControlChange(uint8_t, uint8_t, uint8_t) {}
};
static UartMidiStandIn UART_MIDI;

uint8_t g_midi_ch = 0;

#include "../Digital-Synth-PRA32-U2/pra32-u2-common.h"
#include "../Digital-Synth-PRA32-U2/pra32-u2-synth.h"
#include "../Digital-Synth-PRA32-U2/pra32-u2-value-display.h"

typedef uint8_t byte;

PRA32_U2_Synth<false, false, true, 0, false> g_synth;
PRA32_U2_Synth<true,  false, true, 1, true>  g_sub_1_synth;
PRA32_U2_Synth<true,  false, true, 2, true>  g_sub_2_synth;
PRA32_U2_Synth<true,  false, true, 3, true>  g_sub_3_synth;
boolean g_synth_is_in_polyphonic_mode = true;

#include "../Digital-Synth-PRA32-U2/pra32-u2-control-panel.h"
#include "../Digital-Synth-PRA32-U2/pra32-u2-m-midi.h"

static const uint8_t PANEL_CH = 15;  // The Panel Channel (1-16): the Basic Channel 1 + 14

static int s_failures = 0;
static int s_checks   = 0;

static void check(bool ok, const std::string& what) {
  ++s_checks;
  if (!ok) {
    ++s_failures;
    std::printf("FAILED: %s\n", what.c_str());
  }
}

// A loop of the sketch: the panel (the Step Sequencer and its notes), and the synths for 64 frames, as
// PRA32U2Engine::process() (so that the noise, by which the probability goes, runs as on the device)
static void run_loop() {
  processOnePendingProgramChange();
  PRA32_U2_ControlPanel_update_control();
  for (int i = 0; i < 64; ++i) {
    PRA32_U2_FxBusSample fx_bus;
    clear_fx_bus(fx_bus);
    PRA32_U2_StereoSample main_output = g_synth.process<false, true>(0, 0);
    g_synth.add_to_fx_bus(main_output, fx_bus);
    g_synth.process_fx(fx_bus);
  }
}

static void panel_cc(uint8_t number, uint8_t value) {
  handleControlChange(PANEL_CH, number, value);
  run_loop();
}

// The clocks of the steps (Seq Step Note 16: 6 clocks a step), a loop after each clock (as a MIDI Clock in a loop)
static void run_steps(int steps) {
  for (int i = 0; i < steps * 6; ++i) {
    PRA32_U2_ControlPanel_on_clock();
    run_loop();
    ++s_clock;
  }
}

// The Step Sequencer from the start (by MIDI Start), with the notes before cleared
static void seq_restart() {
  PRA32_U2_ControlPanel_on_stop();
  run_loop();
  s_tx_notes.clear();
  s_clock = 0;
  PRA32_U2_ControlPanel_on_start();
}

// The notes played: [the clock of the Note On, the clock of the Note Off (-1 if still on)], with the pitch and velocity
struct PlayedNote {
  int     on_clock;
  int     off_clock;
  uint8_t pitch;
  uint8_t velocity;
};

static std::vector<PlayedNote> played_notes() {
  std::vector<PlayedNote> notes;
  for (const TxNote& e : s_tx_notes) {
    if (e.on) {
      notes.push_back({ e.clock, -1, e.pitch, e.velocity });
    } else {
      for (PlayedNote& n : notes) {
        if ((n.pitch == e.pitch) && (n.off_clock < 0)) {
          n.off_clock = e.clock;
          break;
        }
      }
    }
  }
  return notes;
}

static std::string display_text(uint8_t control_target, uint8_t value) {
  char text[5] = {};
  if (!PRA32_U2_ControlPanel_calc_value_display(control_target, value, text)) {
    return "";
  }
  return text;
}

static void set_all_velo_prm(uint8_t value) {
  for (int i = 0; i < 8; ++i) {
    panel_cc(70 + i, value);
  }
}

// The common settings: Seq Mode, Ext (MIDI Clock), 16th notes, Rx St/Sp On, Panel MIDI Tx Nte, the steps 0-7 on
// and active, 8 steps, Std, the pitches all different and not Off, Panel Play Velo 100
static void setup_panel() {
  panel_cc(53, 127);  // Panel Play Mode: Seq
  panel_cc(86, 127);  // Seq Clock Src: Ext
  panel_cc(92, 127);  // Seq Step Note: 16
  panel_cc(94, 127);  // Seq Rx St/Sp: On
  panel_cc(59, 64);   // Panel MIDI Tx: Nte
  panel_cc(93, 127);  // Seq On Steps
  panel_cc(90, 127);  // Seq Act Steps
  panel_cc(88, 32);   // Seq Num Steps: 8
  panel_cc(62, 0);    // Seq Pattern: Std
  panel_cc(55, 100);  // Panel Play Velo
  for (int i = 0; i < 8; ++i) {
    panel_cc(16 + i, static_cast<uint8_t>(30 + i * 8));  // Seq Pitch 0-7
  }
}

static void test_vel() {
  panel_cc(63, 0);    // Seq Prm Mode: Vel
  panel_cc(87, 51);   // Seq Gate Time: 3/6
  for (int i = 0; i < 8; ++i) {
    panel_cc(70 + i, static_cast<uint8_t>(10 + i * 10));
  }
  seq_restart();
  run_steps(8);
  std::vector<PlayedNote> notes = played_notes();
  check(notes.size() == 8, "Vel: 8 notes (" + std::to_string(notes.size()) + ")");
  for (size_t i = 0; i < notes.size(); ++i) {
    check(notes[i].on_clock == static_cast<int>(i) * 6, "Vel: the step " + std::to_string(i) + " on at its start");
    check(notes[i].off_clock == static_cast<int>(i) * 6 + 3, "Vel: the step " + std::to_string(i) + " 3/6");
    check(notes[i].velocity == 10 + i * 10, "Vel: the step " + std::to_string(i) + " the velocity of Seq Velo/Prm");
  }
}

static void test_gat() {
  panel_cc(63, 127);  // Seq Prm Mode: Gat
  panel_cc(87, 0);    // Seq Gate Time: 1/6 (not used with Gat)
  static const uint8_t values[8] = { 0, 26, 51, 77, 102, 127, 64, 13 };  // 1/6-6/6, 4/6, 2/6 (e.g. 13 rounded)
  static const int     gates[8]  = { 1, 2, 3, 4, 5, 6, 4, 2 };
  for (int i = 0; i < 8; ++i) {
    panel_cc(70 + i, values[i]);
  }
  seq_restart();
  run_steps(8);
  std::vector<PlayedNote> notes = played_notes();
  check(notes.size() == 8, "Gat: 8 notes (" + std::to_string(notes.size()) + ")");
  for (size_t i = 0; i < notes.size(); ++i) {
    check(notes[i].on_clock == static_cast<int>(i) * 6, "Gat: the step " + std::to_string(i) + " on at its start");
    // 6/6: off at the start of the next step, after its note on (legato)
    check(notes[i].off_clock == static_cast<int>(i) * 6 + gates[i],
          "Gat: the step " + std::to_string(i) + " " + std::to_string(gates[i]) + "/6 (off at " + std::to_string(notes[i].off_clock) + ")");
    check(notes[i].velocity == 100, "Gat: the step " + std::to_string(i) + " the velocity of Panel Play Velo");
  }
  // 6/6 (the step 5): the next note on before its note off, at the same clock
  if (notes.size() == 8) {
    int on_6 = -1, off_5 = -1;
    for (size_t k = 0; k < s_tx_notes.size(); ++k) {
      if ( s_tx_notes[k].on && (s_tx_notes[k].pitch == notes[6].pitch)) { on_6  = static_cast<int>(k); }
      if (!s_tx_notes[k].on && (s_tx_notes[k].pitch == notes[5].pitch)) { off_5 = static_cast<int>(k); }
    }
    check((on_6 >= 0) && (off_5 > on_6), "Gat: 6/6, the note on of the next step before the note off (legato)");
  }
}

// The probability by Seq Velo/Prm: the notes of many steps, against the expected (Prb: (the value + 4) / 8 of 16)
static void test_prb_rate(uint8_t value, double expected, const char* mode = "Prb") {
  set_all_velo_prm(value);
  seq_restart();
  const int steps = 4096;
  run_steps(steps);
  std::vector<PlayedNote> notes = played_notes();
  double rate     = static_cast<double>(notes.size()) / steps;
  // About 4 sigma of the binomial distribution (and 0 or all at 0 and 127)
  double tolerance = 4.0 * std::sqrt(expected * (1.0 - expected) / steps);
  char buff[160];
  std::snprintf(buff, sizeof(buff), "%s: Seq Velo/Prm %3d: %.4f of the steps played (%.4f expected)", mode, value, rate, expected);
  std::printf("  %s\n", buff);
  check(std::fabs(rate - expected) <= tolerance, buff);
  for (const PlayedNote& n : notes) {
    if (n.velocity != 100) {
      check(false, std::string(mode) + ": the velocity of Panel Play Velo");
      break;
    }
  }
}

static void test_prb() {
  panel_cc(63, 64);   // Seq Prm Mode: Prb
  panel_cc(87, 51);   // Seq Gate Time: 3/6
  for (uint8_t value : { 0, 3, 4, 32, 64, 100, 123, 124, 127 }) {
    test_prb_rate(value, ((value + 4) >> 3) / 16.0);
  }

  // Seq Gate Time 6/6: a step not played is a rest (the note before off at its start), and the notes played next to each
  // other legato
  panel_cc(87, 127);  // 6/6
  set_all_velo_prm(64);  // 8/16
  seq_restart();
  run_steps(512);
  std::vector<PlayedNote> notes = played_notes();
  bool all_one_step = true;
  for (const PlayedNote& n : notes) {
    if ((n.off_clock >= 0) && (n.off_clock != n.on_clock + 6)) {
      all_one_step = false;
    }
  }
  check(all_one_step, "Prb: 6/6, each note off at the start of the next step, played or not");
  check((notes.size() > 128) && (notes.size() < 384), "Prb: 6/6, about half of the steps played (" + std::to_string(notes.size()) + ")");

  // The rests: Seq Pitch 0 and the steps not On, never played; with 127 (always) the others always
  set_all_velo_prm(127);
  panel_cc(16 + 2, 0);  // Seq Pitch 2: Off
  panel_cc(93, 127 & ~(1 << (5 - 1)));  // Seq On Steps: the step 5 not On
  seq_restart();
  run_steps(64);
  notes = played_notes();
  bool rests_ok = true;
  for (const PlayedNote& n : notes) {
    int step = (n.on_clock / 6) % 8;
    if ((step == 2) || ((step == 5) && (n.velocity > 0))) {
      rests_ok = false;
    }
  }
  check(rests_ok, "Prb: Seq Pitch 0 and the steps not On, rests");
  check(notes.size() == 48, "Prb: 127, all the other steps played (" + std::to_string(notes.size()) + " of 48)");
  panel_cc(16 + 2, 30 + 2 * 8);
  panel_cc(93, 127);
}

// Seq Pattern 4x4: Seq Velo/Prm 4-7 added to 0-3 (64 as 0), to 0-127 (0 shifted too)
static void test_4x4() {
  panel_cc(62, 127);  // 4x4
  panel_cc(88, 16);   // Seq Num Steps: 4 (each shift)
  panel_cc(63, 127);  // Gat
  panel_cc(87, 0);
  for (int i = 0; i < 4; ++i) {
    panel_cc(70 + i, 0);  // 1/6
  }
  static const uint8_t shifts[4] = { 64, 64 + 26, 64 + 51, 127 };  // +0, +26, +51, +63: 1/6, 2/6, 3/6, 3/6 (4/6 from 77)
  static const int     gates[4]  = { 1, 2, 3, 3 };
  for (int i = 0; i < 4; ++i) {
    panel_cc(74 + i, shifts[i]);
  }
  seq_restart();
  run_steps(16);
  std::vector<PlayedNote> notes = played_notes();
  check(notes.size() == 16, "4x4 Gat: 16 notes (" + std::to_string(notes.size()) + ")");
  for (size_t i = 0; i < notes.size(); ++i) {
    int shift = static_cast<int>(i) / 4;
    check(notes[i].off_clock - notes[i].on_clock == gates[shift],
          "4x4 Gat: the shift " + std::to_string(shift) + " " + std::to_string(gates[shift]) + "/6 (" +
          std::to_string(notes[i].off_clock - notes[i].on_clock) + ")");
  }

  // Vel: 0 (silent) shifted too, to 0-127; the steps not On stay silent
  panel_cc(63, 0);    // Vel
  panel_cc(88, 32);   // Seq Num Steps: 8 (each shift: the pattern twice, the steps 4-7 for Seq On Steps)
  static const uint8_t vel_values[4] = { 0, 30, 100, 127 };
  for (int i = 0; i < 4; ++i) {
    panel_cc(70 + i, vel_values[i]);
  }
  static const uint8_t vel_shifts[4] = { 64 + 40, 0, 64, 127 };  // +40, -63, +0, +63
  for (int i = 0; i < 4; ++i) {
    panel_cc(74 + i, vel_shifts[i]);
  }
  panel_cc(93, 127 & ~(1 << (4 - 1)));  // Seq On Steps: the step 4 (the step 0 of the pattern, again) not On
  seq_restart();
  run_steps(32);
  {
    // [the shift][the step of the pattern]: the velocity (0: silent), the step 0 of the first half (On) alone
    static const int expected[4][4] = { { 40, 70, 127, 127 }, { 0, 0, 37, 64 }, { 0, 30, 100, 127 }, { 63, 93, 127, 127 } };
    std::vector<TxNote> ons;
    for (const TxNote& e : s_tx_notes) {
      if (e.on) { ons.push_back(e); }
    }
    bool vel_ok = true;
    int  count  = 0;
    for (int shift = 0; shift < 4; ++shift) {
      for (int step = 0; step < 8; ++step) {
        int clock = shift * 48 + step * 6;
        int want  = (step == 4) ? 0 : expected[shift][step & 3];
        int got   = 0;
        for (const TxNote& e : ons) {
          if (e.clock == clock) { got = e.velocity; }
        }
        if (got != want) {
          vel_ok = false;
          std::printf("  Vel: the shift %d, the step %d: %d (%d expected)\n", shift, step, got, want);
        }
        count += (want > 0) ? 1 : 0;
      }
    }
    check(vel_ok, "4x4 Vel: 0 shifted too (e.g. by +40: 40), to 0 or below silent, and the step not On silent");
    check(static_cast<int>(ons.size()) == count, "4x4 Vel: " + std::to_string(count) + " notes (" + std::to_string(ons.size()) + ")");
  }
  panel_cc(93, 127);
  panel_cc(88, 16);

  // Prb: 0 (never) shifted too, as the others (to 0-127: a shift below 0 is never)
  panel_cc(63, 64);   // Prb
  panel_cc(87, 51);
  panel_cc(70, 0);    // never, but 63 (8/16) with the shift +63
  panel_cc(71, 4);    // 1/16, but 0 (never) with the shift -63
  panel_cc(72, 127);  // always
  panel_cc(73, 127);
  static const uint8_t prb_shifts[4] = { 127, 0, 127, 0 };  // +63, -63, +63, -63
  for (int i = 0; i < 4; ++i) {
    panel_cc(74 + i, prb_shifts[i]);
  }
  seq_restart();
  run_steps(512);     // each of the pattern 128 times, 64 times with each shift
  notes = played_notes();
  int step_0_played = 0, step_1_played = 0, step_2_played = 0;
  for (const PlayedNote& n : notes) {
    int step  = (n.on_clock / 6) % 4;
    int shift = (n.on_clock / 24) % 4;
    if (step == 0) { ++step_0_played; }
    if (step == 1) { ++step_1_played; }
    if ((step == 2) && ((shift & 1) == 0)) { ++step_2_played; }
  }
  // 0 + 63 = 63: 8/16, about half of the 64 times with +63 (never with -63)
  check((step_0_played > 16) && (step_0_played < 48), "4x4 Prb: 0 shifted by +63, about half (" + std::to_string(step_0_played) + " of 64)");
  // 4 - 63: 0 (never); 4 + 63 = 67: 8/16
  check((step_1_played > 16) && (step_1_played < 50), "4x4 Prb: 4 shifted by -63, never; by +63, about half (" + std::to_string(step_1_played) + " of 64)");
  check(step_2_played == 64, "4x4 Prb: 127 shifted by +63, always (" + std::to_string(step_2_played) + " of 64)");
  bool step_1_never = true;
  for (const PlayedNote& n : notes) {
    if ((((n.on_clock / 6) % 4) == 1) && (((n.on_clock / 24) % 4) & 1)) { step_1_never = false; }
  }
  check(step_1_never, "4x4 Prb: 4 shifted by -63, never (to 0)");

  panel_cc(62, 0);
  panel_cc(88, 32);
  for (int i = 0; i < 4; ++i) {
    panel_cc(74 + i, 64);
  }
}

// Seq Rand V/P (#113): Seq Velo/Prm 0-7, or 0-3 alone with 4x4 (as Seq Rand Pitch)
static void test_rand() {
  for (bool pattern_4x4 : { false, true }) {
    panel_cc(62, pattern_4x4 ? 127 : 0);
    int changed_low = 0, changed_high = 0;
    for (int trial = 0; trial < 8; ++trial) {
      uint8_t before[8];
      for (int i = 0; i < 8; ++i) {
        panel_cc(70 + i, 55);
        before[i] = g_synth.current_controller_value(SEQ_VELO_0 + i);
      }
      panel_cc(113, 0);
      panel_cc(113, 127);
      for (int i = 0; i < 8; ++i) {
        if (g_synth.current_controller_value(SEQ_VELO_0 + i) != before[i]) {
          ((i < 4) ? changed_low : changed_high) += 1;
        }
      }
      run_steps(1);  // the noise goes on
    }
    std::string name = pattern_4x4 ? "4x4" : "Std";
    check(changed_low > 16, "Seq Rand V/P " + name + ": 0-3 randomized (" + std::to_string(changed_low) + " of 32)");
    if (pattern_4x4) {
      check(changed_high == 0, "Seq Rand V/P 4x4: 4-7 (the shifts) kept (" + std::to_string(changed_high) + " changed)");
    } else {
      check(changed_high > 16, "Seq Rand V/P Std: 4-7 randomized (" + std::to_string(changed_high) + " of 32)");
    }
  }
  panel_cc(62, 0);
}

// P+G: the probability (0/8-8/8 at 0-67) with Seq Gate Time, or the gate time (1/6-6/6 at 84-127) if longer than it
static void test_p_g() {
  panel_cc(63, 102);  // Seq Prm Mode: P+G
  panel_cc(87, 51);   // Seq Gate Time: 3/6
  // 8/8 (60-67, 64) and 68-83 with Seq Gate Time, 1/6-3/6 (84, 92, 100) not longer, 4/6, 5/6, and 6/6 (legato)
  static const uint8_t values[8] = { 60, 64, 84, 92, 108, 116, 124, 83 };
  static const int     gates[8]  = { 3, 3, 3, 3, 4, 5, 6, 3 };
  for (int i = 0; i < 8; ++i) {
    panel_cc(70 + i, values[i]);
  }
  seq_restart();
  run_steps(8);
  std::vector<PlayedNote> notes = played_notes();
  check(notes.size() == 8, "P+G: 8 notes (" + std::to_string(notes.size()) + ")");
  for (size_t i = 0; (i < notes.size()) && (i < 8); ++i) {
    check((notes[i].on_clock == static_cast<int>(i) * 6) && (notes[i].off_clock == static_cast<int>(i) * 6 + gates[i]),
          "P+G: the step " + std::to_string(i) + " " + std::to_string(gates[i]) + "/6 with Seq Gate Time 3/6 (" +
          std::to_string(notes[i].off_clock - notes[i].on_clock) + ")");
    check(notes[i].velocity == 100, "P+G: the step " + std::to_string(i) + " the velocity of Panel Play Velo");
  }

  // Seq Gate Time 5/6: 4/6 (108) not longer, 5/6 as it is, and 6/6 longer
  panel_cc(87, 102);  // 5/6
  seq_restart();
  run_steps(8);
  notes = played_notes();
  static const int gates_5[8] = { 5, 5, 5, 5, 5, 5, 6, 5 };
  bool gates_5_ok = (notes.size() == 8);
  for (size_t i = 0; gates_5_ok && (i < 8); ++i) {
    gates_5_ok = (notes[i].off_clock - notes[i].on_clock == gates_5[i]);
  }
  check(gates_5_ok, "P+G: with Seq Gate Time 5/6, 5/6 but 6/6 (124)");

  panel_cc(87, 51);
  for (uint8_t value : { 0, 3, 4, 28, 59, 60 }) {
    test_prb_rate(value, ((value + 4) >> 3) / 8.0, "P+G");
  }
}

// The values shown on the panel
static void test_display() {
  check(display_text(SEQ_PRM_MODE, 0) == "Vel" && display_text(SEQ_PRM_MODE, 38) == "Vel" &&
        display_text(SEQ_PRM_MODE, 39) == "Prb" && display_text(SEQ_PRM_MODE, 64) == "Prb" && display_text(SEQ_PRM_MODE, 89) == "Prb" &&
        display_text(SEQ_PRM_MODE, 90) == "P+G" && display_text(SEQ_PRM_MODE, 102) == "P+G" && display_text(SEQ_PRM_MODE, 115) == "P+G" &&
        display_text(SEQ_PRM_MODE, 116) == "Gat" && display_text(SEQ_PRM_MODE, 127) == "Gat", "Display: Seq Prm Mode");

  panel_cc(63, 0);
  bool vel_ok = true;
  for (int v = 0; v < 128; ++v) {
    vel_ok = vel_ok && (display_text(SEQ_VELO_0, static_cast<uint8_t>(v)) == "");  // only the value
  }
  check(vel_ok, "Display: Vel, the value alone");

  panel_cc(63, 64);
  bool prb_ok = true;
  for (int v = 0; v < 128; ++v) {
    int percent = (((v + 4) >> 3) * 100 + 8) / 16;  // rounded
    char expected[8];
    if (percent >= 100) {
      std::snprintf(expected, sizeof(expected), "100");
    } else {
      std::snprintf(expected, sizeof(expected), "%2d%%", percent);
    }
    std::string text = display_text(SEQ_VELO_0 + (v & 7), static_cast<uint8_t>(v));
    if (text != expected) {
      prb_ok = false;
      std::printf("  Prb %d: \"%s\" (\"%s\" expected)\n", v, text.c_str(), expected);
    }
  }
  check(prb_ok, "Display: Prb, in %");
  check(display_text(SEQ_VELO_0, 100) == "81%" && display_text(SEQ_VELO_0, 12) == "13%" && display_text(SEQ_VELO_0, 123) == "94%" &&
        display_text(SEQ_VELO_0, 124) == "100" && display_text(SEQ_VELO_0, 3) == " 0%" && display_text(SEQ_VELO_0, 4) == " 6%",
        "Display: Prb, e.g. 100 as 81% (13/16)");

  panel_cc(63, 102);
  bool p_g_ok = true;
  for (int v = 0; v < 128; ++v) {
    int  level = (v + 4) >> 3;
    char expected[8];
    if (level >= 11) {
      std::snprintf(expected, sizeof(expected), "%d/6", level - 10);
    } else if (level >= 8) {
      std::snprintf(expected, sizeof(expected), "100");
    } else {
      std::snprintf(expected, sizeof(expected), "%2d%%", (level * 100 + 4) / 8);  // rounded
    }
    std::string text = display_text(SEQ_VELO_0 + (v & 7), static_cast<uint8_t>(v));
    if (text != expected) {
      p_g_ok = false;
      std::printf("  P+G %d: \"%s\" (\"%s\" expected)\n", v, text.c_str(), expected);
    }
  }
  check(p_g_ok, "Display: P+G");
  check(display_text(SEQ_VELO_0, 4) == "13%" && display_text(SEQ_VELO_0, 20) == "38%" && display_text(SEQ_VELO_0, 83) == "100" &&
        display_text(SEQ_VELO_0, 84) == "1/6" && display_text(SEQ_VELO_0, 124) == "6/6", "Display: P+G, e.g. 4 as 13% (1/8), and 84 as 1/6");

  panel_cc(63, 127);
  bool gat_ok = true;
  for (int v = 0; v < 128; ++v) {
    std::string expected = std::to_string(((v * 10 + 128) >> 8) + 1) + "/6";
    gat_ok = gat_ok && (display_text(SEQ_VELO_0 + (v & 7), static_cast<uint8_t>(v)) == expected) &&
                       (display_text(SEQ_GATE_TIME, static_cast<uint8_t>(v)) == expected);  // as Seq Gate Time
  }
  check(gat_ok, "Display: Gat, as Seq Gate Time");

  panel_cc(62, 127);  // 4x4: Seq Velo/Prm 4-7, the shifts (whatever the mode); 0-3 by the mode
  check(display_text(SEQ_VELO_4, 64) == " +0" && display_text(SEQ_VELO_7, 0) == "-63" && display_text(SEQ_VELO_7, 127) == "+63" &&
        display_text(SEQ_VELO_3, 0) == "1/6", "Display: 4x4, the shifts");
  panel_cc(62, 0);
  panel_cc(63, 0);
}

int main() {
  g_synth.initialize();
  g_sub_1_synth.initialize();
  g_sub_2_synth.initialize();
  g_sub_3_synth.initialize();
  PRA32_U2_ControlPanel_setup();
  PRA32_U2_ControlPanel_initialize_parameters();
  for (int i = 0; i < 100; ++i) {  // past the start of the panel (75 loops)
    run_loop();
  }

  setup_panel();
  std::printf("Vel\n");     test_vel();
  std::printf("Gat\n");     test_gat();
  std::printf("Prb\n");     test_prb();
  std::printf("P+G\n");     test_p_g();
  std::printf("4x4\n");     test_4x4();
  std::printf("Rand\n");    test_rand();
  std::printf("Display\n"); test_display();

  std::printf("%d of %d checks passed\n", s_checks - s_failures, s_checks);
  return (s_failures == 0) ? 0 : 1;
}
