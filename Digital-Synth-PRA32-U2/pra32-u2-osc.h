#pragma once

// refs https://www.research.ed.ac.uk/files/28180097/18_DAFx_16_paper_33_PN.pdf (Rounding Corners with BLAMP, DAFx-16)
// refs https://www.pure.ed.ac.uk/ws/files/26997332/07499828.pdf (Aliasing Reduction in Clipped Signals, the B-spline polyBLAMP)
// refs https://dafx2020.mdw.ac.at/proceedings/papers/DAFx20in22_paper_3.pdf (A General Antialiasing Method for Sine Hard Sync)

#include "pra32-u2-common.h"
#include "pra32-u2-noise-gen.h"
#include "pra32-u2-osc-table.h"
#include "pra32-u2-osc-tri-fold-table.h"
#include "pra32-u2-osc-tri-fold-filter-table.h"
#include "pra32-u2-osc-sqr-shape-table.h"
#include "pra32-u2-osc-wave-shape-table-0.h"
#include "pra32-u2-osc-wave-shape-table-1.h"
#include "pra32-u2-osc-wave-shape-table-2.h"
#include "pra32-u2-osc-wave-shape-table-3.h"
#include "pra32-u2-osc-wave-shape-table-4.h"
#include "pra32-u2-osc-wave-shape-table-5.h"
#include <math.h>
#include <cstring>  // std::memcpy() (get_wave_level())

#if defined(ARDUINO_ARCH_RP2040)
#include "hardware/interp.h"
#endif  // defined(ARDUINO_ARCH_RP2040)


class PRA32_U2_Osc {
public:
  static const uint8_t PORTAMENTO_NONE        = 255;  // For set_portamento(): none (at once), whatever the Portamento Mode
private:
  static const int32_t PORTAMENTO_STEP_NONE   = 0x40000000;  // The linear one at once (beyond any pitch difference)

  static const uint8_t OSC_MIX_TABLE_LENGTH   = 65;

  static const uint8_t PORTAMENTO_COEF_BASE   = 190;

  static const uint8_t WAVEFORM_SAW           = 0;
  static const uint8_t WAVEFORM_SQUARE        = 1;
  static const uint8_t WAVEFORM_TRIANGLE      = 2;
  static const uint8_t WAVEFORM_SINE          = 3;
  static const uint8_t WAVEFORM_1_WAVE_TABLE  = 4;
  static const uint8_t WAVEFORM_1_PULSE       = 5;
  static const uint8_t WAVEFORM_2_NOISE       = 6;
  static const uint8_t WAVEFORM_SAW2          = 7;
  static const uint8_t WAVEFORM_2_RING        = 8;  // Osc 2 Ring Mod: Osc 1 x the Sine Wave of Osc 2

  // The Osc output is the sum of each waveform times its gain times OSC_LEVEL / 2^8
  // (0.176, 1.25 times the 72 / 2^9 before v3.8.0; 0.25 for a Saw), so that the
  // Filter is driven a little harder. The smaller OSC_LEVEL keeps every product
  // within 32 bits with more headroom
  static const int8_t  OSC_LEVEL              = 45;

  uint16_t       m_drift;
  boolean        m_saw_wave_mode_curved;
  int32_t        m_portamento_coef[4];
  int32_t        m_portamento_step[4];    // The step of the linear Portamento per control period (see set_portamento())
  boolean        m_portamento_linear;     // Portamento Mode LSw and LAu
  int16_t        m_pitch_eg_amt[2];
  int16_t        m_pitch_lfo_amt[2];

  uint8_t        m_waveform_index[2];
  uint8_t        m_waveform[2];
  int16_t        m_pitch_bend;
  uint8_t        m_pitch_bend_range;
  int32_t        m_pitch_bend_normalized;
  int32_t        m_pitch_target[4];
  int32_t        m_pitch_current[4];
  const int16_t* m_wave_table[4 * 5];
  uint32_t       m_freq[4 * 2];
  uint32_t       m_freq_base[4 * 2];
  int32_t        m_freq_offset[4 * 2];
  uint32_t       m_phase[4 * 2];
  int32_t        m_drift_noise[4 * 2];
  uint32_t       m_phase_shape_morph[4];
  uint32_t       m_freq_shape_morph[4];          // Saw Wave: the detune of the Multi Saw a sample (see update_multi_saw_detune())
  boolean        m_osc_on[4];

  uint8_t        m_mixer_osc_mix_target;
  int32_t        m_mixer_osc_mix_stage_1;
  int32_t        m_mixer_osc_mix_current;  // Q16
  int16_t        m_osc1_gain;
  int16_t        m_osc2_gain;
  int32_t        m_osc2_coarse;
  int16_t        m_osc2_pitch;
  int8_t         m_stretch_tune;
  int8_t         m_coarse_tune;
  int8_t         m_fine_tune;

  uint8_t        m_phase_high;
  int32_t        m_osc1_shape_target;
  uint16_t       m_osc1_morph_target;
  int32_t        m_osc1_morph_stage_1;
  int32_t        m_osc1_morph_base_current;      // Q16, the same for all voices
  uint16_t       m_osc1_morph_current[4];        // Rounded to the controller value, with the EG and LFO modulations
  int32_t        m_osc1_morph_mix_q4[4];         // Saw, Square, and Triangle Waves: 0 to 64 (Q4)
  int32_t        m_osc1_morph_pulse_level_q4[4]; // Pulse Wave: -64 to +64 (Q4)
  int32_t        m_osc1_shape_lfo_target[4];
  int32_t        m_osc1_shape_eg_target[4];
  int32_t        m_osc1_shape_base_stage_1;
  int32_t        m_osc1_shape_base_current;      // Q16 (the shape in Q8, shifted left by 8), the same for all voices
  int32_t        m_osc1_shape_current[4];
  uint32_t       m_osc1_sqr_shape_offset[4][16];
  uint32_t       m_osc1_wt_shape_offset[4][16];
  uint16_t       m_osc1_phase_modulation_frequency_ratio[4];
  uint32_t       m_phase_shift_base[4];          // Osc 1 Saw: the phase shift of the Multi Saw, by the Voice and the Synth ID
  uint16_t       m_osc1_phase_modulation_frequency_ratio_candidate[4];  // By m_osc1_morph_current
  uint8_t        m_osc2_coarse_note[4];          // Osc 2: the Note Number of its mipmap (for the Ring Mod)
  uint8_t        m_ring_mipmap_offset[128];      // Ring Mod: the semitones that the mipmap of Osc 1 is raised by, by the Note Number of Osc 2
  uint8_t        m_osc1_coarse[4];               // Osc 1 Tri: the Note Number of the mipmap of Osc 1,
  int32_t        m_tri_fold_g[4];                // the gain g of the triangle fold (Q12, 1 to 9),
  int32_t        m_tri_fold_k[4];                // the jump of the slope at the peak of the Triangle Wave (per sub-sample, 2x oversampled),
  int32_t        m_tri_fold_k3[4];               // and that of the 3rd derivative (per sub-sample^3),
  uint32_t       m_tri_fold_inv_freq[4];         // 2^31 / the frequency of a sub-sample,
  int32_t        m_tri_fold_carry[4][3];         // the corrections for the next 3 sub-samples,
  int32_t        m_tri_fold_sub_a[4][8];         // the sub-samples at n - 1/2 (the last 4, twice) and at n (the last 8, twice),
  int32_t        m_tri_fold_sub_b[4][16];        // for the decimation filter,
  uint32_t       m_tri_fold_sub_index[4];        // where the next ones are written,
  uint32_t       m_tri_fold_ahead[4];            // and the phase ahead of Osc 1 (the delay of the filter)
  int16_t        m_mixer_noise_sub_osc_target;
  int32_t        m_mixer_noise_sub_osc_stage_1;
  int32_t        m_mixer_noise_sub_osc_current;
  int16_t        m_mix_table[OSC_MIX_TABLE_LENGTH];
  int16_t        m_shape_eg_amt;
  int32_t        m_shape_eg_amt_stage_1;
  int32_t        m_shape_eg_amt_current;    // Q16
  int16_t        m_shape_lfo_amt;
  int32_t        m_shape_lfo_amt_stage_1;
  int32_t        m_shape_lfo_amt_current;   // Q16
  int16_t        m_morph_eg_amt;
  int32_t        m_morph_eg_amt_stage_1;
  int32_t        m_morph_eg_amt_current;    // Q16
  int16_t        m_morph_lfo_amt;
  int32_t        m_morph_lfo_amt_stage_1;
  int32_t        m_morph_lfo_amt_current;   // Q16

public:
  PRA32_U2_Osc()
  : m_drift()
  , m_saw_wave_mode_curved()
  , m_portamento_coef()
  , m_portamento_step()
  , m_portamento_linear()
  , m_pitch_eg_amt()
  , m_pitch_lfo_amt()

  , m_waveform_index()
  , m_waveform()
  , m_pitch_bend()
  , m_pitch_bend_range()
  , m_pitch_bend_normalized()
  , m_pitch_target()
  , m_pitch_current()
  , m_wave_table()
  , m_freq()
  , m_freq_base()
  , m_freq_offset()
  , m_phase()
  , m_drift_noise()
  , m_phase_shape_morph()
  , m_freq_shape_morph()
  , m_osc_on()

  , m_mixer_osc_mix_target()
  , m_mixer_osc_mix_stage_1()
  , m_mixer_osc_mix_current()
  , m_osc1_gain()
  , m_osc2_gain()
  , m_osc2_coarse()
  , m_osc2_pitch()
  , m_stretch_tune()
  , m_coarse_tune()
  , m_fine_tune()

  , m_phase_high()
  , m_osc1_shape_target()
  , m_osc1_morph_target()
  , m_osc1_morph_stage_1()
  , m_osc1_morph_base_current()
  , m_osc1_morph_current()
  , m_osc1_morph_mix_q4()
  , m_osc1_morph_pulse_level_q4()
  , m_osc1_shape_lfo_target()
  , m_osc1_shape_eg_target()
  , m_osc1_shape_base_stage_1()
  , m_osc1_shape_base_current()
  , m_osc1_shape_current()
  , m_osc1_sqr_shape_offset()
  , m_osc1_wt_shape_offset()
  , m_osc1_phase_modulation_frequency_ratio()
  , m_phase_shift_base()
  , m_osc1_phase_modulation_frequency_ratio_candidate()
  , m_osc2_coarse_note()
  , m_ring_mipmap_offset()
  , m_osc1_coarse()
  , m_tri_fold_g()
  , m_tri_fold_k()
  , m_tri_fold_k3()
  , m_tri_fold_inv_freq()
  , m_tri_fold_carry()
  , m_tri_fold_sub_a()
  , m_tri_fold_sub_b()
  , m_tri_fold_sub_index()
  , m_tri_fold_ahead()
  , m_mixer_noise_sub_osc_target()
  , m_mixer_noise_sub_osc_stage_1()
  , m_mixer_noise_sub_osc_current()
  , m_mix_table()
  , m_shape_eg_amt()
  , m_shape_eg_amt_stage_1()
  , m_shape_eg_amt_current()
  , m_shape_lfo_amt()
  , m_shape_lfo_amt_stage_1()
  , m_shape_lfo_amt_current()
  , m_morph_eg_amt()
  , m_morph_eg_amt_stage_1()
  , m_morph_eg_amt_current()
  , m_morph_lfo_amt()
  , m_morph_lfo_amt_stage_1()
  , m_morph_lfo_amt_current()
  {
    m_portamento_coef[0] = 0;
    m_portamento_coef[1] = 0;
    m_portamento_coef[2] = 0;
    m_portamento_coef[3] = 0;
    m_portamento_step[0] = PORTAMENTO_STEP_NONE;
    m_portamento_step[1] = PORTAMENTO_STEP_NONE;
    m_portamento_step[2] = PORTAMENTO_STEP_NONE;
    m_portamento_step[3] = PORTAMENTO_STEP_NONE;

    set_mixer_osc_mix(0);
    set_osc2_coarse  (64);
    set_osc2_pitch   (64);
    set_stretch_tune (64);
    set_coarse_tune  (64);
    set_fine_tune    (64);

    m_waveform_index[0] = 0;
    m_waveform_index[1] = 0;
    m_waveform[0] = WAVEFORM_SAW;
    m_waveform[1] = WAVEFORM_SAW;
    m_pitch_target[0] = 60 << (24 - 2);
    m_pitch_target[1] = 60 << (24 - 2);
    m_pitch_target[2] = 60 << (24 - 2);
    m_pitch_target[3] = 60 << (24 - 2);
    m_pitch_current[0] = m_pitch_target[0];
    m_pitch_current[1] = m_pitch_target[1];
    m_pitch_current[2] = m_pitch_target[2];
    m_pitch_current[3] = m_pitch_target[3];
    m_wave_table[0] = g_osc_saw_wave_tables[0];
    m_wave_table[1] = g_osc_saw_wave_tables[0];
    m_wave_table[2] = g_osc_saw_wave_tables[0];
    m_wave_table[3] = g_osc_saw_wave_tables[0];
    m_wave_table[4] = g_osc_saw_wave_tables[0];
    m_wave_table[5] = g_osc_saw_wave_tables[0];
    m_wave_table[6] = g_osc_saw_wave_tables[0];
    m_wave_table[7] = g_osc_saw_wave_tables[0];
    m_wave_table[8] = g_osc_saw_wave_tables[0];
    m_wave_table[9] = g_osc_saw_wave_tables[0];
    m_wave_table[10] = g_osc_saw_wave_tables[0];
    m_wave_table[11] = g_osc_saw_wave_tables[0];
    m_wave_table[12] = g_osc_sine_wave_tables[0];
    m_wave_table[13] = g_osc_sine_wave_tables[0];
    m_wave_table[14] = g_osc_sine_wave_tables[0];
    m_wave_table[15] = g_osc_sine_wave_tables[0];
    m_wave_table[16] = g_osc_saw_wave_tables[0];
    m_wave_table[17] = g_osc_saw_wave_tables[0];
    m_wave_table[18] = g_osc_saw_wave_tables[0];
    m_wave_table[19] = g_osc_saw_wave_tables[0];
    m_freq[0] = g_osc_freq_table[0];
    m_freq[1] = g_osc_freq_table[0];
    m_freq[2] = g_osc_freq_table[0];
    m_freq[3] = g_osc_freq_table[0];
    m_freq[4] = g_osc_freq_table[0];
    m_freq[5] = g_osc_freq_table[0];
    m_freq[6] = g_osc_freq_table[0];
    m_freq[7] = g_osc_freq_table[0];
    m_freq_base[0] = g_osc_freq_table[0];
    m_freq_base[1] = g_osc_freq_table[0];
    m_freq_base[2] = g_osc_freq_table[0];
    m_freq_base[3] = g_osc_freq_table[0];
    m_freq_base[4] = g_osc_freq_table[0];
    m_freq_base[5] = g_osc_freq_table[0];
    m_freq_base[6] = g_osc_freq_table[0];
    m_freq_base[7] = g_osc_freq_table[0];

    m_osc1_shape_current[0] = 0;
    m_osc1_shape_current[1] = 0;
    m_osc1_shape_current[2] = 0;
    m_osc1_shape_current[3] = 0;
    update_multi_saw_detune<0>();  // From the first sample, as the frequency and the Shape above (then at the control rate)
    update_multi_saw_detune<1>();
    update_multi_saw_detune<2>();
    update_multi_saw_detune<3>();
    m_osc1_shape_lfo_target[0] = 0;
    m_osc1_shape_lfo_target[1] = 0;
    m_osc1_shape_lfo_target[2] = 0;
    m_osc1_shape_lfo_target[3] = 0;
    m_osc1_shape_eg_target[0] = 0;
    m_osc1_shape_eg_target[1] = 0;
    m_osc1_shape_eg_target[2] = 0;
    m_osc1_shape_eg_target[3] = 0;
    for (uint8_t i = 0; i < 4; ++i) {
      m_osc1_phase_modulation_frequency_ratio_candidate[i] = 2;  // (((0 + 2) >> 2) << 1) + 2, at Morph 0
    }
    set_synth_id(0);
    m_osc1_shape_base_stage_1 = m_osc1_shape_base_current = 0;

    // Ring Mod: an upper sideband (n f1 + f2) above the Nyquist frequency folds back to SAMPLING_RATE - (n f1 + f2), which is not heard
    // above 20 kHz; Osc 1 holds the harmonics up to FREQUENCY_MAX, so that its mipmap is raised by -12 log2((SAMPLING_RATE - 20 kHz - f2) / FREQUENCY_MAX)
    // semitones (f2: the frequency of Osc 2, at the top of its Note Number), 0 up to f2 of about 5 kHz (as without the Ring Mod)
    for (uint32_t i = 0; i < 128; ++i) {
      float f2    = 440.0f * powf(2.0f, ((static_cast<float>(i) + 0.5f) - 69.0f) / 12.0f);
      float limit = static_cast<float>(SAMPLING_RATE) - 20000.0f - f2;
      float semitones = (limit <= 0.0f) ? 127.0f : ceilf(-12.0f * log2f(limit / FREQUENCY_MAX));
      m_ring_mipmap_offset[i] = static_cast<uint8_t>(clamp(static_cast<int32_t>(semitones), 0, 127));
    }

    for (uint8_t i = 0; i < OSC_MIX_TABLE_LENGTH; ++i) {
      m_mix_table[i] = static_cast<int16_t>(sqrtf(static_cast<float>(i) /
                                            (OSC_MIX_TABLE_LENGTH - 1)) * (1 << 10));
    }

    set_pitch_bend_range(2);
  }

  template <uint8_t N>
  INLINE void set_osc_waveform(uint8_t controller_value) {
    static uint8_t waveform_tables[3][6] = {
      {
        WAVEFORM_SAW,
        WAVEFORM_SQUARE,
        WAVEFORM_TRIANGLE,
        WAVEFORM_SINE,
        WAVEFORM_1_WAVE_TABLE,
        WAVEFORM_1_PULSE,
      },
      {
        WAVEFORM_SAW,
        WAVEFORM_SQUARE,
        WAVEFORM_TRIANGLE,
        WAVEFORM_SINE,
        WAVEFORM_2_RING,
        WAVEFORM_2_NOISE,
      },
      {
        WAVEFORM_SAW,
        WAVEFORM_SQUARE,
        WAVEFORM_TRIANGLE,
        WAVEFORM_SINE,
        WAVEFORM_SQUARE,
        WAVEFORM_SQUARE,
      },
    };

    int32_t index = ((controller_value * 10) + 128) >> 8;

    m_waveform_index[N] = index;
    m_waveform[N] = waveform_tables[N][index];

    if (m_waveform_index[N] == 0) { // Saw Wave
      if (m_saw_wave_mode_curved) {
        m_waveform[N] = WAVEFORM_SAW2;
      } else {
        m_waveform[N] = WAVEFORM_SAW;
      }
    }
  }

  INLINE void set_osc1_shape(uint8_t controller_value) {
    // The shape scale really ends at 128, which the EG/LFO modulation also reaches,
    // so the controller value 127 keeps mapping to it
    m_osc1_shape_target =
      ((controller_value == 127) ? 128 : controller_value) << 8;
  }

  INLINE void set_osc1_morph(uint8_t controller_value) {
    m_osc1_morph_target = controller_value;
  }

  INLINE void set_mixer_sub_osc(uint8_t controller_value) {
    m_mixer_noise_sub_osc_target = ((((controller_value + 1) >> 1) << 1) - 64) << 4;
  }

  INLINE int16_t get_pitch_mod_amt_table(uint8_t controller_value) {
    static int16_t pitch_mod_amt_table[128] = {
     -30720, -30720, -24576, -18432, -15360, -12288, -10752,  -9216,
      -7680,  -6144,  -5888,  -5632,  -5376,  -5120,  -4864,  -4608,
      -4352,  -4096,  -3840,  -3584,  -3328,  -3072,  -2816,  -2560,
      -2304,  -2048,  -1792,  -1536,  -1280,  -1024,   -768,   -512,
       -256,   -248,   -240,   -232,   -224,   -216,   -208,   -200,
       -192,   -184,   -176,   -168,   -160,   -152,   -144,   -136,
       -128,   -120,   -112,   -104,    -96,    -88,    -80,    -72,
        -64,    -56,    -48,    -40,    -32,    -24,    -16,     -8,
         +0,     +8,    +16,    +24,    +32,    +40,    +48,    +56,
        +64,    +72,    +80,    +88,    +96,   +104,   +112,   +120,
       +128,   +136,   +144,   +152,   +160,   +168,   +176,   +184,
       +192,   +200,   +208,   +216,   +224,   +232,   +240,   +248,
       +256,   +512,   +768,  +1024,  +1280,  +1536,  +1792,  +2048,
      +2304,  +2560,  +2816,  +3072,  +3328,  +3584,  +3840,  +4096,
      +4352,  +4608,  +4864,  +5120,  +5376,  +5632,  +5888,  +6144,
      +7680,  +9216, +10752, +12288, +15360, +18432, +24576, +30720,
    };

    return pitch_mod_amt_table[controller_value];
  }

  template <uint8_t N>
  INLINE void set_pitch_eg_amt(uint8_t controller_value) {
    m_pitch_eg_amt[N] = get_pitch_mod_amt_table(controller_value);
  }

  INLINE void set_shape_eg_amt(uint8_t controller_value) {
    // Controller value 1 maps to 0 like controller value 0 does, so that the
    // reachable amounts stay a mirror image on the minus and the plus side;
    // the Shape -128 to +128 (the whole range of the Shape) at the full EG
    m_shape_eg_amt =
      (((controller_value == 1)   ? 0   :
       ((controller_value == 127) ? 128 : controller_value)) - 64);
  }

  template <uint8_t N>
  INLINE void set_pitch_lfo_amt(uint8_t controller_value) {
    m_pitch_lfo_amt[N] = get_pitch_mod_amt_table(controller_value);
  }

  INLINE void set_shape_lfo_amt(uint8_t controller_value) {
    // Controller value 1 maps to 0 like controller value 0 does, so that the
    // reachable amounts stay a mirror image on the minus and the plus side
    // (the Shape -64 to +64 at the full LFO, e.g. the pulse width 0% to 100% around 64 with the Pulse Wave)
    m_shape_lfo_amt =
      -((((controller_value == 1)   ? 0   :
         ((controller_value == 127) ? 128 : controller_value)) - 64));
  }

  // The phase shift of the Multi Saw of Voice N, by N plus the Synth ID (so that the Synths of PRA32-U2/M differ)
  INLINE void set_synth_id(uint32_t synth_id) {
    for (uint32_t n = 0; n < 4; ++n) {
      m_phase_shift_base[n] = (127 * (4 - ((n + synth_id) & 0x03))) << (5 + 16 - 2);
    }
  }

  // The Morph by the EG and the LFO, as the Shape: -128 to +128 at the full EG (the whole range of the Morph),
  // and -64 to +64 at the full LFO
  INLINE void set_morph_eg_amt(uint8_t controller_value) {
    m_morph_eg_amt =
      (((controller_value == 1)   ? 0   :
       ((controller_value == 127) ? 128 : controller_value)) - 64);
  }

  INLINE void set_morph_lfo_amt(uint8_t controller_value) {
    m_morph_lfo_amt =
      -((((controller_value == 1)   ? 0   :
         ((controller_value == 127) ? 128 : controller_value)) - 64));
  }

  INLINE void set_mixer_osc_mix(uint8_t controller_value) {
    m_mixer_osc_mix_target = ((controller_value + 1) >> 1) << 1;
  }

  INLINE void set_osc2_coarse(uint8_t controller_value) {
    m_osc2_coarse = clamp(controller_value - 64, -60, +60);
  }

  INLINE void set_osc2_pitch(uint8_t controller_value) {
    static int16_t m_osc2_pitch_table[128] = {
      -3072, -3072, -3072, -3072, -3072, -3072, -3072, -3072,
      -3072, -3072, -2944, -2816, -2688, -2560, -2432, -2304,
      -2176, -2048, -1920, -1792, -1664, -1536, -1408, -1280,
      -1152, -1024,  -896,  -768,  -640,  -512,  -384,  -256,
       -128,  -124,  -120,  -116,  -112,  -108,  -104,  -100,
        -96,   -92,   -88,   -84,   -80,   -76,   -72,   -68,
        -64,   -60,   -56,   -52,   -48,   -44,   -40,   -36,
        -32,   -28,   -24,   -20,   -16,   -12,    -8,    -4,
         +0,    +4,    +8,   +12,   +16,   +20,   +24,   +28,
        +32,   +36,   +40,   +44,   +48,   +52,   +56,   +60,
        +64,   +68,   +72,   +76,   +80,   +84,   +88,   +92,
        +96,  +100,  +104,  +108,  +112,  +116,  +120,  +124,
       +128,  +256,  +384,  +512,  +640,  +768,  +896, +1024,
      +1152, +1280, +1408, +1536, +1664, +1792, +1920, +2048,
      +2176, +2304, +2432, +2560, +2688, +2816, +2944, +3072,
      +3072, +3072, +3072, +3072, +3072, +3072, +3072, +3072,
    };

    m_osc2_pitch = m_osc2_pitch_table[controller_value];
  }

  INLINE void set_stretch_tune(uint8_t controller_value) {
    m_stretch_tune = controller_value - 64;
  }

  INLINE void set_coarse_tune(uint8_t controller_value) {
    m_coarse_tune = controller_value - 64;
  }

  INLINE void set_fine_tune(uint8_t controller_value) {
    m_fine_tune = controller_value - 64;
  }

  // The drift of each oscillator starts from a random value with the spread it has after a long time,
  // not from 0, which it would take a few minutes to leave: the sum of 4 noises (nearly a normal
  // distribution) scaled to the RMS of the low pass of the noise (2^30 / sqrt(3) * sqrt(2^-17)),
  // 181 / 512 of the sum. The noise is of a generator of its own with a fixed seed, so that it starts
  // the same at every start
  INLINE void start_drift(PRA32_U2_NoiseGen& noise_gen) {
    for (uint32_t i = 0; i < sizeof(m_drift_noise) / sizeof(m_drift_noise[0]); ++i) {
      m_drift_noise[i] = random_drift_noise(noise_gen);
    }
  }

  static INLINE int32_t random_drift_noise(PRA32_U2_NoiseGen& noise_gen) {
    int32_t sum = noise_gen.process() + noise_gen.process() + noise_gen.process() + noise_gen.process();
    return ((sum >> 2) * 181) >> 7;
  }

  INLINE void set_drift(uint8_t controller_value) {
    m_drift = ((controller_value + 1) >> 1) << 3;
  }

  INLINE void set_saw_wave_mode(uint8_t controller_value) {
    boolean saw_wave_mode_curved = (controller_value >= 64);

    if (m_saw_wave_mode_curved != saw_wave_mode_curved) {
      m_saw_wave_mode_curved = saw_wave_mode_curved;

      if (m_waveform_index[0] == 0) { // Saw Wave
        if (m_saw_wave_mode_curved) {
          m_waveform[0] = WAVEFORM_SAW2;
        } else {
          m_waveform[0] = WAVEFORM_SAW;
        }
      }

      if (m_waveform_index[1] == 0) { // Saw Wave
        if (m_saw_wave_mode_curved) {
          m_waveform[1] = WAVEFORM_SAW2;
        } else {
          m_waveform[1] = WAVEFORM_SAW;
        }
      }
    }
  }

  // Portamento Time (0-127), or PORTAMENTO_NONE for none (e.g. while Portamento Switch is off): the exponential one
  // (ESw and EAu) by the time constant of g_portamento_coef_table (0 for none, too), and the linear one (LSw and LAu)
  // by the rate of g_portamento_rate_table, an octave in the time (as the exponential one; 0 for none, too)
  template <uint8_t N>
  INLINE void set_portamento(uint8_t controller_value) {
    set_portamento_of(N, controller_value);
  }

  // Not inlined (each synth calls it at many places of its note on, which is in the RAM)
  __attribute__((noinline)) void __not_in_flash_func(set_portamento_of)(uint32_t n, uint8_t controller_value) {
    boolean none = (controller_value > 127);
    m_portamento_coef[n] = none ? 0 : g_portamento_coef_table[controller_value];
    m_portamento_step[n] = none ? PORTAMENTO_STEP_NONE : g_portamento_rate_table[controller_value];
  }

  // Portamento Mode LSw and LAu (true), or ESw and EAu (false), for all the Voices (the glides under way too)
  INLINE void set_portamento_linear(boolean linear) {
    m_portamento_linear = linear;
  }

  template <uint8_t N>
  INLINE void note_on(uint8_t note_number) {
    note_on_of(N, note_number);
  }

  // Not inlined (each synth calls it at many places of its note on, which is in the RAM)
  __attribute__((noinline)) void __not_in_flash_func(note_on_of)(uint32_t n, uint8_t note_number) {
    m_pitch_target[n] = clamp(note_number, NOTE_NUMBER_MIN, NOTE_NUMBER_MAX) << (24 - 2);
    if (m_portamento_linear ? (m_portamento_step[n] == PORTAMENTO_STEP_NONE) : (m_portamento_coef[n] == 0)) {
      m_pitch_current[n] = m_pitch_target[n];
    }
    m_osc_on[n] = true;
  }

  template <uint8_t N>
  INLINE void note_off() {
    m_osc_on[N] = false;
  }

  INLINE void set_pitch_bend_range(uint8_t controller_value) {
    uint8_t range = controller_value;
    if (range > 64) {
      range = 64;
    }
    m_pitch_bend_range = range;
    update_pitch_bend();
  }

  INLINE void set_pitch_bend(int16_t pitch_bend) {
    m_pitch_bend = pitch_bend;
    update_pitch_bend();
  }

  INLINE int32_t get_osc_pitch(uint8_t index) {
    int32_t pitch_temp = (m_pitch_current[index] >> (8 - 2)) + m_pitch_bend_normalized;
    pitch_temp += (m_coarse_tune << 16) + (m_fine_tune << 10);
    pitch_temp += ((pitch_temp - (60 << 16)) * m_stretch_tune) >> 13;
    return clamp(pitch_temp, NOTE_NUMBER_MIN << 16, NOTE_NUMBER_MAX << 16);
  }

  // The phases of Osc 1 and Osc 2 of every Voice from random values (the same at every start, by a
  // generator with a fixed seed), so that the oscillators, free running as on an analog synth, do not
  // start in phase with each other (e.g. Osc 1 and Osc 2 of the first notes after the start); also at
  // All Sound Off, back to the same values (a known state, as the reset to 0 did before)
  INLINE void start_phases(PRA32_U2_NoiseGen& noise_gen) {
    for (uint32_t i = 0; i < sizeof(m_phase) / sizeof(m_phase[0]); ++i) {
      m_phase[i] = static_cast<uint32_t>(noise_gen.process()) << 9;
    }
  }

  // RESTRICT_SQR_WT: as for process(), where the Shape and the Morph of Sqr, WT, and Tri are not used
  template <uint8_t N, boolean RESTRICT_SQR_WT = false>
  INLINE void process_at_low_rate(uint32_t count, int32_t lfo_level, int32_t eg_level, int32_t drift_noise_int23) {
    update_pitch_current<N>();
    update_osc1_shape<N>(lfo_level, eg_level);
    if (is_balance_smoothing_period(count)) {
      update_osc1_morph<N>(lfo_level, eg_level);  // At 6 kHz, as the Morph itself is smoothed
    }
    update_osc1_shape_effective<N, RESTRICT_SQR_WT>();
    update_freq_base<N + 4, RESTRICT_SQR_WT>(lfo_level, eg_level);  // Osc 2 first: the mipmap of Osc 1 follows it with the Ring Mod
    update_freq_base<N + 0, RESTRICT_SQR_WT>(lfo_level, eg_level);

    switch (count & 0x07) {
    case ((N * 0x01) + 0x00):
      update_freq_offset<N + 0>(drift_noise_int23);
      break;
    case ((N * 0x01) + 0x04):
      update_freq_offset<N + 4>(drift_noise_int23);
      break;
    }

    update_tri_fold<N, RESTRICT_SQR_WT>();
    update_multi_saw_detune<N>();
  }

  // Osc 1 Saw: the detune of the Multi Saw a sample, by the Shape and the frequency of Osc 1 (both updated above, at the
  // control rate). The tune (9 at the Shape 0 to 307 at 128) is (k * 2385) >> 8 at the steps k = 1 to 33, 4 values of the
  // Shape a step, and in between interpolated linearly by the Shape in Q8 (10 bits of the fraction), so that it changes
  // smoothly (also with the EG and LFO modulations); at the multiples of 4, the same as before (the steps alone)
  template <uint8_t N>
  INLINE void update_multi_saw_detune() {
    uint32_t depth    = maximum(m_osc1_shape_current[N] - (128 << 8), 0);  // 0 to 128 << 8
    uint32_t k        = (depth >> 10) + 1;                                 // 1 to 33
    uint32_t fraction = depth & 0x3FF;
    uint32_t tune_0   = (k * 2385) >> 8;
    uint32_t tune_1   = ((k + 1) * 2385) >> 8;
    uint32_t tune_q10 = (tune_0 << 10) + ((tune_1 - tune_0) * fraction);
    const int8_t MORPH_TUNE_DENOM_BITS = 15;
    uint32_t freq_shape_morph =
      static_cast<uint32_t>((static_cast<uint64_t>(m_freq[N] >> 1) * tune_q10) >> (MORPH_TUNE_DENOM_BITS + 10));
    m_freq_shape_morph[N] = (freq_shape_morph << 1) + (N + 4);
  }

  INLINE void process_at_low_rate_global(uint8_t count) {
    if (is_balance_smoothing_period(count)) {
      update_osc1_morph_current();
      update_mixer_current();
    }

    // The steps of the Shape are easily heard (e.g. in the pulse width), so the
    // smoothing is slower, in Q16 so that the tail is not held to 1 step of Q8.
    // The Shape and the Amt parameters are the same for all voices, so they
    // are smoothed once here, not per voice
    if (is_slow_smoothing_period(count)) {
      int32_t osc1_shape = clamp((128 << 8) + m_osc1_shape_target, (0 << 8), (256 << 8));
      approach_exp_slow(m_osc1_shape_base_stage_1, m_osc1_shape_base_current, osc1_shape << 8);
      approach_exp_slow(m_shape_eg_amt_stage_1,  m_shape_eg_amt_current,  static_cast<int32_t>(m_shape_eg_amt)  << 16);
      approach_exp_slow(m_shape_lfo_amt_stage_1, m_shape_lfo_amt_current, static_cast<int32_t>(m_shape_lfo_amt) << 16);
      approach_exp_slow(m_morph_eg_amt_stage_1,  m_morph_eg_amt_current,  static_cast<int32_t>(m_morph_eg_amt)  << 16);
      approach_exp_slow(m_morph_lfo_amt_stage_1, m_morph_lfo_amt_current, static_cast<int32_t>(m_morph_lfo_amt) << 16);
    }
  }

  template <uint8_t N, boolean RESTRICT_SAW = false, boolean RESTRICT_SQR_WT = false>
  INLINE int32_t process(int32_t noise_int23) {
#if 1
    return process_osc<N, RESTRICT_SAW, RESTRICT_SQR_WT>(noise_int23);
#else
    return = 0;
#endif
  }

private:
  INLINE const int16_t* get_wave_table(uint8_t waveform, uint8_t note_number) {
    static int16_t** wave_table_table[9] = {
      g_osc_saw_wave_tables,       // WAVEFORM_SAW           = 0
      g_osc_square_wave_tables,    // WAVEFORM_SQUARE        = 1
      g_osc_triangle_wave_tables,  // WAVEFORM_TRIANGLE      = 2
      g_osc_sine_wave_tables,      // WAVEFORM_SINE          = 3
      g_osc_square_wave_tables,    // WAVEFORM_1_WAVE_TABLE  = 4
      g_osc_saw_wave_tables,       // WAVEFORM_1_PULSE       = 5
      g_osc_square_wave_tables,    // WAVEFORM_2_NOISE       = 6
      g_osc_saw2_wave_tables,      // WAVEFORM_SAW2          = 7
      g_osc_sine_wave_tables,      // WAVEFORM_2_RING        = 8
    };

    return wave_table_table[waveform][note_number - NOTE_NUMBER_MIN];
  }

  // The tables are not all the same length: the ones that hold many harmonics
  // are longer, so that the images the linear interpolation leaves stay low.
  // Each table carries its own number of index bits in the entry before the
  // samples, which is what the pointer in the table array points past
  // On the RP2350, the two samples are read as one 32-bit word (unaligned, which the Cortex-M33 allows)
  // and written to BASE_1AND0 of INTERP0 at once, each half sign-extended (both lanes signed), and the
  // weight is written as it is, as the blend uses only its 8 LSBs: fewer instructions, the same result
  INLINE int16_t get_wave_level(const int16_t* wave_table, uint32_t phase_24) {
    return get_wave_level_of_bits(wave_table, phase_24, static_cast<uint32_t>(wave_table[-1]));
  }

  // The same, with the samples (bits) known (e.g. the Sine Wave, OSC_WAVE_TABLE_SAMPLES_BITS)
  INLINE int16_t get_wave_level_of_bits(const int16_t* wave_table, uint32_t phase_24, uint32_t samples_bits) {
    uint32_t curr_index  = (phase_24 & 0xFFFFFF) >> (24 - samples_bits);
#if defined(ARDUINO_ARCH_RP2040)
    uint32_t both_data;
    std::memcpy(&both_data, &wave_table[curr_index], sizeof(both_data));  // [curr_index] and [curr_index + 1]
    interp0->accum[1]    = phase_24 >> (24 - samples_bits - 8);  // The weight in the 8 LSBs
    interp0->base01      = both_data;
    int16_t  level       = static_cast<int16_t>(interp0->peek[1]); // lerp
#else  // defined(ARDUINO_ARCH_RP2040)
    uint16_t next_weight = (phase_24 >> (24 - samples_bits - 8)) & 0xFF;
    int16_t  curr_data   = wave_table[curr_index + 0];
    int16_t  next_data   = wave_table[curr_index + 1];
    int16_t  level       = curr_data + (((next_data - curr_data) * next_weight) >> 8); // lerp
#endif  // defined(ARDUINO_ARCH_RP2040)
    return level;
  }

  INLINE const uint16_t (* get_wave_shape_table(uint8_t osc1_morph_control))[OSC_WAVE_SHAPE_TABLE_LEN_X][OSC_WAVE_SHAPE_TABLE_LEN_Y] {
    static const uint16_t (* wave_shape_table[6])[OSC_WAVE_SHAPE_TABLE_LEN_X][OSC_WAVE_SHAPE_TABLE_LEN_Y] = {
      &g_osc_wave_shape_table_0,
      &g_osc_wave_shape_table_1,
      &g_osc_wave_shape_table_2,
      &g_osc_wave_shape_table_3,
      &g_osc_wave_shape_table_4,
      &g_osc_wave_shape_table_5,
    };

    uint32_t index = ((osc1_morph_control * 10) + 128) >> 8;

    return wave_shape_table[index];
  }

  INLINE uint32_t get_osc_wave_shape_data(const uint16_t (* wave_shape_table)[OSC_WAVE_SHAPE_TABLE_LEN_X][OSC_WAVE_SHAPE_TABLE_LEN_Y], uint32_t shape, uint16_t saw_number) {
    uint16_t curr_index  = shape >> (8 - 0);
    uint16_t next_weight = shape & ((1 << (8 - 0)) - 1);
    int32_t curr_data    = (*wave_shape_table)[curr_index + 0][saw_number] << 1;
    int32_t next_data    = (*wave_shape_table)[curr_index + 1][saw_number] << 1;
    int32_t data         = (curr_data << 8) + (((next_data - curr_data) * next_weight) << 0); // lerp
    return data;
  }

  template <uint8_t N, boolean RESTRICT_SAW = false, boolean RESTRICT_SQR_WT = false>
  INLINE int32_t process_osc(int32_t noise_int23) {
    int32_t result = 0;
    int32_t osc1_wave;  // Osc 1 before its gain (for the Ring Mod)

    // Kept in a local: the stores to interp0 (volatile uint32_t) may alias
    // m_phase (uint32_t), which would otherwise make every table lookup reload it
    const uint32_t osc1_phase = m_phase[N];

    // The phase is advanced after the current level is output, and a crossing
    // detected by this advance takes effect from the next sample
    const uint32_t osc1_phase_next = osc1_phase + m_freq[N];
    boolean new_period_osc1 = (osc1_phase_next & 0x00FFFFFF) < m_freq[N]; // crossing the begin of a osc 1 wave

    if (m_waveform[0] == WAVEFORM_SINE) {
      // For Sine Wave (wave_3)
      // The phase modulation (FM) is not band-limited: what it folds back at a high depth, ratio, or pitch is
      // a part of the sound, as in an FM synth (by design)
      uint16_t osc1_phase_modulation_depth = maximum(m_osc1_shape_current[N] - (128 << 8), 0);

      uint32_t phase_3 = (((osc1_phase >> 1) & 0x01FFFFFF) * m_osc1_phase_modulation_frequency_ratio[N]) >> 1;
      // The one Sine table (the same for all the notes) and its samples, known at the compile time
      const int16_t* wave_table_sine = g_osc_sine_wave_table_h1 + 1;
      int16_t wave_3 = get_wave_level_of_bits(wave_table_sine, phase_3, OSC_WAVE_TABLE_SAMPLES_BITS);

      uint32_t phase_0 = osc1_phase + ((wave_3 * osc1_phase_modulation_depth) >> 4);
      int32_t wave_0 = get_wave_level_of_bits(wave_table_sine, phase_0, OSC_WAVE_TABLE_SAMPLES_BITS);
      osc1_wave = wave_0;
      result += (osc1_wave * m_osc1_gain * OSC_LEVEL) >> 8;

      // The ratio by the Morph (see update_osc1_morph()), taken at the start of a period
      m_osc1_phase_modulation_frequency_ratio[N] = (m_osc1_phase_modulation_frequency_ratio[N] * (1 - new_period_osc1)) + (m_osc1_phase_modulation_frequency_ratio_candidate[N] * new_period_osc1);
    } else if ((m_waveform[0] == WAVEFORM_SAW) || (m_waveform[0] == WAVEFORM_SAW2)) {
if constexpr (RESTRICT_SAW == false) {
      // The detune a sample, by update_multi_saw_detune() at the control rate
      const uint32_t phase_shape_morph = m_phase_shape_morph[N];
      m_phase_shape_morph[N] = phase_shape_morph + m_freq_shape_morph[N];

      uint32_t phase_shift_base = m_phase_shift_base[N];

      int32_t wave_0   = get_wave_level(m_wave_table[N], osc1_phase);
      int32_t wave_0_0 = wave_0;
      int32_t wave_0_1 = get_wave_level(m_wave_table[N], osc1_phase - (phase_shape_morph * 1) - (phase_shift_base * 3));
      int32_t wave_0_2 = get_wave_level(m_wave_table[N], osc1_phase + (phase_shape_morph * 1) + (phase_shift_base * 5));
      int32_t wave_0_3 = get_wave_level(m_wave_table[N], osc1_phase - (phase_shape_morph * 3) - (phase_shift_base * 5));
      int32_t wave_0_4 = get_wave_level(m_wave_table[N], osc1_phase + (phase_shape_morph * 3) + (phase_shift_base * 1));
      int32_t wave_0_5 = get_wave_level(m_wave_table[N], osc1_phase - (phase_shape_morph * 5) - (phase_shift_base * 1));
      int32_t wave_0_6 = get_wave_level(m_wave_table[N], osc1_phase + (phase_shape_morph * 5) + (phase_shift_base * 3));

      int32_t multi_saw_mix = m_osc1_morph_mix_q4[N];
      osc1_wave = (  ( multi_saw_mix              * (((wave_0_0 + wave_0_1 + wave_0_2 + wave_0_3 + wave_0_4 + wave_0_5 + wave_0_6) << 1) / 5))
                   + (((64 << 4) - multi_saw_mix) *    wave_0)) >> (6 + 4);
      result += (osc1_wave * m_osc1_gain * OSC_LEVEL) >> 8;
} else {
      int32_t wave_0 = get_wave_level(m_wave_table[N], osc1_phase);
      osc1_wave = wave_0;
      result += (osc1_wave * m_osc1_gain * OSC_LEVEL) >> 8;
}
    } else if (m_waveform[0] == WAVEFORM_SQUARE) {
if constexpr (RESTRICT_SQR_WT == false) {
      int32_t wave_0    = +get_wave_level(m_wave_table[N], osc1_phase);
      int32_t wave_0_0  = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][0 ]);
      int32_t wave_0_1  = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][1 ]);
      int32_t wave_0_2  = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][2 ]);
      int32_t wave_0_3  = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][3 ]);
      int32_t wave_0_4  = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][4 ]);
      int32_t wave_0_5  = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][5 ]);
      int32_t wave_0_6  = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][6 ]);
      int32_t wave_0_7  = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][7 ]);
      int32_t wave_0_8  = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][8 ]);
      int32_t wave_0_9  = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][9 ]);
      int32_t wave_0_10 = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][10]);
      int32_t wave_0_11 = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][11]);
      int32_t wave_0_12 = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][12]);
      int32_t wave_0_13 = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][13]);
      int32_t wave_0_14 = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][14]);
      int32_t wave_0_15 = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_sqr_shape_offset[N][15]);

      int32_t sqr_sync_mix = m_osc1_morph_mix_q4[N];
      osc1_wave = (  ( sqr_sync_mix              * (wave_0_0  + wave_0_1  + wave_0_2  + wave_0_3  + wave_0_4  + wave_0_5  + wave_0_6  + wave_0_7  +
                                                    wave_0_8  + wave_0_9  + wave_0_10 + wave_0_11 + wave_0_12 + wave_0_13 + wave_0_14 + wave_0_15))
                   + (((64 << 4) - sqr_sync_mix) *  wave_0)) >> (6 + 4);
      result += (osc1_wave * m_osc1_gain * OSC_LEVEL) >> 8;
} else {
      int32_t wave_0 = get_wave_level(m_wave_table[N], osc1_phase);
      osc1_wave = wave_0;
      result += (osc1_wave * m_osc1_gain * OSC_LEVEL) >> 8;
}
    } else if (m_waveform[0] == WAVEFORM_1_WAVE_TABLE) {
if constexpr (RESTRICT_SQR_WT == false) {
      int32_t wave_0_0  = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][0 ]);
      int32_t wave_0_1  = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][1 ]);
      int32_t wave_0_2  = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][2 ]);
      int32_t wave_0_3  = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][3 ]);
      int32_t wave_0_4  = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][4 ]);
      int32_t wave_0_5  = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][5 ]);
      int32_t wave_0_6  = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][6 ]);
      int32_t wave_0_7  = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][7 ]);
      int32_t wave_0_8  = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][8 ]);
      int32_t wave_0_9  = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][9 ]);
      int32_t wave_0_10 = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][10]);
      int32_t wave_0_11 = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][11]);
      int32_t wave_0_12 = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][12]);
      int32_t wave_0_13 = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][13]);
      int32_t wave_0_14 = +get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][14]);
      int32_t wave_0_15 = -get_wave_level(m_wave_table[N + 16], osc1_phase - m_osc1_wt_shape_offset[N][15]);

      osc1_wave = (64 * (wave_0_0  + wave_0_1  + wave_0_2  + wave_0_3  + wave_0_4  + wave_0_5  + wave_0_6  + wave_0_7  +
                         wave_0_8  + wave_0_9  + wave_0_10 + wave_0_11 + wave_0_12 + wave_0_13 + wave_0_14 + wave_0_15)
                  ) >> 6;
      result += (osc1_wave * m_osc1_gain * OSC_LEVEL) >> 8;
} else {
      int32_t wave_0 = get_wave_level(m_wave_table[N], osc1_phase);
      osc1_wave = wave_0;
      result += (osc1_wave * m_osc1_gain * OSC_LEVEL) >> 8;
}
    } else if (m_waveform[0] == WAVEFORM_TRIANGLE) {
      // Osc 1 Tri: the Triangle Wave folded, fold(g * x) (a triangle fold, at +1 and -1), made as
      // the Triangle Wave of g times the frequency (the slave, band-limited by its mipmap), whose phase g * x / 4
      // follows the naive Triangle Wave x of Osc 1, so that it runs backward after each peak of x: the turns at
      // the peaks, 2 a period, are the only corners left, each corrected for the jumps of its slope (the 4-point
      // PolyBLAMP) and of its 3rd derivative, over the 4 sub-samples around it; 2x oversampled (2 sub-samples a
      // sample, see tri_fold_2()), so that the corrections hold up to twice the frequency, and taken back to the
      // sampling rate by a half-band filter (see update_tri_fold()); the Morph mixes the Triangle Wave (0, exactly
      // as before) and the folded one (127), 2 values a step, as the Saw and the Square Waves
      int32_t x = get_wave_level(m_wave_table[N], osc1_phase);  // Q13
      int32_t wave = x;
      int32_t tri_mix = m_osc1_morph_mix_q4[N];
if constexpr (RESTRICT_SQR_WT == false) {  // the same load at any Morph, as the Saw and the Square Waves
        // The sub-samples at n - 1/2 (a) and n (b), ahead of Osc 1 by the delay of the filter (3.5 samples)
        int32_t y_a, y_b;
        tri_fold_2<N>((osc1_phase + 0x400000 + m_tri_fold_ahead[N]) & 0xFFFFFF, y_a, y_b);  // the peak -1 at 0, +1 at 0x800000

        // The half-band filter (15 taps of 96 kHz, 8 of them 0): a(n - 3) at the center (0.5), and the pairs of b around it,
        // b(n - 4 + i) and b(n - 3 - i) (i = 1 to 4); the windows are written twice, so that they are read as they are
        uint32_t index = m_tri_fold_sub_index[N];
        int32_t* sub_a = m_tri_fold_sub_a[N];
        int32_t* sub_b = m_tri_fold_sub_b[N];
        sub_a[index & 3]       = y_a;
        sub_a[(index & 3) + 4] = y_a;
        sub_b[index]           = y_b;
        sub_b[index + 8]       = y_b;
        m_tri_fold_sub_index[N] = (index + 1) & 7;
        const int32_t* b = &sub_b[index + 1];  // b(n - 7) to b(n)
        int32_t y = ((sub_a[(index & 3) + 1] << (TRI_FOLD_FILTER_BITS - 1)) +
                     (g_osc_tri_fold_filter_table[0] * (b[4] + b[3])) + (g_osc_tri_fold_filter_table[1] * (b[5] + b[2])) +
                     (g_osc_tri_fold_filter_table[2] * (b[6] + b[1])) + (g_osc_tri_fold_filter_table[3] * (b[7] + b[0]))) >> TRI_FOLD_FILTER_BITS;

        wave = x + (((y - x) * tri_mix) >> (6 + 4));
}
      osc1_wave = wave;
      result += (osc1_wave * m_osc1_gain * OSC_LEVEL) >> 8;
    } else if (m_waveform[0] == WAVEFORM_1_PULSE) {
      int32_t wave_0 = get_wave_level(m_wave_table[N + 16], osc1_phase);
      result += (wave_0 * m_osc1_gain * OSC_LEVEL) >> 8;

      // For Pulse Wave (wave_3): the 2nd Saw shifted back by the Shape, 0 to 128 for the whole period (the pulse width
      // 0% to 100%, 50% at 64), the same range as the other waves, which the EG and LFO modulations stay within
      uint32_t shape = clamp(m_osc1_shape_current[N] - (128 << 8), (0 << 8), (128 << 8));
      uint32_t phase_3 = osc1_phase - (shape << 9);  // (get_wave_level() takes the 24 LSBs)
      int16_t wave_3 = get_wave_level(m_wave_table[N + 16], phase_3);
      result += multiply_shift_right((wave_3 * m_osc1_gain * OSC_LEVEL) >> 8, m_osc1_morph_pulse_level_q4[N], 6 + 4);
      osc1_wave = wave_0 + ((wave_3 * m_osc1_morph_pulse_level_q4[N]) >> (6 + 4));
    } else {
      int32_t wave_0 = get_wave_level(m_wave_table[N], osc1_phase);
      osc1_wave = wave_0;
      result += (osc1_wave * m_osc1_gain * OSC_LEVEL) >> 8;
    }

    if (m_mixer_noise_sub_osc_current >= 0) {
      // Sub Osc (wave_1)
      int16_t wave_1 = get_wave_level(m_wave_table[N + 12], osc1_phase >> 1);
      result += (wave_1 * m_mixer_noise_sub_osc_current * OSC_LEVEL) >> 8;
    } else {
      // Noise (wave_1)
      int16_t wave_1 = noise_int23 >> 9;
      result += (wave_1 * -m_mixer_noise_sub_osc_current * OSC_LEVEL) >> 8;
    }

    m_phase[N] = osc1_phase_next;

    const uint32_t osc2_phase = m_phase[N + 4];
    if (m_waveform[1] != WAVEFORM_2_NOISE) {
      int32_t wave_2 = get_wave_level(m_wave_table[N + 4], osc2_phase);
if constexpr (RESTRICT_SQR_WT == false) {  // (none in the Lite, where Osc 2 RM is the Sine Wave)
      // Ring Mod (RM): Osc 1 as it sounds (with its Shape and Morph; not the Sub Osc nor the Noise) x the Sine Wave of Osc 2,
      // the sidebands at n f1 + f2 and |n f1 - f2|; the mipmap of Osc 1 is raised (see update_freq_base()), so that the upper sidebands
      // that fold back stay above 20 kHz (not with the Sine Wave of Osc 1, whose FM is not band-limited, as the FM itself)
      if (m_waveform[1] == WAVEFORM_2_RING) {
        wave_2 = (osc1_wave * wave_2) >> OSC_WAVE_TABLE_AMP_BITS;
      }
}
      result += (wave_2 * m_osc2_gain * OSC_LEVEL) >> 8;
    } else {
      // Noise (wave_2)
      int16_t wave_2 = noise_int23 >> 9;
      result += (wave_2 * m_osc2_gain * OSC_LEVEL) >> 8;
    }

    const uint32_t osc2_phase_next = osc2_phase + m_freq[N + 4];
    m_phase[N + 4] = osc2_phase_next;

    return result;
  }

  // The exponential Portamento and the linear one, both computed every time (the same load whichever is used): the
  // linear one moves the pitch by the step at most (a constant rate, as GM2), landing on the target exactly
  template <uint8_t N>
  INLINE void update_pitch_current() {
    if (m_osc_on[N]) {
      int32_t exponential;
      if (m_pitch_current[N] <= m_pitch_target[N]) {
        exponential = m_pitch_target[N]  - multiply_shift_right((m_pitch_target[N] - m_pitch_current[N]) << 2,             m_portamento_coef[N], 32);
      } else {
        exponential = m_pitch_current[N] + multiply_shift_right((m_pitch_target[N] - m_pitch_current[N]) << 2, (1 << 30) - m_portamento_coef[N], 32);
      }
      int32_t step   = m_portamento_step[N];
      int32_t linear = m_pitch_current[N] + clamp(m_pitch_target[N] - m_pitch_current[N], -step, step);
      m_pitch_current[N] = branchless_conditional(m_portamento_linear, linear, exponential);
    }
  }

  // Linear interpolation helper for Q8 fractional frequency values
  INLINE uint32_t lerp_freq(int32_t pitch_q16) {
    uint8_t idx = static_cast<uint8_t>(pitch_q16 >> 16);
    int32_t frac = pitch_q16 & 0xFFFF;

    // Safe branchless lookup using the extended table (0..128)
    uint32_t f0 = g_osc_freq_table[idx - NOTE_NUMBER_MIN];
    uint32_t f1 = g_osc_freq_table[(idx + 1) - NOTE_NUMBER_MIN];
    
    return f0 + multiply_shift_right(f1 - f0, frac, 16);
  }

  template <uint8_t N, boolean RESTRICT_SQR_WT = false>
  INLINE void update_freq_base(int32_t lfo_level_q23, int32_t eg_level_q23) {
    // 0. Round the Q23 control signals down to the resolution the Osc uses
    int32_t lfo_level = (lfo_level_q23 + (1 << 7)) >> 8;
    int32_t eg_level  = (eg_level_q23  + (1 << 7)) >> 8;

    // 1. Calculate base pitch in Q16 fixed-point
    int32_t pitch_temp = (m_pitch_current[N & 0x03] >> (8 - 2)) + m_pitch_bend_normalized;
    pitch_temp += (m_coarse_tune << 16) + (m_fine_tune << 10);
    pitch_temp += ((pitch_temp - (60 << 16)) * m_stretch_tune) >> 13;
    pitch_temp = clamp(pitch_temp, NOTE_NUMBER_MIN << 16, NOTE_NUMBER_MAX << 16);

    // 2. Add Pitch EG Modulation
    int16_t pitch_eg_amt;
    if (N >= 4) {
      pitch_eg_amt = m_pitch_eg_amt[1];
    } else {
      pitch_eg_amt = m_pitch_eg_amt[0];
    }
    pitch_temp += ((eg_level * pitch_eg_amt) >> 7);

    // 3. Add LFO Modulation and Coarse/Pitch Offset for Osc 2
    if (N >= 4) {
      pitch_temp += (lfo_level * m_pitch_lfo_amt[1]) >> 7;
      pitch_temp += (m_osc2_coarse << 16) + (m_osc2_pitch << 8);
    } else {
      pitch_temp += (lfo_level * m_pitch_lfo_amt[0]) >> 7;
    }

    // 4. Clamp within the valid Note Number range
    pitch_temp = clamp(pitch_temp, NOTE_NUMBER_MIN << 16, NOTE_NUMBER_MAX << 16);

    // 5. Separate variables for linear interpolation and wave table selection
    int32_t pitch_q16 = pitch_temp;
    
    // Exactly matches the original rounding logic for Mipmap selection
    uint8_t coarse = static_cast<uint8_t>((pitch_temp + (1 << 15)) >> 16);

    // 6. Generate precise frequency via direct linear interpolation
    m_freq_base[N] = lerp_freq(pitch_q16);
    m_freq[N] = m_freq_base[N] + m_freq_offset[N];

    // 7. Mipmap Wave Table Selection
    // The tables are switched right away, at whatever phase the Osc is. Waiting
    // for the phase 0 would switch the Saw and the Square at their jumps, where
    // the mipmaps differ the most
    if (N >= 4) {
      m_wave_table[N]      = get_wave_table(m_waveform[1], coarse);
      m_osc2_coarse_note[N & 0x03] = coarse;
    } else {
      // Ring Mod: the mipmap raised by the frequency of Osc 2 (see m_ring_mipmap_offset)
      uint8_t coarse_ring = coarse;
      if ((RESTRICT_SQR_WT == false) && (m_waveform[1] == WAVEFORM_2_RING)) {
        coarse_ring = minimum(coarse + m_ring_mipmap_offset[m_osc2_coarse_note[N]], static_cast<int32_t>(NOTE_NUMBER_MAX));
      }
      m_wave_table[N]      = get_wave_table(m_waveform[0], coarse_ring);
      m_wave_table[N + 16] = get_wave_table(WAVEFORM_SAW,  coarse_ring);
      m_osc1_coarse[N]     = coarse_ring;  // (for the slave of the Osc 1 Tri)

      int32_t coarse_sub = maximum((coarse - 12), NOTE_NUMBER_MIN);
      m_wave_table[N + 12] = get_wave_table(WAVEFORM_SINE, coarse_sub);
    }
  }

  template <uint8_t N>
  INLINE void update_freq_offset(int32_t drift_noise_int23) {
    // The noise smoothed by a one pole low pass at 1500 Hz (once every 8 counts), with a time constant of
    // about 44 s (2^16 updates), so that the pitch wanders very slowly, as a slight difference of each
    // oscillator that changes over a piece (about 1.4 cent RMS at 32, the Presets, 2.8 cent at 64, and
    // 5.6 cent at 127); it starts from a random value of the same spread (see start_drift())
    m_drift_noise[N] += ((drift_noise_int23 << 8) - m_drift_noise[N]) >> 16;

    // The drift r (Q24) is applied as the frequency ratio e^r, so that the
    // pitch drifts by (1200 / ln 2) * r cents, up and down symmetrically, the
    // same as the Filter cutoff. e^r - 1 is approximated by r + r^2 / 2
    int32_t drift_r = (m_drift_noise[N] >> 14) * m_drift;
    int32_t drift_ratio_minus_one = drift_r + multiply_shift_right(drift_r, drift_r, 25);

    m_freq_offset[N] = (N >> 2) << 1;
    m_freq_offset[N] += multiply_shift_right(m_freq_base[N], drift_ratio_minus_one, 24);

    m_freq[N] = m_freq_base[N] + m_freq_offset[N];
  }

  // The Morph is smoothed in Q16, for all waves, the same for all voices (see update_osc1_morph() for each voice)
  INLINE void update_osc1_morph_current() {
    approach_exp_slow(m_osc1_morph_stage_1, m_osc1_morph_base_current, static_cast<int32_t>(m_osc1_morph_target) << 16);
  }

  INLINE void update_mixer_current() {
    // The Osc Mix is in Q16, with the table interpolated, so that the gains do
    // not move in steps while smoothed (the Noise/Sub Osc level is in 1/16 steps already)
    approach_exp_slow(m_mixer_osc_mix_stage_1, m_mixer_osc_mix_current, static_cast<int32_t>(m_mixer_osc_mix_target) << 16);
    approach_exp_slow(m_mixer_noise_sub_osc_stage_1, m_mixer_noise_sub_osc_current, m_mixer_noise_sub_osc_target);
    int32_t mix_index_q16 = m_mixer_osc_mix_current >> 1;  // The target is even, 0 to 128
    m_osc1_gain = interpolate_table_q16(m_mix_table, OSC_MIX_TABLE_LENGTH - 1, ((OSC_MIX_TABLE_LENGTH - 1) << 16) - mix_index_q16);
    m_osc2_gain = interpolate_table_q16(m_mix_table, OSC_MIX_TABLE_LENGTH - 1, mix_index_q16);
  }

  template <uint8_t N>
  INLINE void update_osc1_shape(int32_t lfo_level_q23, int32_t eg_level_q23) {
    int32_t lfo_level = (lfo_level_q23 + (1 << 7)) >> 8;
    int32_t eg_level  = (eg_level_q23  + (1 << 7)) >> 8;

    // The Amt parameters are multiplied in Q7 (the product stays within 30 bits),
    // so that the smoothing is not lost by rounding them to integers
    m_osc1_shape_lfo_target[N] = -((lfo_level * (m_shape_lfo_amt_current >> 9)) >> (6 + 7));
    m_osc1_shape_eg_target[N] = (eg_level * (m_shape_eg_amt_current >> 9)) >> (6 + 7);
  }

  // The Morph of a voice, with the EG and the LFO modulations (as the Shape; they stay within the range of the
  // Morph, 0-127), at 6 kHz, and only what Osc 1 Wave uses of it. For the Sine Wave and the Wave Tables, it selects
  // the ratio or the table step by step, rounded to the controller value. For the Saw, Square, Triangle, and Pulse
  // Waves, it is a mix level, and their mappings of the controller value are interpolated in between (the same as
  // before at the controller values), so that the mix does not move in steps while smoothed or modulated
  template <uint8_t N>
  INLINE void update_osc1_morph(int32_t lfo_level_q23, int32_t eg_level_q23) {
    int32_t lfo_level = (lfo_level_q23 + (1 << 7)) >> 8;
    int32_t eg_level  = (eg_level_q23  + (1 << 7)) >> 8;

    // The Amt parameters are multiplied in Q7 (the product stays within 30 bits), as for the Shape
    int32_t morph_lfo = -((lfo_level * (m_morph_lfo_amt_current >> 9)) >> (6 + 7 - 8));
    int32_t morph_eg  = (eg_level * (m_morph_eg_amt_current >> 9)) >> (6 + 7 - 8);
    int32_t morph_q16 = clamp(m_osc1_morph_base_current + morph_lfo + morph_eg, (0 << 16), (127 << 16));

    int32_t morph    = morph_q16 >> 16;
    int32_t fraction = morph_q16 & 0xFFFF;

    if ((m_waveform[0] == WAVEFORM_SINE) || (m_waveform[0] == WAVEFORM_1_WAVE_TABLE)) {
      uint16_t morph_current = (morph_q16 + (1 << 15)) >> 16;
      m_osc1_morph_current[N] = morph_current;
      m_osc1_phase_modulation_frequency_ratio_candidate[N] = (((morph_current + 2) >> 2) << 1) + 2;
    } else if (m_waveform[0] == WAVEFORM_1_PULSE) {
      int32_t pulse_level_0 = ((morph - 63) >> 1) << 1;
      int32_t pulse_level_1 = ((morph - 62) >> 1) << 1;
      m_osc1_morph_pulse_level_q4[N] = (pulse_level_0 << 4) + (((pulse_level_1 - pulse_level_0) * fraction) >> 12);
    } else {
      int32_t mix_0 = (morph + 1) >> 1;
      int32_t mix_1 = (morph + 2) >> 1;
      m_osc1_morph_mix_q4[N] = (mix_0 << 4) + (((mix_1 - mix_0) * fraction) >> 12);
    }
  }

  // Osc 1 Tri: the corrections at a peak of the naive Triangle Wave between the sub-sample after q and the one after it
  // (one sub-sample ahead, as the corrections start a sub-sample before it): the weights of the sub-sample at q to the one
  // 3 after it (c0 to c3), by the time t from the next sub-sample to the peak (Q15, the table of 64 steps, lerp), times
  // the jumps (the signs: -k at +1, +k at -1)
  template <uint8_t N>
  INLINE void tri_fold_corner(uint32_t q, uint32_t freq_sub, int32_t& c0, int32_t& c1, int32_t& c2, int32_t& c3) {
    uint32_t q_next = q + freq_sub;
    uint32_t peak = ((q_next >> 23) + 1) << 23;  // the peak next after it (+1 at 0x800000, -1 at 0x1000000)
    if (q_next + freq_sub >= peak) {
      int32_t t = static_cast<int32_t>(((peak - q_next) * m_tri_fold_inv_freq[N]) >> 16);
      boolean plus_1 = ((peak & 0xFFFFFF) == 0x800000);
      int32_t k1 = plus_1 ? -m_tri_fold_k[N]  : m_tri_fold_k[N];
      int32_t k3 = plus_1 ? -m_tri_fold_k3[N] : m_tri_fold_k3[N];
      const int16_t* w0 = &g_osc_tri_fold_weight_table[(t >> 9) * 8];
      const int16_t* w1 = w0 + 8;
      int32_t f = t & 0x1FF;
      c0 += ((k1 * (w0[0] + (((w1[0] - w0[0]) * f) >> 9))) + (k3 * (w0[4] + (((w1[4] - w0[4]) * f) >> 9)))) >> 16;
      c1 += ((k1 * (w0[1] + (((w1[1] - w0[1]) * f) >> 9))) + (k3 * (w0[5] + (((w1[5] - w0[5]) * f) >> 9)))) >> 16;
      c2 += ((k1 * (w0[2] + (((w1[2] - w0[2]) * f) >> 9))) + (k3 * (w0[6] + (((w1[6] - w0[6]) * f) >> 9)))) >> 16;
      c3 += ((k1 * (w0[3] + (((w1[3] - w0[3]) * f) >> 9))) + (k3 * (w0[7] + (((w1[7] - w0[7]) * f) >> 9)))) >> 16;
    }
  }

  // Osc 1 Tri: the 2 sub-samples of the folded wave, at q - (the frequency / 2) (a) and q (b), q the phase of the naive
  // Triangle Wave, with the corrections of both, and those carried over to the next 3 sub-samples, at once
  template <uint8_t N>
  INLINE void tri_fold_2(uint32_t q, int32_t& y_a, int32_t& y_b) {
    uint32_t freq_sub = m_freq[N] >> 1;
    uint32_t q_a = (q - freq_sub) & 0xFFFFFF;
    int32_t tri_a = (1 << 22) - std::abs(static_cast<int32_t>(q_a) - 0x800000);  // the naive Triangle Wave (Q22)
    int32_t tri_b = (1 << 22) - std::abs(static_cast<int32_t>(q)   - 0x800000);
    int32_t c0 = m_tri_fold_carry[N][0];
    int32_t c1 = m_tri_fold_carry[N][1];
    int32_t c2 = m_tri_fold_carry[N][2];
    int32_t c3 = 0;
    int32_t c4 = 0;
    tri_fold_corner<N>(q_a, freq_sub, c0, c1, c2, c3);
    tri_fold_corner<N>(q,   freq_sub, c1, c2, c3, c4);
    const int16_t* slave_table = m_wave_table[N + 8];
    y_a = get_wave_level(slave_table, static_cast<uint32_t>((static_cast<int64_t>(tri_a) * m_tri_fold_g[N]) >> 12)) + c0;  // g * x / 4 of a period
    y_b = get_wave_level(slave_table, static_cast<uint32_t>((static_cast<int64_t>(tri_b) * m_tri_fold_g[N]) >> 12)) + c1;
    m_tri_fold_carry[N][0] = c2;
    m_tri_fold_carry[N][1] = c3;
    m_tri_fold_carry[N][2] = c4;
  }

  // Osc 1 Tri: the gain g of the triangle fold by the Shape, 1 (0) to 9 (128), 1 / 16 a value, so that
  // every integer is at a value (at an odd one, the folded wave is the Triangle Wave of g times the pitch), capped so
  // that g times the frequency stays within 18 kHz, 3 / 8 of the sampling rate (where the band of the folded wave is, about; below the
  // pass band of the half-band filter, and within a quarter of the rate of the sub-samples, where the corrections hold):
  // the mipmap of the slave (the Note Number of Osc 1 plus 12 log2(g), rounded up by a table of 16), 2^31 / the frequency
  // of a sub-sample for the time of a peak (2 32-bit divisions a voice; the cap is 12 times 2^31 / the frequency in Q12,
  // as 18 kHz is 3 / 8 of the sampling rate), the jumps at a peak: of the slope, 2 * T'(g / 4) * v (per sub-sample),
  // and of the 3rd derivative, 2 * T'''(g / 4) * v^3 (per sub-sample^3), v = g * frequency / 2 (the periods of the slave a
  // sub-sample), T' and T''' those of the slave there, by its table (over 1 / 256 of a period on each side, and the 3rd
  // difference by 1 / 16 of a period), and the phase ahead of Osc 1 by the delay of the filter (3.5 samples)
  // (not with RESTRICT_SQR_WT, where the folded one is not used)
  template <uint8_t N, boolean RESTRICT_SQR_WT = false>
  INLINE void update_tri_fold() {
    if ((RESTRICT_SQR_WT == true) || (m_waveform[0] != WAVEFORM_TRIANGLE)) {
      return;
    }

    static const uint8_t semitones_table[16] = { 0, 2, 3, 3, 4, 5, 6, 7, 8, 8, 9, 10, 10, 11, 11, 12 };

    uint32_t freq = maximum(m_freq[N], 2u);
    uint32_t inv_freq = 0x80000000u / freq;
    uint32_t freq_sub = freq >> 1;
    uint32_t inv_freq_sub = 0x80000000u / freq_sub;
    int32_t shape = maximum(m_osc1_shape_current[N] - (128 << 8), 0);  // 0 to 128 << 8
    int32_t g = (1 << 12) + shape;  // Q12, 1 to 9 (the Shape in Q8 is 1 / 16 of g in Q12)
    g = maximum(minimum(g, static_cast<int32_t>(minimum(inv_freq, 0x07FFFFFFu) * 12)), (1 << 12));

    int32_t e = 31 - __builtin_clz(static_cast<uint32_t>(g));  // 12 to 15
    int32_t semitones = (12 * (e - 12)) + semitones_table[(g >> (e - 4)) & 0x0F];
    const int16_t* slave_table = get_wave_table(WAVEFORM_TRIANGLE, minimum(m_osc1_coarse[N] + semitones, static_cast<int32_t>(NOTE_NUMBER_MAX)));

    uint32_t peak_phase = static_cast<uint32_t>(g) << 10;  // g / 4 of a period
    int32_t tdiff = get_wave_level(slave_table, peak_phase + (1 << 16)) - get_wave_level(slave_table, peak_phase - (1 << 16));
    int32_t gf = (g * static_cast<int32_t>(freq_sub >> 8)) >> 12;  // v * 2^16, 0.1875 * 2^16 at most (the cap)

    int32_t tdiff3 = get_wave_level(slave_table, peak_phase + (2 << 20)) - (2 * get_wave_level(slave_table, peak_phase + (1 << 20)))
                   + (2 * get_wave_level(slave_table, peak_phase - (1 << 20))) - get_wave_level(slave_table, peak_phase - (2 << 20));
    int64_t a = gf << 4;  // v * 16 (the steps of the 3rd difference a sub-sample), Q16
    int64_t cube = (((a * a) >> 16) * a) >> 16;

    m_wave_table[N + 8]   = slave_table;
    m_tri_fold_g[N]        = g;
    m_tri_fold_k[N]        = (tdiff * gf) >> 8;
    m_tri_fold_k3[N]       = static_cast<int32_t>((tdiff3 * cube) >> 16);
    m_tri_fold_inv_freq[N] = inv_freq_sub;
    m_tri_fold_ahead[N]    = (freq * 7) >> 1;
  }

  // The offsets of the 16 waves of Sqr and WT for their Shape (and Morph), not computed with
  // RESTRICT_SQR_WT, where they are not used (they are the most of the low-rate update of a voice)
  template <uint8_t N, boolean RESTRICT_SQR_WT = false>
  INLINE void update_osc1_shape_effective() {
    m_osc1_shape_current[N] = clamp((m_osc1_shape_base_current >> 8) + m_osc1_shape_lfo_target[N] + m_osc1_shape_eg_target[N], (0 << 8), (256 << 8));

if constexpr (RESTRICT_SQR_WT == false) {
    uint32_t shape = maximum(m_osc1_shape_current[N] - (128 << 8), 0);
    if (m_waveform[0] == WAVEFORM_SQUARE) {
      const uint16_t (* sqr_shape_table)[OSC_WAVE_SHAPE_TABLE_LEN_X][OSC_WAVE_SHAPE_TABLE_LEN_Y] = &g_osc_sqr_shape_table;
      for (uint8_t i = 0; i < 16; ++i) {
        m_osc1_sqr_shape_offset[N][i] = get_osc_wave_shape_data(sqr_shape_table, shape, i);
      }
    } else if (m_waveform[0] == WAVEFORM_1_WAVE_TABLE) {
      const uint16_t (* wt_shape_table)[OSC_WAVE_SHAPE_TABLE_LEN_X][OSC_WAVE_SHAPE_TABLE_LEN_Y] = get_wave_shape_table(m_osc1_morph_current[N]);
      for (uint8_t i = 0; i < 16; ++i) {
        m_osc1_wt_shape_offset[N][i] = get_osc_wave_shape_data(wt_shape_table, shape, i);
      }
    }
}
  }

  INLINE void update_pitch_bend() {
    m_pitch_bend_normalized = (((m_pitch_bend + 1) >> 1) * m_pitch_bend_range) << 4;
  }
};
