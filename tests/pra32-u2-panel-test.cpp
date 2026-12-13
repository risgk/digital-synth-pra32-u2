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

#include <algorithm>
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

// The other messages transmitted: [the status (0xB0: CC, 0xE0: Pitch Bend, 0xD0: Channel Pressure) | the channel - 1, data]
struct TxMessage {
  uint8_t status;
  int     data_1;
  int     data_2;
};
static std::vector<TxMessage> s_tx_messages;

struct UartMidiStandIn {
  void sendNoteOn(uint8_t pitch, uint8_t velocity, uint8_t) { s_tx_notes.push_back({ velocity > 0, pitch, velocity, s_clock }); }
  void sendNoteOff(uint8_t pitch, uint8_t, uint8_t) { s_tx_notes.push_back({ false, pitch, 0, s_clock }); }
  void sendRealTime(midi::MidiType) {}
  void sendControlChange(uint8_t number, uint8_t value, uint8_t channel) { s_tx_messages.push_back({ static_cast<uint8_t>(0xB0 | (channel - 1)), number, value }); }
  void sendPitchBend(int bend, uint8_t channel) { s_tx_messages.push_back({ static_cast<uint8_t>(0xE0 | (channel - 1)), bend, 0 }); }
  void sendAfterTouch(uint8_t pressure, uint8_t channel) { s_tx_messages.push_back({ static_cast<uint8_t>(0xD0 | (channel - 1)), pressure, 0 }); }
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
    panel_cc(41 + i, static_cast<uint8_t>(30 + i * 8));  // Seq Pitch 0-7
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
  // The 7 choices at 4, 24, ..., and 124 by (the value + 6) / 20, [Off|1/6|...|6/6]: 1/6-6/6 (24, ..., 124), 6/6 (127), and
  // 1/6 (14)
  static const uint8_t values[8] = { 24, 44, 64, 84, 104, 124, 127, 14 };
  static const int     gates[8]  = { 1, 2, 3, 4, 5, 6, 6, 1 };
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

  // Off (0-13): a rest, the note before (6/6) off at its start
  static const uint8_t values_off[8] = { 64, 127, 0, 13, 64, 64, 64, 64 };
  for (int i = 0; i < 8; ++i) {
    panel_cc(70 + i, values_off[i]);
  }
  seq_restart();
  run_steps(8);
  notes = played_notes();
  bool off_ok = (notes.size() == 6);
  for (const PlayedNote& n : notes) {
    int step = n.on_clock / 6;
    if ((step == 2) || (step == 3)) { off_ok = false; }
    if ((step == 1) && (n.off_clock != 12)) { off_ok = false; }
  }
  check(off_ok, "Gat: Off (0 and 13), rests, the note before off at the start (" + std::to_string(notes.size()) + " notes)");
}

// The probability by Seq Velo/Prm: the notes of many steps, against the expected (Prb: [0/6|1/6|2/6|3/6|4/6|5/6|6/6], the 7
// choices at 4, 24, ..., and 124, by (the value + 6) / 20)
static double prb_expected(uint8_t value) {
  return ((value + 6) / 20) / 6.0;
}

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
  for (uint8_t value : { 0, 13, 14, 33, 34, 53, 54, 64, 73, 74, 93, 94, 127 }) {
    test_prb_rate(value, prb_expected(value));
  }

  // Seq Gate Time 6/6: a step not played is a rest (the note before off at its start), and the notes played next to each
  // other legato
  panel_cc(87, 127);  // 6/6
  set_all_velo_prm(64);  // 3/6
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
  panel_cc(41 + 2, 0);  // Seq Pitch 2: Off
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
  panel_cc(41 + 2, 30 + 2 * 8);
  panel_cc(93, 127);
}

// Seq Pattern 4x4: Seq Velo/Prm 4-7 added to 0-3 (64 as 0; with Prb and Gat, 0-3 as 4-124, and the shifts -60 to +60), to
// 0-127 (0 shifted too)
static void test_4x4() {
  panel_cc(62, 127);  // 4x4
  panel_cc(88, 16);   // Seq Num Steps: 4 (each shift)
  panel_cc(63, 127);  // Gat
  panel_cc(87, 0);
  for (int i = 0; i < 4; ++i) {
    panel_cc(70 + i, 24);  // 1/6
  }
  static const uint8_t shifts[4] = { 64, 64 + 20, 64 + 40, 127 };  // +0, +20, +40, +60 (not +63): 1/6, 2/6, 3/6, 4/6
  static const int     gates[4]  = { 1, 2, 3, 4 };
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

  // Gat: 0 as 4, shifted by +10 to 14 (1/6, not Off); 74 shifted by -60 (0: -60, not -63) to 14 (1/6, not Off)
  for (int k = 0; k < 2; ++k) {
    for (int i = 0; i < 4; ++i) {
      panel_cc(70 + i, (k == 0) ? 0 : 74);
      panel_cc(74 + i, (k == 0) ? 74 : 0);
    }
    seq_restart();
    run_steps(16);
    notes = played_notes();
    bool one_ok = (notes.size() == 16);
    for (const PlayedNote& n : notes) {
      one_ok = one_ok && (n.off_clock - n.on_clock == 1);
    }
    check(one_ok, (k == 0) ? "4x4 Gat: 0 as 4, shifted by +10 to 1/6 (" + std::to_string(notes.size()) + " notes)"
                           : "4x4 Gat: 74 shifted by -60 (0), not -63, to 1/6 (" + std::to_string(notes.size()) + " notes)");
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
  panel_cc(70, 0);    // never (as 4), but 64 (3/6) with the shift +60
  panel_cc(71, 64);   // 3/6, 124 (6/6) with the shift +60, and 4 (never) with the shift -60
  panel_cc(72, 127);  // always (as 124, with the shift +60)
  panel_cc(73, 127);
  static const uint8_t prb_shifts[4] = { 127, 0, 127, 0 };  // +60, -60, +60, -60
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
  // 4 + 60 = 64: 3/6, about half of the 64 times with +60 (never with -60)
  check((step_0_played > 16) && (step_0_played < 48), "4x4 Prb: 0 shifted by +60, about half (" + std::to_string(step_0_played) + " of 64)");
  // 64 - 60: 4 (never); 64 + 60 = 124: 6/6
  check(step_1_played == 64, "4x4 Prb: 64 shifted by -60, never; by +60, always (" + std::to_string(step_1_played) + " of 64)");
  check(step_2_played == 64, "4x4 Prb: 127 shifted by +60, always (" + std::to_string(step_2_played) + " of 64)");
  bool step_1_never = true;
  for (const PlayedNote& n : notes) {
    if ((((n.on_clock / 6) % 4) == 1) && (((n.on_clock / 24) % 4) & 1)) { step_1_never = false; }
  }
  check(step_1_never, "4x4 Prb: 64 shifted by -60, never (to 4)");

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

// A Note On on the Panel Channel: Seq Transpose and Seq Pitch Ofst by the note (60 as 0), kept after the Note Off, and none by velocity 0
static void test_note_transpose() {
  panel_cc(63, 0);   // Seq Prm Mode: Vel
  set_all_velo_prm(100);
  panel_cc(61, 64);  // Seq Transpose: 0
  seq_restart();
  run_steps(8);
  std::vector<PlayedNote> before = played_notes();

  handleNoteOn(PANEL_CH, 48, 100);
  run_loop();
  check(g_synth.current_controller_value(SEQ_TRANSPOSE) == 52, "Note On 48: Seq Transpose -12");
  handleNoteOff(PANEL_CH, 48, 64);
  run_loop();
  check(g_synth.current_controller_value(SEQ_TRANSPOSE) == 52, "Note Off: Seq Transpose kept (latched)");
  handleNoteOn(PANEL_CH, 72, 0);
  run_loop();
  check(g_synth.current_controller_value(SEQ_TRANSPOSE) == 52, "Note On of velocity 0: nothing");

  seq_restart();
  run_steps(8);
  std::vector<PlayedNote> after = played_notes();
  check((before.size() == 8) && (after.size() == 8), "Note On 48: 8 notes");
  for (size_t i = 0; (i < before.size()) && (i < after.size()); ++i) {
    check(after[i].pitch + 12 == before[i].pitch, "Note On 48: the step " + std::to_string(i) + " an octave lower");
  }

  // From the next step (not at the start of the loop): +12 after step 2, and Panel Transpose +2 after step 5
  handleNoteOn(PANEL_CH, 60, 100);
  run_loop();
  seq_restart();
  run_steps(2);
  handleNoteOn(PANEL_CH, 72, 100);
  run_loop();
  run_steps(3);
  panel_cc(52, 66);  // Panel Transpose: +2
  run_steps(3);
  std::vector<PlayedNote> moved = played_notes();
  check(moved.size() == 8, "Transposed in the loop: 8 notes");
  for (size_t i = 0; (i < moved.size()) && (i < before.size()); ++i) {
    int expected = before[i].pitch + ((i >= 2) ? 12 : 0) + ((i >= 5) ? 2 : 0);
    check(moved[i].pitch == expected, "Transposed in the loop: the step " + std::to_string(i) + " (" +
          std::to_string(moved[i].pitch) + ", " + std::to_string(expected) + " expected)");
  }
  panel_cc(52, 64);

  // The octaves as Seq Transpose, and within the octave as Seq Pitch Ofst (5 a semitone)
  const int cases[][3] = { { 0, 4, 64 }, { 127, 124, 64 }, { 120, 124, 64 }, { 119, 112, 119 }, { 59, 52, 119 },
                           { 61, 64, 69 }, { 62, 64, 74 }, { 71, 64, 119 }, { 60, 64, 64 } };
  for (const auto& c : cases) {
    handleNoteOn(PANEL_CH, c[0], 100);
    run_loop();
    check((g_synth.current_controller_value(SEQ_TRANSPOSE) == c[1]) && (g_synth.current_controller_value(SEQ_PIT_OFST) == c[2]),
          "Note On " + std::to_string(c[0]) + ": Seq Transpose " + std::to_string(c[1] - 64) + ", Seq Pitch Ofst " +
          std::to_string(c[2] - 64) + " (" + std::to_string(g_synth.current_controller_value(SEQ_TRANSPOSE) - 64) + ", " +
          std::to_string(g_synth.current_controller_value(SEQ_PIT_OFST) - 64) + ")");
  }

  // With Chromatic, a semitone each, from the next step: +1 after step 2, +2 after step 5, and Panel Pitch Ofst +1 (5)
  // after step 6
  panel_cc(51, 127);  // Panel Scale: Chromatic
  seq_restart();
  run_steps(8);
  std::vector<PlayedNote> chromatic = played_notes();
  seq_restart();
  run_steps(2);
  handleNoteOn(PANEL_CH, 61, 100);
  run_loop();
  run_steps(3);
  handleNoteOn(PANEL_CH, 62, 100);
  run_loop();
  run_steps(1);
  panel_cc(56, 69);  // Panel Pitch Ofst: +5
  run_steps(2);
  std::vector<PlayedNote> semitones = played_notes();
  check((chromatic.size() == 8) && (semitones.size() == 8), "Chromatic: 8 notes");
  for (size_t i = 0; (i < semitones.size()) && (i < chromatic.size()); ++i) {
    int expected = chromatic[i].pitch + ((i >= 5) ? 2 : (i >= 2) ? 1 : 0) + ((i >= 6) ? 1 : 0);
    check(semitones[i].pitch == expected, "Chromatic: the step " + std::to_string(i) + " (" +
          std::to_string(semitones[i].pitch) + ", " + std::to_string(expected) + " expected)");
  }
  handleNoteOn(PANEL_CH, 60, 100);
  run_loop();
  panel_cc(56, 64);
  panel_cc(51, 0);  // Panel Scale: Major
}

// Panel Scale from the next step, and Seq Num Steps shortened while playing (Reverse and Bounce: into the new length at once)
static void test_steps() {
  panel_cc(63, 0);   // Seq Prm Mode: Vel
  set_all_velo_prm(100);
  seq_restart();
  run_steps(8);
  std::vector<PlayedNote> major = played_notes();
  panel_cc(51, 127);  // Panel Scale: Chromatic
  seq_restart();
  run_steps(8);
  std::vector<PlayedNote> chromatic = played_notes();
  panel_cc(51, 0);    // Panel Scale: Major
  check((major.size() == 8) && (chromatic.size() == 8), "Scale: 8 notes");
  if ((major.size() != 8) || (chromatic.size() != 8)) { return; }

  seq_restart();
  run_steps(3);
  panel_cc(51, 127);  // Chromatic after the step 2
  run_steps(5);
  std::vector<PlayedNote> moved = played_notes();
  check(moved.size() == 8, "Scale in the loop: 8 notes");
  for (size_t i = 0; i < moved.size(); ++i) {
    int expected = (i >= 3) ? chromatic[i].pitch : major[i].pitch;
    check(moved[i].pitch == expected, "Scale in the loop: the step " + std::to_string(i) + " (" +
          std::to_string(moved[i].pitch) + ", " + std::to_string(expected) + " expected)");
  }
  panel_cc(51, 0);

  // Reverse: from the step 7, Num Steps 4 after it, then 3, 2, 1, 0, and 3 (not 6, 5, and 4)
  panel_cc(89, 64);   // Seq Direction: Reverse
  seq_restart();
  run_steps(1);
  panel_cc(88, 16);   // Seq Num Steps: 4
  run_steps(5);
  std::vector<PlayedNote> reverse = played_notes();
  const int reverse_steps[] = { 7, 3, 2, 1, 0, 3 };
  check(reverse.size() == 6, "Reverse shortened: 6 notes (" + std::to_string(reverse.size()) + ")");
  for (size_t i = 0; (i < reverse.size()) && (i < 6); ++i) {
    check(reverse[i].pitch == major[reverse_steps[i]].pitch, "Reverse shortened: the note " + std::to_string(i) +
          " of the step " + std::to_string(reverse_steps[i]));
  }
  panel_cc(88, 32);   // Seq Num Steps: 8

  // Bounce: up to the step 7, Num Steps 4 after it, then 3, 2, 1, 0, and 0 again (each end twice; not 6, 5, and 4)
  panel_cc(89, 127);  // Seq Direction: Bounce
  seq_restart();
  run_steps(8);
  panel_cc(88, 16);   // Seq Num Steps: 4
  run_steps(5);
  std::vector<PlayedNote> bounce = played_notes();
  const int bounce_steps[] = { 0, 1, 2, 3, 4, 5, 6, 7, 3, 2, 1, 0, 0 };
  check(bounce.size() == 13, "Bounce shortened: 13 notes (" + std::to_string(bounce.size()) + ")");
  for (size_t i = 0; (i < bounce.size()) && (i < 13); ++i) {
    check(bounce[i].pitch == major[bounce_steps[i]].pitch, "Bounce shortened: the note " + std::to_string(i) +
          " of the step " + std::to_string(bounce_steps[i]));
  }
  panel_cc(88, 32);
  panel_cc(89, 0);    // Seq Direction: Forward
}

static bool tx_has(uint8_t status, int data_1, int data_2) {
  for (const TxMessage& m : s_tx_messages) {
    if ((m.status == status) && (m.data_1 == data_1) && (m.data_2 == data_2)) { return true; }
  }
  return false;
}

// The performance controls on the Panel Channel: forwarded to the channel of the Step Sequencer (Basic Channel 1, the
// Main Synth; and transmitted with Panel MIDI Tx Nte), and reset on it when the channel moves (by Seq Ch Ofst)
static void test_forward() {
  s_tx_messages.clear();
  panel_cc(1, 100);
  check(g_synth.current_controller_value(MODULATION) == 100, "Forward: #1 to the Main Synth");
  check(tx_has(0xB0, 1, 100), "Forward: #1 transmitted on Ch 1");
  panel_cc(16, 90);
  check(g_synth.current_controller_value(GEN_PURPOSE_1) == 90, "Forward: #16 (General Purpose 1) to the Main Synth");
  check(g_synth.current_controller_value(SEQ_PITCH_0) == 30, "Forward: #16 not Seq Pitch 0 (now #41)");
  panel_cc(64, 127);
  check(g_synth.current_controller_value(SUSTAIN_PEDAL) == 127, "Forward: #64 to the Main Synth");
  handlePitchBend(PANEL_CH, 1000);
  run_loop();
  check(tx_has(0xE0, 1000, 0), "Forward: Pitch Bend transmitted on Ch 1");
  handleAfterTouchChannel(PANEL_CH, 80);
  run_loop();
  check(tx_has(0xD0, 80, 0), "Forward: Channel Pressure transmitted on Ch 1");
  handleAfterTouchPoly(PANEL_CH, 60, 70);
  run_loop();
  check(tx_has(0xD0, 70, 0), "Forward: Polyphonic Key Pressure as Channel Pressure on Ch 1");
  check(!tx_has(0xA0, 60, 70), "Forward: not as Polyphonic Key Pressure");

  s_tx_messages.clear();
  panel_cc(60, 8);  // Seq Ch Ofst: +1 (the Step Sequencer on Ch 2)
  check(g_synth.current_controller_value(SUSTAIN_PEDAL) == 0, "Moved: #64 reset on Ch 1");
  check(g_synth.current_controller_value(MODULATION) == 0, "Moved: #1 reset on Ch 1");
  check(g_synth.current_controller_value(GEN_PURPOSE_1) == 90, "Moved: #16 kept on Ch 1");
  check(tx_has(0xB0, 64, 0) && tx_has(0xB0, 1, 0) && tx_has(0xE0, 0, 0) && tx_has(0xD0, 0, 0), "Moved: reset transmitted on Ch 1");
  check(!tx_has(0xB0, 16, 0), "Moved: #16 not reset");

  s_tx_messages.clear();
  panel_cc(64, 127);
  check(tx_has(0xB1, 64, 127), "Forward: #64 on Ch 2 after the move");
  check(g_synth.current_controller_value(SUSTAIN_PEDAL) == 0, "Forward: not to Ch 1 after the move");
  panel_cc(64, 0);
  panel_cc(60, 0);
  panel_cc(16, 0);
  s_tx_messages.clear();
  run_loop();
  check(s_tx_messages.empty(), "Moved back: nothing to reset (#64 off)");

  // Key Mode: to the channel selected (Ch 1), not to that of the Step Sequencer (Ch 2 by Seq Ch Ofst +1)
  panel_cc(60, 8);   // Seq Ch Ofst: +1
  panel_cc(53, 0);   // Panel Play Mode: Key
  s_tx_messages.clear();
  panel_cc(1, 70);
  check(g_synth.current_controller_value(MODULATION) == 70, "Key: #1 to the channel selected (Ch 1)");
  check(tx_has(0xB0, 1, 70) && !tx_has(0xB1, 1, 70), "Key: #1 transmitted on Ch 1, not on Ch 2");
  s_tx_messages.clear();
  panel_cc(53, 127);  // Panel Play Mode: Seq (to Ch 2): reset on Ch 1
  check(g_synth.current_controller_value(MODULATION) == 0, "Key to Seq: #1 reset on Ch 1");
  check(tx_has(0xB0, 1, 0), "Key to Seq: the reset transmitted on Ch 1");
  panel_cc(1, 50);
  check(tx_has(0xB1, 1, 50), "Seq: #1 to Ch 2");
  panel_cc(1, 0);
  panel_cc(60, 0);
}

// The values shown on the panel
static void test_display() {
  check(display_text(SEQ_PRM_MODE, 0) == "Vel" && display_text(SEQ_PRM_MODE, 38) == "Vel" &&
        display_text(SEQ_PRM_MODE, 39) == "Prb" && display_text(SEQ_PRM_MODE, 64) == "Prb" && display_text(SEQ_PRM_MODE, 89) == "Prb" &&
        display_text(SEQ_PRM_MODE, 90) == "Gat" && display_text(SEQ_PRM_MODE, 102) == "Gat" && display_text(SEQ_PRM_MODE, 115) == "Gat" &&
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
    int percent = static_cast<int>(prb_expected(static_cast<uint8_t>(v)) * 100 + 0.5);  // rounded
    char expected[16];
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
  check(display_text(SEQ_VELO_0, 13) == " 0%" && display_text(SEQ_VELO_0, 14) == "17%" && display_text(SEQ_VELO_0, 34) == "33%" &&
        display_text(SEQ_VELO_0, 64) == "50%" && display_text(SEQ_VELO_0, 74) == "67%" && display_text(SEQ_VELO_0, 94) == "83%" &&
        display_text(SEQ_VELO_0, 113) == "83%" && display_text(SEQ_VELO_0, 114) == "100", "Display: Prb, e.g. 64 as 50% (3/6)");

  panel_cc(63, 127);
  bool gat_ok = true;
  for (int v = 0; v < 128; ++v) {
    int level = (v + 6) / 20;
    std::string expected = (level == 0) ? "Off" : std::to_string(level) + "/6";
    gat_ok = gat_ok && (display_text(SEQ_VELO_0 + (v & 7), static_cast<uint8_t>(v)) == expected);
  }
  check(gat_ok, "Display: Gat, the 7 choices");
  check(display_text(SEQ_VELO_0, 13) == "Off" && display_text(SEQ_VELO_0, 14) == "1/6" && display_text(SEQ_VELO_0, 64) == "3/6" &&
        display_text(SEQ_VELO_0, 113) == "5/6" && display_text(SEQ_VELO_0, 114) == "6/6" && display_text(SEQ_VELO_0, 127) == "6/6",
        "Display: Gat, e.g. 13 as Off, and 64 as 3/6");

  panel_cc(62, 127);  // 4x4: Seq Velo/Prm 4-7, the shifts (-60 to +60 with Prb and Gat, -63 to +63 with Vel); 0-3 by the mode
  check(display_text(SEQ_VELO_4, 64) == " +0" && display_text(SEQ_VELO_7, 0) == "-60" && display_text(SEQ_VELO_7, 127) == "+60" &&
        display_text(SEQ_VELO_6, 4) == "-60" && display_text(SEQ_VELO_6, 5) == "-59" && display_text(SEQ_VELO_3, 0) == "Off",
        "Display: 4x4, the shifts with Gat (-60 to +60)");
  panel_cc(63, 0);
  check(display_text(SEQ_VELO_4, 64) == " +0" && display_text(SEQ_VELO_7, 0) == "-63" && display_text(SEQ_VELO_7, 127) == "+63",
        "Display: 4x4, the shifts with Vel (-63 to +63)");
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
  std::printf("4x4\n");     test_4x4();
  std::printf("Rand\n");    test_rand();
  std::printf("Note\n");    test_note_transpose();
  std::printf("Steps\n");   test_steps();
  std::printf("Forward\n"); test_forward();
  std::printf("Display\n"); test_display();

  std::printf("%d of %d checks passed\n", s_checks - s_failures, s_checks);
  return (s_failures == 0) ? 0 : 1;
}
