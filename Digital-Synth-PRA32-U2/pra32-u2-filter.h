#pragma once

// refs https://www.discodsp.net/VAFilterDesign_2.1.2.pdf (The Art of VA Filter Design, by Vadim Zavalishin)
// refs https://www.kvraudio.com/forum/viewtopic.php?t=349859 (Cheap non-linear zero-delay filters, by mystran)
// refs https://webaudio.github.io/Audio-EQ-Cookbook/Audio-EQ-Cookbook.txt (Audio EQ Cookbook, by Robert Bristow-Johnson)
// refs https://jatinchowdhury18.medium.com/complex-nonlinearities-episode-4-nonlinear-biquad-filters-ae6b3f23cb0e (by Jatin Chowdhury)
// refs https://www.willpirkle.com/fx-book/project-gallery/ (by Will Pirkle)
// refs https://www.willpirkle.com/synthlabdm/ (by Will Pirkle)

#include "pra32-u2-common.h"
#include <cstdint>
#include "pra32-u2-filter-table.h"

static const uint8_t FILTER_CALC_SCALING_BITS = 3;
static const int32_t FILTER_ONE               = (1 << 23) << FILTER_CALC_SCALING_BITS;

static const uint8_t SOFT_CLIP_CEILING_BITS       = 3;  // Ceiling = 8.0 (4.0 before v3.25.0)
static const uint8_t LOW_PASS_STATE_CEILING_BITS  = 4;  // Ceiling = 16.0

// g in Q29 in process() (Q26 in the tables, at most 3.65 there, i.e. below 4.0), so that the product by g is the high word
// times 8 (see multiply_high())
static const int8_t FILTER_G_Q29_FRACTION_BITS = 29;

// The step of the leak of the low pass integrator: 4 * g (see LOW_PASS_LEAK_STEP_SHIFT), in proportion to the cutoff as what the integrator takes in
// (g * band_pass), so that the saturation does not change with the cutoff; at most LOW_PASS_LEAK_STEP_MAX (0.5, as
// the band pass at 48 kHz), and faded down to LOW_PASS_LEAK_TOP_WEIGHT by the weight of the self-oscillation at a high cutoff (from f_s / 6 to
// f_s / 4.8), where its 3rd harmonic would fold back (see update_coefs())
static const int32_t LOW_PASS_LEAK_STEP_MAX = 1 << (FILTER_G_FRACTION_BITS - 1);

// The step of the leak of the low pass is 4 * g (up to LOW_PASS_LEAK_STEP_MAX), so that the Drive takes effect from
// about 24 (as from about 48 with g: the same as a ceiling of 4.0 for small levels, while the kappa that makes up for
// it stays right, as it follows the step)
static const uint8_t LOW_PASS_LEAK_STEP_SHIFT = 2;

// The weight of the leak of the low pass that is left at the top of the cutoff, from f_s / 4.8 up (Q30; 0 before v3.27.0):
// the fade by the weight of the self-oscillation goes down to 1/4, not to 0, so that the Drive adds a little there too
// (the 3rd harmonic about 12 dB lower than below the fade), with the aliasing below 5 kHz kept at -57 dB or lower
// (1/2 would be -54 dB at Cutoff 120, Resonance 120, and Drive 120)
static const int32_t LOW_PASS_LEAK_TOP_WEIGHT = 1 << (FILTER_TABLE_FRACTION_BITS - 2);

// The bias of the leak of the low pass at most (see low_pass_leak()): 0.5 (2.0 in v3.25.0)
static const int32_t LOW_PASS_BIAS_MAX = FILTER_ONE >> 1;

// The bias of the leak of the band pass at most (see update_drive_gain())
static const int32_t BAND_PASS_BIAS_MAX = FILTER_ONE >> 1;

// Clamp to -(2^CEILING_BITS) .. +(2^CEILING_BITS); a single instruction on the RP2350
template <uint8_t CEILING_BITS>
static INLINE int32_t saturate_to_ceiling(int32_t value) {
  static_assert(24 + FILTER_CALC_SCALING_BITS + CEILING_BITS <= 32, "the ceiling must fit in 32 bits");
#if defined(__ARM_FEATURE_SAT)
  int32_t result;
  __asm ("ssat %0, %1, %2" : "=r" (result)
         : "I" (24 + FILTER_CALC_SCALING_BITS + CEILING_BITS), "r" (value));
  return result;
#else
  return clamp(value, -(FILTER_ONE << CEILING_BITS), (FILTER_ONE << CEILING_BITS) - 1);
#endif
}

#if defined(PRA32_U2_DISABLE_FILTER_DRIVE)
// The Lite versions: the plain add, subtract, and cast, for the load; without the Drive (x 1, the input held within +-0.8)
// the sums in the loop stay well within the headroom of 32, so they never wrap around, and the sound is the same
static INLINE int32_t saturate_to_int32(int64_t value) {
  return static_cast<int32_t>(value);
}

static INLINE int32_t add_saturated(int32_t value_0, int32_t value_1) {
  return value_0 + value_1;
}

static INLINE int32_t subtract_saturated(int32_t value_0, int32_t value_1) {
  return value_0 - value_1;
}
#else
// A 64-bit value taken back to 32 bits, held at the ends: the low word as it is if the high word is its sign, or else
// the end of the sign of the high word (a compare and a select, inline; std::clamp() of int64_t is a call on the RP2350)
static INLINE int32_t saturate_to_int32(int64_t value) {
  int32_t low  = static_cast<int32_t>(value);
  int32_t high = static_cast<int32_t>(value >> 32);
  return (high == (low >> 31)) ? low : (INT32_MAX ^ (high >> 31));
}

// Saturating add and subtract: a single instruction each on the RP2350 (qadd and qsub, as an add), so that a sum in the loop
// that goes past the headroom of 32 (at a high Drive, a high Resonance, and a loud input, e.g. Noise) is held at the end
// of it, instead of wrapping around to the other end (a click or a burst of noise, before v3.26.0)
static INLINE int32_t add_saturated(int32_t value_0, int32_t value_1) {
#if defined(__ARM_FEATURE_DSP)
  int32_t result;
  __asm ("qadd %0, %1, %2" : "=r" (result) : "r" (value_0), "r" (value_1));
  return result;
#else
  return saturate_to_int32(static_cast<int64_t>(value_0) + value_1);
#endif
}

static INLINE int32_t subtract_saturated(int32_t value_0, int32_t value_1) {
#if defined(__ARM_FEATURE_DSP)
  int32_t result;
  __asm ("qsub %0, %1, %2" : "=r" (result) : "r" (value_0), "r" (value_1));
  return result;
#else
  return saturate_to_int32(static_cast<int64_t>(value_0) - value_1);
#endif
}
#endif  // defined(PRA32_U2_DISABLE_FILTER_DRIVE)

// The products of the Filter as the high word (x * y / 2^32), a single instruction each on the RP2350 (smmul, smmulr,
// smmlar, smmlsr), with the operands scaled so that the shift is 32: a shift other than 32 takes 2 more instructions
// (the high word and the low word put together), and a sum of two takes 2 more (the subtract with carry, and the
// saturation of the 64-bit value). The same results on the other hosts (e.g. PRA32-U2 Web)

// multiply_high(): x * y / 2^32, rounded down (see pra32-u2-common.h)

// x * y / 2^32, rounded to the nearest
static INLINE int32_t multiply_high_rounded(int32_t x, int32_t y) {
#if defined(__ARM_FEATURE_DSP)
  int32_t result;
  __asm ("smmulr %0, %1, %2" : "=r" (result) : "r" (x), "r" (y));
  return result;
#else
  return static_cast<int32_t>(((static_cast<int64_t>(x) * y) + 0x80000000LL) >> 32);
#endif
}

// a + x * y / 2^32, rounded to the nearest (the sum must fit in 32 bits)
static INLINE int32_t multiply_accumulate_high_rounded(int32_t a, int32_t x, int32_t y) {
#if defined(__ARM_FEATURE_DSP)
  int32_t result;
  __asm ("smmlar %0, %1, %2, %3" : "=r" (result) : "r" (x), "r" (y), "r" (a));
  return result;
#else
  return a + static_cast<int32_t>(((static_cast<int64_t>(x) * y) + 0x80000000LL) >> 32);
#endif
}

// a - x * y / 2^32, rounded to the nearest (the difference must fit in 32 bits)
static INLINE int32_t multiply_subtract_high_rounded(int32_t a, int32_t x, int32_t y) {
#if defined(__ARM_FEATURE_DSP)
  int32_t result;
  __asm ("smmlsr %0, %1, %2, %3" : "=r" (result) : "r" (x), "r" (y), "r" (a));
  return result;
#else
  return static_cast<int32_t>(((static_cast<int64_t>(a) * (INT64_C(1) << 32)) - (static_cast<int64_t>(x) * y) + 0x80000000LL) >> 32);
#endif
}

// value * 4, held at the ends of int32_t (2 saturating adds on the RP2350); for the high word of a product in Q30
// taken back to the scale of its operand. The Lite versions: the plain shift (see saturate_to_int32())
static INLINE int32_t multiply_by_4_saturated(int32_t value) {
#if defined(PRA32_U2_DISABLE_FILTER_DRIVE)
  return value << 2;
#else
  int32_t doubled = add_saturated(value, value);
  return add_saturated(doubled, doubled);
#endif  // defined(PRA32_U2_DISABLE_FILTER_DRIVE)
}

// 1 / 3 in Q32, rounded up: multiply_high(x, ONE_THIRD_Q32) is x / 3 rounded down, exactly, for 0 <= x < 2^31
static const int32_t ONE_THIRD_Q32 = 0x55555556;

// Shift of the product c * c to c^2 / 64 in Q30, where c is in FILTER_ONE units
static const uint8_t SOFT_CLIP_SQUARED_SHIFT = ((23 + FILTER_CALC_SCALING_BITS) * 2) - FILTER_TABLE_FRACTION_BITS
                                             + (2 * SOFT_CLIP_CEILING_BITS);

#if defined(PRA32_U2_DISABLE_FILTER_DRIVE)
// Clamp to +-1.0 (1 << 23) of the output (the Lite versions, see PRA32_U2_Filter::process()); a single instruction
// on the RP2350
static INLINE int32_t saturate_output(int32_t value) {
#if defined(__ARM_FEATURE_SAT)
  int32_t result;
  __asm ("ssat %0, %1, %2" : "=r" (result) : "I" (24), "r" (value));
  return result;
#else
  return clamp(value, -(1 << 23), (1 << 23) - 1);
#endif
}
#endif  // defined(PRA32_U2_DISABLE_FILTER_DRIVE)

// Cubic soft clipping with the ceiling at 8.0, written as a gain applied by a
// single multiplication (not the "gain prediction" of the KVR thread, which
// puts a predicted gain into the zero-delay feedback equation)
//   soft_clip(x) = gain(x) * c,  c = clamp(x, -8, +8),  gain(x) = 1 - c^2 / 192
static INLINE int32_t soft_clip(int32_t value) {
  // Note: Without anti-aliasing (oversampling)

  // c * 4 (within +-2^31: c is within +-2^29), so that each product below is the high word (see multiply_high()),
  // the same as the shifts by SOFT_CLIP_SQUARED_SHIFT and FILTER_TABLE_FRACTION_BITS, and the division by 3 a product
  // too (a division is 2-11 cycles on the RP2350): the results are exactly the same as with the shifts and the division
  static_assert(SOFT_CLIP_SQUARED_SHIFT == 28 && FILTER_TABLE_FRACTION_BITS == 30, "c * 4 for the high words");
  int32_t clamped_x4 = saturate_to_ceiling<SOFT_CLIP_CEILING_BITS>(value) << 2;
  // c^2 / 64 in Q30, at most 1.0
  int32_t squared = multiply_high(clamped_x4, clamped_x4);
  int32_t gain = (1 << FILTER_TABLE_FRACTION_BITS) - multiply_high(squared, ONE_THIRD_Q32);

  return multiply_high(clamped_x4, gain);
}

// Asymmetric soft clipping by a DC bias B: the clipper is shifted by B, its
// output at no signal is subtracted, so that it still passes 0 through 0, and
// its small-signal gain 1 - B^2 / 64 is made up for, so that the resonance and
// the self-oscillation are kept (without it, B = 1/4 weakens and B = 1/2 stops
// the self-oscillation)
//   soft_clip_biased(x) = (soft_clip(x + B) - soft_clip(B)) / (1 - B^2 / 64)
// The 2nd order term adds even harmonics as the band pass state is driven,
// i.e. at a high Resonance or near the cutoff, and also a DC that follows the
// level, which the DC blocker on the output removes
// The ceiling 8.0 and B = 1/4 (4.0 and 1/8 before v3.25.0): the clipper twice as wide, its shape the same,
// so that the band pass state goes twice as high before the leak holds it down (the resonance of a loud
// input, e.g. a bass, stands out more), and the self-oscillation, the same k, is twice as high in the loop,
// with the same pitch and tone (taken back down on the output, see pra32-u2-generate-filter-table.rb)
static const int32_t SOFT_CLIP_BIAS = FILTER_ONE >> 2;  // B = 1/4

// B^2 / 64 in Q30, as in soft_clip()
static const int32_t SOFT_CLIP_BIAS_SQUARED = (static_cast<int64_t>(SOFT_CLIP_BIAS) * SOFT_CLIP_BIAS) >> SOFT_CLIP_SQUARED_SHIFT;

// soft_clip(B), with the same rounding as soft_clip()
static const int32_t SOFT_CLIP_BIAS_OUTPUT =
  (static_cast<int64_t>(SOFT_CLIP_BIAS) * ((1 << FILTER_TABLE_FRACTION_BITS) - (SOFT_CLIP_BIAS_SQUARED / 3)))
  >> FILTER_TABLE_FRACTION_BITS;

// 1 / (1 - B^2 / 64), Q30
static const int32_t SOFT_CLIP_BIAS_GAIN_COMP =
  (1LL << (FILTER_TABLE_FRACTION_BITS * 2)) / ((1 << FILTER_TABLE_FRACTION_BITS) - SOFT_CLIP_BIAS_SQUARED);

static INLINE int32_t soft_clip_biased(int32_t value) {
  // (within +-2^29, so that times 4 it fits, and the high word is exactly the shift by FILTER_TABLE_FRACTION_BITS)
  return multiply_high((soft_clip(add_saturated(value, SOFT_CLIP_BIAS)) - SOFT_CLIP_BIAS_OUTPUT) << 2, SOFT_CLIP_BIAS_GAIN_COMP);
}

// The leak of the band pass integrator (see PRA32_U2_Filter::process()):
//   leak(y) = y - soft_clip_biased(y)
// 0 with the slope 0 at y = 0, so that the leak is nothing at small levels;
// its slope leak'(y) = 1 - (1 - c^2 / 64) / (1 - B^2 / 64), c being the
// clamped y + B, grows to 1 at the ceiling and stays there
static INLINE int32_t band_pass_leak(int32_t value) {
  return value - soft_clip_biased(value);
}

// The leak of the low pass integrator (see PRA32_U2_Filter::process()), with a bias by the Filter Drive: 0 at the
// Drive 0 (symmetric: only odd harmonics, mostly the 3rd, and next to nothing), growing with the level that the
// Drive brings into the loop (see update_drive_gain()), so that a higher Drive adds the even harmonics too (the DC
// that comes with it is removed by the DC blocker on the output); bias_output is soft_clip(bias), and
// bias_gain_comp is 1 / (1 - bias^2 / 64), so that the small-signal gain stays about 1
//   leak(y) = y - (soft_clip(y + bias) - soft_clip(bias)) / (1 - bias^2 / 64)
static INLINE int32_t low_pass_leak(int32_t value, int32_t bias, int32_t bias_output, int32_t bias_gain_comp) {
  // soft_clip() is within +-5.4 and bias_output within 0 .. 0.5, so that their difference times 4 fits in 32 bits, and
  // the high word is exactly the shift by FILTER_TABLE_FRACTION_BITS
  return value - multiply_high((soft_clip(add_saturated(value, bias)) - bias_output) << 2, bias_gain_comp);
}

// The band pass integrator leaks at LEAK_RATE * leak(y) on top of what it
// integrates, y being the band pass. In continuous time,
//   dy/dt = w_c * high_pass - LEAK_RATE * (y - soft_clip_biased(y))
// an integrator with a soft limiter across its capacitor: nothing at small
// levels, more and more as y bends into the cubic, which is what holds the
// resonance down while the pass band passes nearly clean. The rate is the one
// the Filter used to have implicitly, when it soft-clipped the band pass state
// once a sample at 48 kHz, so the sound at 48 kHz is kept; fixed in time
// rather than per sample, it no longer changes with the sampling rate.
// FILTER_LEAK_STEP is LEAK_RATE * T / 2 for the trapezoidal rule, as g is
// w_c * T / 2 (prewarped): 0.5 at 48 kHz (Q30)
static const int64_t FILTER_LEAK_RATE = 48000;
static_assert(SAMPLING_RATE >= 24000, "the leak's step must be at most 1.0 (Q30)");
static const int32_t FILTER_LEAK_STEP = (FILTER_LEAK_RATE << (FILTER_TABLE_FRACTION_BITS - 1)) / SAMPLING_RATE;

// 1 / h in Q16 (2.0 at 48 kHz), for the kappa that makes up for the leak of the low pass (see update_coefs())
static const int32_t LOW_PASS_LEAK_OVER_H_Q16 = static_cast<int32_t>((1LL << (16 + FILTER_TABLE_FRACTION_BITS)) / FILTER_LEAK_STEP);

// Linear interpolation between the coefficients of two adjacent controller
// values; controller_value_q16 is the controller value scaled by 65536, and is
// expected to be clamped to 0 .. CONTROLLER_VALUE_Q16_MAX
static INLINE int32_t interpolate_filter_table(const int32_t* filter_table, int32_t controller_value_q16) {
  uint32_t index = static_cast<uint32_t>(controller_value_q16) >> 16;
  int32_t  fraction = controller_value_q16 & 0xFFFF;
  int32_t  value_0 = filter_table[index + 0];
  int32_t  value_1 = filter_table[index + 1];

  return value_0 + multiply_shift_right(value_1 - value_0, fraction, 16);
}

class PRA32_U2_Filter {
  static const int32_t CONTROLLER_VALUE_Q16_MAX = static_cast<int32_t>(FILTER_TABLE_LENGTH - 2) << 16;

  // The Osc drift r is applied as the frequency ratio e^r, i.e. 12 / ln 2
  // semitones per unit of r; 1 controller value is 1 semitone, so multiplying
  // r by (12 / ln 2) << 16 gives the same amount of drift for the cutoff, in
  // Q16 controller values
  static const int32_t DRIFT_SCALE = 1134582;

  // The self-oscillation starts at the Resonance 122 and reaches its full
  // level at 127; below -0.2, a large negative k (at a low cutoff) pulls the
  // pitch down
  static const int32_t SELF_OSC_START_Q16    = 122 << 16;
  static const int32_t SELF_OSC_RANGE_Q16    = 5 << 16;
  static const int32_t SELF_OSC_K_FLOOR_Q26  = (1 << FILTER_G_FRACTION_BITS) / 5;  // 0.2

  // A state of exactly 0 does not oscillate, and a tiny oscillation can stall
  // in the rounding of the integrators; a tiny noise added to the band pass
  // state lets it start and grow (about -115 dB when not oscillating)
  static const uint8_t SELF_OSC_NOISE_SHIFT = 18;

  // The DC blocker on the output, for the DC from soft_clip_biased(), is a one pole
  // high pass at about f_s / (2 * pi * 2^10), i.e. 7.5 Hz at 48 kHz
  static const uint8_t DC_BLOCKER_SHIFT = 10;

  // Filter Drive: the input is multiplied by 2^(v / 24) (1.0 at 0, 4.0 at 48, 32.0 at
  // 120, held there to 127 since v3.25.0: 6 dB every 24 values), which drives the loop and its leaks harder, and what
  // leaves the loop is divided by the same ahead of the output clip, so that
  // the level stays and the Drive changes the tone alone: in effect the leak's
  // ceiling comes down by the Drive, and the output clip stays where it is.
  // The self-oscillation, set inside the loop, comes out lower by the Drive
  // too (0.5 at the Presets' Drive 0). The gain and its reciprocal
  // are computed from the smoothed value at the low rate by m_filter[0], a
  // division each time whatever the value, so the load is constant
  static const int32_t DRIVE_UNITY_Q16 = 1 << 16;

  // For the products of process() as the high words (see multiply_high()): the gains of the Filter Mode in Q30
  // (from Q16), and the output gain in Q29 (from Q16, with the FILTER_CALC_SCALING_BITS taken off: at most 1.0)
  static const uint8_t MODE_GAIN_Q30_SHIFT = 30 - 16;
  static const uint8_t OUTPUT_GAIN_Q29_SHIFT = 32 - 16 - FILTER_CALC_SCALING_BITS;
  static const int32_t FILTER_DRIVE_MAX_Q16 = 120 << 16;  // Filter Drive up to 120 (x 32), as 120 from 121 to 127

  int32_t m_g;                        // g = tan(pi * f_0 / f_s), Q29 (Q26 in the tables; at most 3.65)
  int32_t m_one_over_a_0;              // 1 / a_0, Q30, where a_0 = 1 + g * (g + k)
  int32_t m_g_plus_k_over_a_0;         // (g + k) / a_0, Q30
  int32_t m_g_slope;                   // Per-sample steps of the coefficients toward the last computed ones
  int32_t m_one_over_a_0_slope;
  int32_t m_g_plus_k_over_a_0_slope;
  int32_t m_low_pass_leak_step;        // The step of the leak of the low pass integrator, Q31 (see LOW_PASS_LEAK_STEP_MAX)
  int32_t m_g_last;                    // The coefficients computed at the last update
  int32_t m_one_over_a_0_last;
  int32_t m_g_plus_k_over_a_0_last;
  int32_t m_s_1;                       // State of the band pass integrator
  int32_t m_s_2;                       // State of the low pass integrator
  int32_t m_dc_blocker;                // DC of the output
  uint8_t m_resonance_target;
  int32_t m_resonance_stage_1;
  int32_t m_resonance_current;
  int32_t m_cutoff_current;
  int32_t m_cutoff_target;
  int16_t m_cutoff_eg_amt_target[2];
  int32_t m_cutoff_eg_amt_stage_1[2];
  int32_t m_cutoff_eg_amt_current[2];   // Q16
  int16_t m_cutoff_lfo_amt[2];
  int32_t m_cutoff_lfo_amt_stage_1[2];
  int32_t m_cutoff_lfo_amt_current[2];  // Q16
  int16_t m_resonance_eg_amt;
  int32_t m_resonance_eg_amt_stage_1;
  int32_t m_resonance_eg_amt_current;   // Q16
  int16_t m_resonance_lfo_amt;
  int32_t m_resonance_lfo_amt_stage_1;
  int32_t m_resonance_lfo_amt_current;  // Q16
  int16_t m_cutoff_pitch_amt;
  int32_t m_mode_lp_gain;              // Filter Mode: the gains of the low pass, the high pass, and the band pass (Q30),
  int32_t m_mode_hp_gain;              // the smoothed ones of m_filter[0] (Q16, see update_smoothing())
  int32_t m_mode_bp_gain;
  int32_t m_mode_lp_target;            // Their targets, by the Filter Mode
  int32_t m_mode_hp_target;
  int32_t m_mode_bp_target;
  int32_t m_mode_lp_stage_1;           // Smooth state variables (of m_filter[0])
  int32_t m_mode_hp_stage_1;
  int32_t m_mode_bp_stage_1;
  int32_t m_mode_lp_current;
  int32_t m_mode_hp_current;
  int32_t m_mode_bp_current;
  int16_t m_cutoff_breath_amt;
  int16_t m_breath_controller;
  int16_t m_breath_controller_current;
  int32_t m_cutoff_breath_amt_stage_1;
  int32_t m_cutoff_breath_amt_current; // Q16
  int32_t m_cutoff_target_stage_1;
  int32_t m_cutoff_target_current;     // Smooth state variable for the Cutoff
  int32_t m_cutoff_base_current;       // The smoothed Cutoff with the Breath modulation
  uint16_t m_cutoff_drift;
  int32_t m_cutoff_drift_noise;
  uint8_t m_drive_target;
  int32_t m_drive_stage_1;
  int32_t m_drive_current;             // Q16 controller value, smoothed
  int32_t m_drive_gain;                // Q16, 2^(Drive / 24)
  int32_t m_drive_comp;                // Q16, 1 / m_drive_gain, at most 1.0
  int32_t m_low_pass_bias;             // The bias of the leak of the low pass by the Drive (see low_pass_leak()), FILTER_ONE units
  int32_t m_low_pass_bias_output;      // soft_clip(m_low_pass_bias)
  int32_t m_low_pass_bias_gain_comp;   // 1 + m_low_pass_bias^2 / 64, Q30
  int32_t m_band_pass_bias;            // The bias of the leak of the band pass: SOFT_CLIP_BIAS, and more by the Drive
  int32_t m_band_pass_bias_output;
  int32_t m_band_pass_bias_gain_comp;
  int32_t m_output_gain;               // Q29 (2^-3 for FILTER_CALC_SCALING_BITS), m_drive_comp times the output level by the Resonance

public:
  PRA32_U2_Filter()
  : m_g()
  , m_one_over_a_0()
  , m_g_plus_k_over_a_0()
  , m_g_slope()
  , m_one_over_a_0_slope()
  , m_g_plus_k_over_a_0_slope()
  , m_low_pass_leak_step()
  , m_g_last()
  , m_one_over_a_0_last()
  , m_g_plus_k_over_a_0_last()
  , m_s_1()
  , m_s_2()
  , m_dc_blocker()
  , m_resonance_target()
  , m_resonance_stage_1()
  , m_resonance_current()
  , m_cutoff_current()
  , m_cutoff_target()
  , m_cutoff_eg_amt_target()
  , m_cutoff_eg_amt_stage_1()
  , m_cutoff_eg_amt_current()
  , m_cutoff_lfo_amt()
  , m_cutoff_lfo_amt_stage_1()
  , m_cutoff_lfo_amt_current()
  , m_resonance_eg_amt()
  , m_resonance_eg_amt_stage_1()
  , m_resonance_eg_amt_current()
  , m_resonance_lfo_amt()
  , m_resonance_lfo_amt_stage_1()
  , m_resonance_lfo_amt_current()
  , m_cutoff_pitch_amt()
  , m_mode_lp_gain(1 << 30)
  , m_mode_hp_gain()
  , m_mode_bp_gain()
  , m_mode_lp_target(1 << 16)
  , m_mode_hp_target()
  , m_mode_bp_target()
  , m_mode_lp_stage_1(1 << 16)
  , m_mode_hp_stage_1()
  , m_mode_bp_stage_1()
  , m_mode_lp_current(1 << 16)
  , m_mode_hp_current()
  , m_mode_bp_current()
  , m_cutoff_breath_amt()
  , m_breath_controller()
  , m_breath_controller_current()
  , m_cutoff_breath_amt_stage_1()
  , m_cutoff_breath_amt_current()
  , m_cutoff_target_stage_1()
  , m_cutoff_target_current()
  , m_cutoff_base_current()
  , m_cutoff_drift()
  , m_cutoff_drift_noise()
  , m_drive_target()
  , m_drive_stage_1()
  , m_drive_current()
  , m_drive_gain(DRIVE_UNITY_Q16)
  , m_drive_comp(DRIVE_UNITY_Q16)
  , m_low_pass_bias()
  , m_low_pass_bias_output()
  , m_low_pass_bias_gain_comp(1 << FILTER_TABLE_FRACTION_BITS)
  , m_band_pass_bias(SOFT_CLIP_BIAS)
  , m_band_pass_bias_output(SOFT_CLIP_BIAS_OUTPUT)
  , m_band_pass_bias_gain_comp(SOFT_CLIP_BIAS_GAIN_COMP)
  , m_output_gain(DRIVE_UNITY_Q16 << OUTPUT_GAIN_Q29_SHIFT)
  {
    set_cutoff(127);
    set_resonance(0);
    set_drive(0);
    set_cutoff_eg_amt(0, 64);
    set_cutoff_eg_amt(1, 64);
    set_cutoff_lfo_amt(0, 64);
    set_cutoff_lfo_amt(1, 64);
    set_cutoff_pitch_amt(0);

    // Bootstrap initial smooth states to prevent sudden filter sweeps on power-up
    m_cutoff_target_stage_1 = m_cutoff_target_current = m_cutoff_target;
    m_cutoff_breath_amt_stage_1 = m_cutoff_breath_amt_current = 0;
    m_cutoff_base_current = m_cutoff_target_current;
    m_cutoff_eg_amt_stage_1[0] = m_cutoff_eg_amt_current[0] = static_cast<int32_t>(m_cutoff_eg_amt_target[0]) << 16;
    m_cutoff_eg_amt_stage_1[1] = m_cutoff_eg_amt_current[1] = static_cast<int32_t>(m_cutoff_eg_amt_target[1]) << 16;
    m_cutoff_lfo_amt_stage_1[0] = m_cutoff_lfo_amt_current[0] = 0;
    m_cutoff_lfo_amt_stage_1[1] = m_cutoff_lfo_amt_current[1] = 0;
    m_cutoff_current = m_cutoff_base_current;
    m_resonance_stage_1 = m_resonance_current = static_cast<int32_t>(m_resonance_target) << 16;
    m_drive_stage_1 = m_drive_current = static_cast<int32_t>(m_drive_target) << 16;
    jump_mode_gains();

    update_coefs(0, 0, 60 << 16, *this);
    m_g                 = m_g_last;
    m_one_over_a_0      = m_one_over_a_0_last;
    m_g_plus_k_over_a_0 = m_g_plus_k_over_a_0_last;
    m_g_slope                 = 0;
    m_one_over_a_0_slope      = 0;
    m_g_plus_k_over_a_0_slope = 0;
  }

  INLINE void set_cutoff(uint8_t controller_value) {
    m_cutoff_target = static_cast<int32_t>(controller_value) << 16;
  }

  INLINE void set_resonance(uint8_t controller_value) {
    m_resonance_target = controller_value;
  }

  INLINE void set_drive(uint8_t controller_value) {
#if defined(PRA32_U2_DISABLE_FILTER_DRIVE)
    static_cast<void>(controller_value);  // The Drive at 0 (x 1.0) always, without the leak of the low pass (see process())
#else
    m_drive_target = controller_value;
#endif  // defined(PRA32_U2_DISABLE_FILTER_DRIVE)
  }

  INLINE int8_t get_cutoff_mod_amt(uint8_t controller_value) {
    static int16_t cutoff_mod_amt_table[128] = {
      -120, -120, -120, -120, -120, -118, -116, -114,
      -112, -110, -108, -106, -104, -102, -100,  -98,
       -96,  -94,  -92,  -90,  -88,  -86,  -84,  -82,
       -80,  -78,  -76,  -74,  -72,  -70,  -68,  -66,
       -64,  -62,  -60,  -58,  -56,  -54,  -52,  -50,
       -48,  -46,  -44,  -42,  -40,  -38,  -36,  -34,
       -32,  -30,  -28,  -26,  -24,  -22,  -20,  -18,
       -16,  -14,  -12,  -10,   -8,   -6,   -4,   -2,
        +0,   +2,   +4,   +6,   +8,  +10,  +12,  +14,
       +16,  +18,  +20,  +22,  +24,  +26,  +28,  +30,
       +32,  +34,  +36,  +38,  +40,  +42,  +44,  +46,
       +48,  +50,  +52,  +54,  +56,  +58,  +60,  +62,
       +64,  +66,  +68,  +70,  +72,  +74,  +76,  +78,
       +80,  +82,  +84,  +86,  +88,  +90,  +92,  +94,
       +96,  +98, +100, +102, +104, +106, +108, +110,
      +112, +114, +116, +118, +120, +120, +120, +120,
    };

    return cutoff_mod_amt_table[controller_value];
  }

  INLINE void set_cutoff_eg_amt(uint8_t index, uint8_t controller_value) {
    m_cutoff_eg_amt_target[index] = get_cutoff_mod_amt(controller_value) << 1;
  }

  INLINE void set_cutoff_lfo_amt(uint8_t index, uint8_t controller_value) {
    m_cutoff_lfo_amt[index] = get_cutoff_mod_amt(controller_value) << 1;
  }

  // The Resonance by the EG and the LFO, as the Osc 1 Shape: -128 to +128 at the full EG (the whole range of
  // the Resonance), and -64 to +64 at the full LFO; controller value 1 maps to 0 like 0 does, so that the
  // reachable amounts stay a mirror image on the minus and the plus side
  INLINE void set_resonance_eg_amt(uint8_t controller_value) {
    m_resonance_eg_amt =
      (((controller_value == 1)   ? 0   :
       ((controller_value == 127) ? 128 : controller_value)) - 64);
  }

  INLINE void set_resonance_lfo_amt(uint8_t controller_value) {
    m_resonance_lfo_amt =
      -((((controller_value == 1)   ? 0   :
         ((controller_value == 127) ? 128 : controller_value)) - 64));
  }

  // Filter Key Track: -32 (0) to 0 (63-64) to +32 (127), 1/32 each (2 values a step, as Mixer Noise/Sub Osc):
  // -1.0 to +1.0 times the pitch (-100% to +100%)
  INLINE void set_cutoff_pitch_amt(uint8_t controller_value) {
    m_cutoff_pitch_amt = (static_cast<int32_t>(controller_value) - 63) >> 1;
  }

  // [LP-BR-HP-BP-LP]: 0 Low Pass, 32 Band Reject (Notch), 64 High Pass, 96 Band Pass, and 127 (taken as 128)
  // Low Pass again, in between crossfaded: LP to BR to HP by the high pass added to the low pass and then the low
  // pass taken away (the notch comes down from the top to the cutoff, and on down to none), as the Notch of a
  // multimode filter; HP to BP to LP by a crossfade of two, which are 90 degrees apart at every frequency, so
  // that no notch comes in between (the resonant peak stays as high, at the cutoff each is Q times). Toward 127,
  // the band pass, which falls above the cutoff too, leaves the low pass smoothly
  INLINE void set_filter_mode(uint8_t controller_value) {
    int32_t x = (controller_value >= 127) ? 128 : controller_value;
    int32_t lp = 0, hp = 0, bp = 0;  // In 32nds
    if (x <= 32) {
      lp = 32;      hp = x;
    } else if (x <= 64) {
      lp = 64 - x;  hp = 32;
    } else if (x <= 96) {
      hp = 96 - x;  bp = x - 64;
    } else {
      bp = 128 - x; lp = x - 96;
    }
    m_mode_lp_target = lp << 11;
    m_mode_hp_target = hp << 11;
    m_mode_bp_target = bp << 11;
  }

  INLINE void set_cutoff_breath_amt(uint8_t controller_value) {
    m_cutoff_breath_amt = get_cutoff_mod_amt(controller_value) << 1;
  }

  // The drift of the cutoff starts from a random value, as PRA32_U2_Osc::start_drift(), and goes on
  // through reset() (not back to 0), as that of the Osc
  INLINE void start_drift(int32_t drift_noise) {
    m_cutoff_drift_noise = drift_noise;
  }

  INLINE void set_breath_controller(uint8_t controller_value) {
    m_breath_controller = (controller_value * 16384) / 127;
  }

  // Same mapping as PRA32_U2_Osc::set_drift(), so that the cutoff drifts by
  // the same amount as the Osc pitch
  INLINE void set_drift(uint8_t controller_value) {
    m_cutoff_drift = ((controller_value + 1) >> 1) << 3;
  }

  INLINE void reset() {
    m_s_1 = 0;
    m_s_2 = 0;
    m_dc_blocker = 0;
    // The smoothing states jump to their targets while the sound is off, so
    // that the next note does not start with a slow filter sweep
    m_cutoff_target_stage_1 = m_cutoff_target_current = m_cutoff_target;
    m_cutoff_breath_amt_stage_1 = m_cutoff_breath_amt_current = static_cast<int32_t>(m_cutoff_breath_amt) << 16;
    m_breath_controller_current = m_breath_controller;
    update_cutoff_base_current();
    m_cutoff_eg_amt_stage_1[0] = m_cutoff_eg_amt_current[0] = static_cast<int32_t>(m_cutoff_eg_amt_target[0]) << 16;
    m_cutoff_eg_amt_stage_1[1] = m_cutoff_eg_amt_current[1] = static_cast<int32_t>(m_cutoff_eg_amt_target[1]) << 16;
    m_cutoff_lfo_amt_stage_1[0] = m_cutoff_lfo_amt_current[0] = static_cast<int32_t>(m_cutoff_lfo_amt[0]) << 16;
    m_cutoff_lfo_amt_stage_1[1] = m_cutoff_lfo_amt_current[1] = static_cast<int32_t>(m_cutoff_lfo_amt[1]) << 16;
    m_resonance_eg_amt_stage_1  = m_resonance_eg_amt_current  = static_cast<int32_t>(m_resonance_eg_amt)  << 16;
    m_resonance_lfo_amt_stage_1 = m_resonance_lfo_amt_current = static_cast<int32_t>(m_resonance_lfo_amt) << 16;
    jump_mode_gains();
  }

  // The gains of the Filter Mode at their targets (at the start, and while the sound is off)
  INLINE void jump_mode_gains() {
    m_mode_lp_stage_1 = m_mode_lp_current = m_mode_lp_target;
    m_mode_hp_stage_1 = m_mode_hp_current = m_mode_hp_target;
    m_mode_bp_stage_1 = m_mode_bp_current = m_mode_bp_target;
    m_mode_lp_gain = m_mode_lp_target << MODE_GAIN_Q30_SHIFT;
    m_mode_hp_gain = m_mode_hp_target << MODE_GAIN_Q30_SHIFT;
    m_mode_bp_gain = m_mode_bp_target << MODE_GAIN_Q30_SHIFT;
  }

  // The base cutoff, the Resonance, and the Amt parameters are the same for
  // all voices, so they are smoothed by one Filter (m_filter[0]) only, which
  // every Filter reads in process_at_low_rate().
  // These steps are emphasized at a high Resonance, so the smoothing is slower.
  // The Breath Controller itself is smoothed fast (see approach_exp_fast()),
  // so that the attack of the breath is not softened
  INLINE void update_smoothing() {
    approach_exp_slow(m_cutoff_target_stage_1, m_cutoff_target_current, m_cutoff_target);
    approach_exp_slow(m_cutoff_breath_amt_stage_1, m_cutoff_breath_amt_current, static_cast<int32_t>(m_cutoff_breath_amt) << 16);
    m_breath_controller_current = approach_exp_fast(m_breath_controller_current, m_breath_controller);
    update_cutoff_base_current();
    approach_exp_slow(m_resonance_stage_1, m_resonance_current, static_cast<int32_t>(m_resonance_target) << 16);
    approach_exp_slow(m_drive_stage_1, m_drive_current, static_cast<int32_t>(m_drive_target) << 16);
    update_drive_gain();
    // The gains of the Filter Mode, slow as a balance (they land on their targets exactly)
    approach_exp_slow(m_mode_lp_stage_1, m_mode_lp_current, m_mode_lp_target);
    approach_exp_slow(m_mode_hp_stage_1, m_mode_hp_current, m_mode_hp_target);
    approach_exp_slow(m_mode_bp_stage_1, m_mode_bp_current, m_mode_bp_target);
    for (int i = 0; i < 2; ++i) {
      approach_exp_slow(m_cutoff_eg_amt_stage_1[i],  m_cutoff_eg_amt_current[i],  static_cast<int32_t>(m_cutoff_eg_amt_target[i]) << 16);
      approach_exp_slow(m_cutoff_lfo_amt_stage_1[i], m_cutoff_lfo_amt_current[i], static_cast<int32_t>(m_cutoff_lfo_amt[i])       << 16);
    }
    approach_exp_slow(m_resonance_eg_amt_stage_1,  m_resonance_eg_amt_current,  static_cast<int32_t>(m_resonance_eg_amt)  << 16);
    approach_exp_slow(m_resonance_lfo_amt_stage_1, m_resonance_lfo_amt_current, static_cast<int32_t>(m_resonance_lfo_amt) << 16);
  }

  // The Drive's gain, 2^(v / 24) in Q16 interpolated from its table at the
  // smoothed v, and its reciprocal: the 32-bit division is a single
  // instruction, taken every time so that the load does not depend on the
  // value; + 1 lands exactly on 1.0 at a Drive of 0, and is a 1/65536 past it.
  // At the top, the input, held within +-0.8 (see process()), times 32 (see FILTER_DRIVE_MAX_Q16) is 25.6, within
  // the headroom of 32 of the loop
  INLINE void update_drive_gain() {
    // Up to 120 (x 32, +30 dB; 121-127 as 120, the gain held within the headroom of the loop)
    m_drive_gain = interpolate_filter_table(g_filter_drive_gain_table, minimum(m_drive_current, FILTER_DRIVE_MAX_Q16));
    uint32_t reciprocal = (0xFFFFFFFFu / static_cast<uint32_t>(m_drive_gain)) + 1;
    m_drive_comp = (reciprocal < static_cast<uint32_t>(DRIVE_UNITY_Q16)) ? static_cast<int32_t>(reciprocal) : DRIVE_UNITY_Q16;

    // The bias of the leak of the low pass, with the level that the Drive's gain brings into the loop: (gain - 1) / 64
    // (0 at the Drive 0, 0.05 at 48, 0.23 at 96, and 0.48 at 120; (gain - 1) / 16 in v3.25.0), so that the 2nd harmonic
    // stays about 6 dB below the 3rd (as much as the 3rd, or more, in v3.25.0), and 1 + x + x^2 for 1 / (1 - x)
    m_low_pass_bias = minimum(multiply_shift_right(m_drive_gain - DRIVE_UNITY_Q16, FILTER_ONE >> 6, 16), LOW_PASS_BIAS_MAX);
    m_low_pass_bias_output = soft_clip(m_low_pass_bias);
    int32_t bias_squared = multiply_shift_right(m_low_pass_bias, m_low_pass_bias, SOFT_CLIP_SQUARED_SHIFT);  // bias^2 / 64, Q30
    m_low_pass_bias_gain_comp = (1 << FILTER_TABLE_FRACTION_BITS) + bias_squared +
                                multiply_shift_right(bias_squared, bias_squared, FILTER_TABLE_FRACTION_BITS);

    // The bias of the leak of the band pass: SOFT_CLIP_BIAS (1/4) at the Drive 0, and 1/2 of that of the low pass more,
    // (gain - 1) / 128 (0.5 at most; the same as in v3.25.0), so that the resonance gets more of the 2nd harmonic with
    // the Drive too (more of it would pull the pitch of the self-oscillation down at a low cutoff with a high Drive)
    m_band_pass_bias = minimum(SOFT_CLIP_BIAS + (m_low_pass_bias >> 1), BAND_PASS_BIAS_MAX);
    m_band_pass_bias_output = soft_clip(m_band_pass_bias);
    int32_t bp_bias_squared = multiply_shift_right(m_band_pass_bias, m_band_pass_bias, SOFT_CLIP_SQUARED_SHIFT);
    m_band_pass_bias_gain_comp = (1 << FILTER_TABLE_FRACTION_BITS) + bp_bias_squared +
                                 multiply_shift_right(bp_bias_squared, bp_bias_squared, FILTER_TABLE_FRACTION_BITS) +
                                 multiply_shift_right(bp_bias_squared, multiply_shift_right(bp_bias_squared, bp_bias_squared, FILTER_TABLE_FRACTION_BITS), FILTER_TABLE_FRACTION_BITS);
  }

  // (m_breath_controller_current * (m_cutoff_breath_amt_current >> 8)) >> 6 is
  // (m_breath_controller * m_cutoff_breath_amt) << 2 in the steady state
  // (the Breath Filter Amt is 2x the other Amt parameters, so that a weak breath also opens the Filter)
  INLINE void update_cutoff_base_current() {
    m_cutoff_base_current = clamp(m_cutoff_target_current + ((m_breath_controller_current * (m_cutoff_breath_amt_current >> 8)) >> 6),
                                  0, CONTROLLER_VALUE_Q16_MAX);
  }

  template <uint8_t N>
  INLINE void process_at_low_rate(uint8_t count, int32_t eg_input, int32_t lfo_input, int32_t osc_pitch, int32_t noise_int23,
                                  int32_t drift_noise_int23, const PRA32_U2_Filter& smoothed) {
    // Pick up the noise once every 8 counts, like PRA32_U2_Osc does, but at a
    // phase none of the 8 oscillators uses, so that the drift of this voice is
    // not correlated with the drift of its oscillators
    if ((count & 0x07) == ((N + 2) & 0x07)) {
      m_cutoff_drift_noise += ((drift_noise_int23 << 8) - m_cutoff_drift_noise) >> 16;  // as PRA32_U2_Osc (about 44 s)
    }

    m_s_1 += noise_int23 >> SELF_OSC_NOISE_SHIFT;

    update_coefs(eg_input, lfo_input, osc_pitch, smoothed);
  }

  INLINE int32_t process(int32_t audio_input_int24) {
#if 1
    // ZDF (Zero-Delay Feedback) / TPT (Topology-Preserving Transform) State Variable Filter (with a nonlinear leak on the band pass integrator, solved by one step of the simplified Newton method, and one on the low pass integrator for the Drive)
    // The Drive's gain on the input (see DRIVE_UNITY_Q16), with the scaling shift folded in
    // (the input held within +-0.8 first, far above what an Osc puts out, so that 32 times it
    // stays within the headroom of 32)
    const int32_t input_held = clamp(audio_input_int24, -6710886, 6710886);  // 0.8 * 2^23
#if defined(PRA32_U2_DISABLE_FILTER_DRIVE)
    int32_t x_0 = input_held << FILTER_CALC_SCALING_BITS;
#else
    int32_t x_0 = multiply_shift_right(input_held, m_drive_gain, 16 - FILTER_CALC_SCALING_BITS);
#endif  // defined(PRA32_U2_DISABLE_FILTER_DRIVE)

    // Ramp the coefficients toward the ones computed at the last update
    m_g                 += m_g_slope;
    m_one_over_a_0      += m_one_over_a_0_slope;
    m_g_plus_k_over_a_0 += m_g_plus_k_over_a_0_slope;

    // The leak holds the band pass state down, and nothing else bounds the low
    // pass state; the clamps at 16, well above anything ordinary use reaches,
    // keep both within the headroom of 32 whatever the rounding does
    int32_t s_1 = saturate_to_ceiling<LOW_PASS_STATE_CEILING_BITS>(m_s_1);
    int32_t s_2 = saturate_to_ceiling<LOW_PASS_STATE_CEILING_BITS>(m_s_2);

    // Without the leak, the zero-delay feedback equation has the closed-form
    // solution y_lin = s_1 + g * high_pass_lin, with
    //   high_pass_lin = (x_0 - (g + k) * s_1 - s_2) / a_0
    // With it (see FILTER_LEAK_RATE), the band pass y solves
    //   F(y) = a_0 * (y - y_lin) + h * leak(y) = 0,  h = FILTER_LEAK_STEP
    // This takes one step of the simplified Newton method (the chord method)
    // from y_lin: the slope F'(y) = a_0 + h * leak'(y) of Newton's method is
    // held at its linear part a_0, which leaves no division, as 1 / a_0 is
    // already at hand, and no slope to compute:
    //   y = y_lin - F(y_lin) / a_0 = y_lin - h * leak(y_lin) / a_0
    // (the same as one fixed-point iteration of y = y_lin - h * leak(y) / a_0).
    // Its error shrinks by h * leak'(y) / a_0 per step, against squaring in
    // Newton's method: next to nothing where the curve is nearly straight, as
    // leak'(y) grows as c^2 / 64, and at most a half past the ceiling, where
    // the step falls short and the next sample takes up the rest. In the
    // renders it is within -56 dB (RMS) of the exact root at a high Resonance,
    // and -39 dB self-oscillating (mostly as a slight phase difference).
    // This differs from both the delayed soft clipping this replaces, which
    // clipped the band pass state of the previous sample before the linear
    // solve, and the "gain prediction" of the KVR thread, which puts a gain
    // predicted from the previous sample into the linear solve (which then
    // needs a division per sample): here the leak is evaluated at this
    // sample's linear solution, and taken off as the chord step says
    // (the products as the high words, see multiply_high(); the sums in the loop saturated, see add_saturated())
    // The products as the high words (see multiply_high()): 1 / a_0 and (g + k) / a_0 in Q30 give the high pass / 4,
    // taken back by 4 with the saturation (the two products each rounded, a few LSBs of FILTER_ONE, far below the output)
    int32_t high_pass_lin_over_4 = multiply_subtract_high_rounded(multiply_high_rounded(m_one_over_a_0, subtract_saturated(x_0, s_2)),
                                                                  m_g_plus_k_over_a_0, s_1);
    int32_t high_pass_lin = multiply_by_4_saturated(high_pass_lin_over_4);
    // m_g in Q29 (see update_coefs()), so that the high word times 8 is the product in FILTER_ONE units
    int32_t band_pass_lin = add_saturated(s_1, multiply_high_rounded(m_g, high_pass_lin) << (32 - FILTER_G_Q29_FRACTION_BITS));

    // h * leak / a_0: at 48 kHz (h = 0.5), 1 / a_0 in Q30 is h / a_0 in Q31, the high word times 2
#if defined(PRA32_U2_DISABLE_FILTER_DRIVE)
    // The Lite versions: the bias as at the Drive 0, a constant, for the load
    int32_t band_pass_leak_value = low_pass_leak(band_pass_lin, SOFT_CLIP_BIAS, SOFT_CLIP_BIAS_OUTPUT, SOFT_CLIP_BIAS_GAIN_COMP);
#else
    int32_t band_pass_leak_value = low_pass_leak(band_pass_lin, m_band_pass_bias, m_band_pass_bias_output, m_band_pass_bias_gain_comp);
#endif  // defined(PRA32_U2_DISABLE_FILTER_DRIVE)
    int32_t band_pass;
    if constexpr (FILTER_LEAK_STEP == (1 << (FILTER_TABLE_FRACTION_BITS - 1))) {
      band_pass = band_pass_lin - (multiply_high_rounded(band_pass_leak_value, m_one_over_a_0) << 1);  // h = 0.5 (48 kHz)
    } else {
      int32_t leak_step_over_a_0 = multiply_shift_right(FILTER_LEAK_STEP, m_one_over_a_0, FILTER_TABLE_FRACTION_BITS);  // Q30
      band_pass = band_pass_lin - (multiply_high_rounded(band_pass_leak_value, leak_step_over_a_0) << 2);
    }

    // The low pass integrator leaks as well, by the same curve at the same rate, so that the Filter Drive
    // (which scales what goes into the loop) drives the low pass into it too: a saturation of the low pass,
    // more and more of it as the Drive goes up, and next to nothing at the Drive 0 (the leak is 0 with the slope
    // 0 at 0, and about -60 dB of the 3rd harmonic at the full level of an Osc). As the band pass, one chord step
    // from the linear output, which is explicit here (s_2 + g * band_pass), taken off before the state is
    // updated; within the integrator, so that what it adds (mostly the 3rd harmonic of the low pass, which the
    // cutoff has already rounded off) comes out integrated, i.e. rolled off by the cutoff again, which keeps the
    // aliasing low (see the Block Diagrams). Not in the Lite versions (PRA32_U2_DISABLE_FILTER_DRIVE), for the load
    int32_t low_pass = add_saturated(s_2, multiply_high_rounded(m_g, band_pass) << (32 - FILTER_G_Q29_FRACTION_BITS));
#if !defined(PRA32_U2_DISABLE_FILTER_DRIVE)
    // The step in Q31 (at most 0.5), the high word times 2
    low_pass -= multiply_high_rounded(low_pass_leak(low_pass, m_low_pass_bias, m_low_pass_bias_output, m_low_pass_bias_gain_comp),
                                      m_low_pass_leak_step) << 1;
#endif  // !defined(PRA32_U2_DISABLE_FILTER_DRIVE)

    // Two trapezoidal integrators in series: each new state is twice the
    // output less the old state, s_1 + 2 * (g * high_pass - h * leak) and
    // s_2 + 2 * (g * band_pass - h * leak), the leaks taken as the chord steps took them
    m_s_1 = subtract_saturated(add_saturated(band_pass, band_pass), s_1);
    m_s_2 = subtract_saturated(add_saturated(low_pass,  low_pass),  s_2);

    // The mix by the Filter Mode, the same work at any value, so that the load does not change with it (the low
    // pass alone, at 0 and 127, e.g. the Presets, comes out as it is, but the rounding below). The high pass of the linear solution:
    // the exact one, x_0 - s_2 - (g + k) * band_pass, differs by (g + k) times the chord step's correction, which is
    // small at the levels the High Pass passes (and the Band Reject, the low pass plus the high pass,
    // x_0 - k * band_pass less the same difference, is slightly shallower at a high level)
    // (the gains in Q30, the high words summed, at most 1.5 * 2^30, and taken back by 4 with the saturation; the low pass
    // alone is the low pass rounded to 4 LSBs of FILTER_ONE, half an LSB of the output)
    int32_t y_0 = multiply_by_4_saturated(multiply_accumulate_high_rounded(multiply_accumulate_high_rounded(
                                            multiply_high_rounded(low_pass, m_mode_lp_gain),
                                            high_pass_lin, m_mode_hp_gain),
                                          band_pass, m_mode_bp_gain));

    // Remove the DC from the biased leak of the band pass
    m_dc_blocker += subtract_saturated(y_0, m_dc_blocker) >> DC_BLOCKER_SHIFT;
    y_0 = subtract_saturated(y_0, m_dc_blocker);
#else
    int32_t y_0 = audio_input_int24 << FILTER_CALC_SCALING_BITS;
#endif

    // The Drive's gain taken back off ahead of the output clip, with the output level by the Resonance; the output
    // soft-clipped (soft_clip_output(): exactly linear up to 0.75, then a knee to 1.0 at 1.25), since v3.25.0
    // (a hard clip at +-1.0 before): with the leak twice as wide, the resonance of a loud input with many partials
    // near the cutoff (e.g. a chord of #17 M Saw Pad at the Resonance 108-118) reaches past 1.0, which a hard clip
    // broke up; the Oscs stay below 0.75 (e.g. the Presets come out exactly as before)
#if defined(PRA32_U2_DISABLE_FILTER_DRIVE)
    // The Lite versions: the hard clip at +-1.0 (a single instruction), for the load
    return saturate_output(multiply_high(y_0, m_output_gain));
#else
    return soft_clip_output(multiply_high(y_0, m_output_gain));
#endif  // defined(PRA32_U2_DISABLE_FILTER_DRIVE)
  }

private:
  INLINE void update_coefs(int32_t eg_input_q23, int32_t lfo_input_q23, int32_t osc_pitch_q16, const PRA32_U2_Filter& smoothed) {
    // 0. Round the Q23 control signals down to the resolution this filter actually uses
    int32_t eg_input  = (eg_input_q23  + (1 << 7)) >> 8;
    int32_t lfo_input = (lfo_input_q23 + (1 << 7)) >> 8;

    // 1. Take the smoothed base cutoff (with the Breath) and Amt parameters (see update_smoothing())
    // The cutoff is in Q16 controller values, and the Amt parameters are +-240
    // for +-120 controller values at the full scale of the modulation source.
    // The Amt parameters are multiplied in Q7 (the product stays within 31 bits),
    // so that the smoothing is not lost by rounding them to integers
    // The Resonance with the EG and LFO modulations (as the Osc 1 Shape, the Amt parameters in Q7), up to 122
    // (Q = 256), where the self-oscillation starts, or the Resonance itself if it is higher, so that a modulation
    // does not start the self-oscillation
    const int32_t resonance_lfo = -((lfo_input * (smoothed.m_resonance_lfo_amt_current >> 9)) >> (6 + 7 - 8));
    const int32_t resonance_eg  = (eg_input * (smoothed.m_resonance_eg_amt_current >> 9)) >> (6 + 7 - 8);
    const int32_t resonance_current = clamp(smoothed.m_resonance_current + resonance_lfo + resonance_eg,
                                            0, maximum(smoothed.m_resonance_current, SELF_OSC_START_Q16));
    m_drive_gain = smoothed.m_drive_gain;
    m_low_pass_bias           = smoothed.m_low_pass_bias;
    m_low_pass_bias_output    = smoothed.m_low_pass_bias_output;
    m_low_pass_bias_gain_comp = smoothed.m_low_pass_bias_gain_comp;
    m_band_pass_bias           = smoothed.m_band_pass_bias;
    m_band_pass_bias_output    = smoothed.m_band_pass_bias_output;
    m_band_pass_bias_gain_comp = smoothed.m_band_pass_bias_gain_comp;
    m_mode_lp_gain = smoothed.m_mode_lp_current << MODE_GAIN_Q30_SHIFT;
    m_mode_hp_gain = smoothed.m_mode_hp_current << MODE_GAIN_Q30_SHIFT;
    m_mode_bp_gain = smoothed.m_mode_bp_current << MODE_GAIN_Q30_SHIFT;

    // 2. Add the LFO and Pitch modulations
    int32_t lfo_mod_target = 0;
    for (int i = 0; i < 2; ++i) {
      lfo_mod_target += (lfo_input * (smoothed.m_cutoff_lfo_amt_current[i] >> 9)) >> 7;
    }

    int32_t pitch_mod = (((osc_pitch_q16 - (60 << 16)) * m_cutoff_pitch_amt) + (1 << 4)) >> 5;

    // 3. Add the EG modulation
    int32_t eg_mod_target = 0;
    eg_mod_target += (eg_input * (smoothed.m_cutoff_eg_amt_current[0] >> 9)) >> 7;
    eg_mod_target += (eg_input * (smoothed.m_cutoff_eg_amt_current[1] >> 9)) >> 7;

    // 4. Bound and lock final composite values into active controller value registers
    int32_t drift_mod = multiply_shift_right((m_cutoff_drift_noise >> 14) * m_cutoff_drift, DRIFT_SCALE, 24);
    m_cutoff_current = clamp(smoothed.m_cutoff_base_current + lfo_mod_target + pitch_mod + eg_mod_target + drift_mod, 0, CONTROLLER_VALUE_Q16_MAX);

    // 5. Interpolate the coefficient tables and solve the zero-delay feedback; the three by the cutoff are in
    // a row each of g_filter_cutoff_table, by one index and one fraction
    const int32_t* cutoff_row = &g_filter_cutoff_table[(static_cast<uint32_t>(m_cutoff_current) >> 16) * FILTER_CUTOFF_TABLE_WIDTH];
    const int32_t  cutoff_fraction = m_cutoff_current & 0xFFFF;
    int32_t g = cutoff_row[0] + multiply_shift_right(cutoff_row[FILTER_CUTOFF_TABLE_WIDTH + 0] - cutoff_row[0], cutoff_fraction, 16);
    int32_t self_osc_h = cutoff_row[1] + multiply_shift_right(cutoff_row[FILTER_CUTOFF_TABLE_WIDTH + 1] - cutoff_row[1], cutoff_fraction, 16);
    int32_t self_osc_weight = cutoff_row[2] + multiply_shift_right(cutoff_row[FILTER_CUTOFF_TABLE_WIDTH + 2] - cutoff_row[2], cutoff_fraction, 16);

    // At a high cutoff, the Resonance above 122 is scaled down toward 122, so
    // that the self-oscillation fades out before its 3rd harmonic folds back
    // into the audible range (see pra32-u2-generate-filter-table.rb for an
    // alternative that removes the 3rd harmonic in soft_clip() instead)
    int32_t self_osc_over = maximum(resonance_current - SELF_OSC_START_Q16, 0);
    int32_t resonance = resonance_current - self_osc_over
                      + multiply_shift_right(self_osc_over, self_osc_weight, FILTER_TABLE_FRACTION_BITS);
    int32_t k = interpolate_filter_table(g_filter_k_table, resonance);

    // The output level by the Resonance (1.0 up to 96), on the Drive's gain taken back off, so
    // that a high Resonance is about as loud as 96 while the loop is as it was: the
    // self-oscillation starts and holds against the input as before, and comes out lower
    // (by the Resonance after the fade at a high cutoff, so it follows the self-oscillation)
    m_output_gain = multiply_shift_right(smoothed.m_drive_comp, interpolate_filter_table(g_filter_resonance_level_table, resonance), 16)
                    << OUTPUT_GAIN_Q29_SHIFT;

    // k -= t * kappa / g, where t = (Resonance - 122) / 5, clamped to 0 .. 1,
    // and the table holds kappa / g / 5
    int32_t self_osc_t_times_5 = clamp(resonance - SELF_OSC_START_Q16, 0, SELF_OSC_RANGE_Q16);
    int32_t self_osc_k = multiply_shift_right(self_osc_h, self_osc_t_times_5,
                                              16 + FILTER_TABLE_FRACTION_BITS - FILTER_G_FRACTION_BITS);  // Q26

#if !defined(PRA32_U2_DISABLE_FILTER_DRIVE)
    // The step of the leak of the low pass integrator (see LOW_PASS_LEAK_STEP_MAX), taken at once (not ramped).
    // It takes out of the self-oscillation as the leak of the band pass does at h, the two states running at about
    // the same amplitude, so kappa is raised by 1 + step / h, so that the level holds as without it
    // At a high cutoff, faded down to LOW_PASS_LEAK_TOP_WEIGHT (not to 0), so that the Drive still adds a little there
    const int32_t low_pass_leak_weight = LOW_PASS_LEAK_TOP_WEIGHT
                                       + multiply_shift_right((1 << FILTER_TABLE_FRACTION_BITS) - LOW_PASS_LEAK_TOP_WEIGHT, self_osc_weight, FILTER_TABLE_FRACTION_BITS);
    int32_t low_pass_leak_step = multiply_shift_right(minimum(g << LOW_PASS_LEAK_STEP_SHIFT, LOW_PASS_LEAK_STEP_MAX), low_pass_leak_weight, FILTER_TABLE_FRACTION_BITS);
    m_low_pass_leak_step = low_pass_leak_step << (31 - FILTER_G_FRACTION_BITS);  // Q31 (at most 0.5)
    self_osc_k += multiply_shift_right(self_osc_k, multiply_shift_right(low_pass_leak_step, LOW_PASS_LEAK_OVER_H_Q16, 16),
                                       FILTER_G_FRACTION_BITS);
#endif  // !defined(PRA32_U2_DISABLE_FILTER_DRIVE)
    k -= minimum(self_osc_k, SELF_OSC_K_FLOOR_Q26) << (FILTER_TABLE_FRACTION_BITS - FILTER_G_FRACTION_BITS);

    int32_t g_plus_k = g + (k >> (FILTER_TABLE_FRACTION_BITS - FILTER_G_FRACTION_BITS));
    int32_t a_0 = (1 << 24) + multiply_shift_right(g, g_plus_k, (FILTER_G_FRACTION_BITS * 2) - 24);

    // 1 / a_0, from a 32-bit division refined by one Newton-Raphson step.
    // A 64-bit division would be a slow library call, the 32-bit one is a
    // single instruction
    int32_t reciprocal = static_cast<int32_t>(0x80000000U / static_cast<uint32_t>(a_0 >> (24 - 15))) << (FILTER_TABLE_FRACTION_BITS - 16);
    int32_t reciprocal_error = (1 << FILTER_TABLE_FRACTION_BITS) - multiply_shift_right(a_0, reciprocal, 24);

    int32_t one_over_a_0 = reciprocal + multiply_shift_right(reciprocal, reciprocal_error, FILTER_TABLE_FRACTION_BITS);
    int32_t g_plus_k_over_a_0 = multiply_shift_right(g_plus_k, one_over_a_0, FILTER_G_FRACTION_BITS);

    // 6. Ramp the coefficients from the last computed ones to these over the
    // next 4 samples (the update interval), so that a fast cutoff sweep is a
    // line rather than a staircase at a quarter of the sampling rate. Each is
    // ramped on its own, so within a ramp they only approximately satisfy
    // a_0 = 1 + g * (g + k); the states stay bounded by the leak and the clamp
    // on the low pass state. Each ramp starts from the last computed value, so
    // the rounding of the steps does not build up
    m_g                 = m_g_last;
    m_one_over_a_0      = m_one_over_a_0_last;
    m_g_plus_k_over_a_0 = m_g_plus_k_over_a_0_last;
    int32_t g_q29 = g << (FILTER_G_Q29_FRACTION_BITS - FILTER_G_FRACTION_BITS);  // For process() (see multiply_high())
    m_g_slope                 = (g_q29             - m_g_last)                 >> 2;
    m_one_over_a_0_slope      = (one_over_a_0      - m_one_over_a_0_last)      >> 2;
    m_g_plus_k_over_a_0_slope = (g_plus_k_over_a_0 - m_g_plus_k_over_a_0_last) >> 2;
    m_g_last                 = g_q29;
    m_one_over_a_0_last      = one_over_a_0;
    m_g_plus_k_over_a_0_last = g_plus_k_over_a_0;
  }
};
