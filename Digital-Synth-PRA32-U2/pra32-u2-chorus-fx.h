#pragma once

#include "pra32-u2-common.h"

class PRA32_U2_ChorusFx {
  static const uint16_t DELAY_BUFF_SIZE = 512;

  // The delay time is recalculated once per control interval, and interpolated
  // over the samples in between; holding it would step the read position at
  // the control rate, which modulates the phase of the delayed component
  static const int32_t  CONTROL_INTERVAL_BITS = 2;

  int32_t  m_delay_buff[2][DELAY_BUFF_SIZE];
  uint16_t m_delay_wp[2];

  uint16_t m_chorus_level_target;
  int32_t  m_chorus_level_stage_1;
  int32_t  m_chorus_level_current;        // Q16
  int32_t  m_chorus_mix_gain;             // Q16, about 1 / sqrt(1 + L^2), L = Chorus Level / 128
  uint16_t m_chorus_depth_target;
  int32_t  m_chorus_depth_stage_1;
  int32_t  m_chorus_depth_current;        // Q6
  uint32_t m_chorus_rate;
  uint16_t m_chorus_delay_time_target;
  int32_t  m_chorus_delay_time_stage_1;
  int32_t  m_chorus_delay_time_current;   // Q6
  uint8_t  m_chorus_depth_actual;
  uint32_t m_chorus_lfo_phase;
  int32_t  m_chorus_delay_time[2];
  int32_t  m_chorus_delay_time_next[2];
  int32_t  m_chorus_delay_time_step[2];

  int32_t  m_lpf_out_0;
  int32_t  m_lpf_out_1;

public:
  PRA32_U2_ChorusFx()
  : m_delay_buff()
  , m_delay_wp()

  , m_chorus_level_target()
  , m_chorus_level_stage_1()
  , m_chorus_level_current()
  , m_chorus_mix_gain(1 << 16)
  , m_chorus_depth_target()
  , m_chorus_depth_stage_1()
  , m_chorus_depth_current()
  , m_chorus_rate()
  , m_chorus_delay_time_target()
  , m_chorus_delay_time_stage_1()
  , m_chorus_delay_time_current()
  , m_chorus_lfo_phase()
  , m_chorus_delay_time()
  , m_chorus_delay_time_next()
  , m_chorus_delay_time_step()

  , m_lpf_out_0()
  , m_lpf_out_1()
  {
    m_delay_wp[0] = DELAY_BUFF_SIZE - 1;
    m_delay_wp[1] = DELAY_BUFF_SIZE - 1;

    set_chorus_depth     (64 );
    set_chorus_rate      (64 );
    set_chorus_delay_time(64 );

    m_chorus_depth_stage_1 = m_chorus_depth_current = 64 << 6;
    m_chorus_delay_time_stage_1 = m_chorus_delay_time_current = 64 << 6;

    // Bootstrap the interpolation, so that the first block does not glide in
    // from a zero delay time
    m_chorus_delay_time[0] = m_chorus_delay_time_current << 4;
    m_chorus_delay_time[1] = m_chorus_delay_time_current << 4;
    m_chorus_delay_time_next[0] = m_chorus_delay_time[0];
    m_chorus_delay_time_next[1] = m_chorus_delay_time[1];
  }

  INLINE void set_chorus_depth(uint8_t controller_value) {
    m_chorus_depth_target = minimum(controller_value, 126) << 6;
  }

  INLINE void set_chorus_rate(uint8_t controller_value) {
    m_chorus_rate = g_chorus_rate_table[controller_value];
  }

  INLINE void set_chorus_delay_time(uint8_t controller_value) {
    m_chorus_delay_time_target = controller_value << 6;
  }

  INLINE void set_chorus_level(uint8_t controller_value) {
    m_chorus_level_target = ((controller_value + 1) >> 1) << 1;
  }

  template <uint8_t N>
  INLINE int32_t get_chorus_delay_time() {
    return m_chorus_delay_time[N];
  }

  INLINE void process_at_low_rate(uint8_t count) {
#if 1
    // The steps of the Chorus Depth and delay time are heard as a wobble of
    // the pitch, so they are smoothed slower, like the Chorus Level (in Q16)
    if (is_slow_smoothing_period(count)) {
      approach_exp_slow(m_chorus_level_stage_1, m_chorus_level_current, static_cast<int32_t>(m_chorus_level_target) << 16);
      approach_exp_slow(m_chorus_depth_stage_1, m_chorus_depth_current, m_chorus_depth_target);
      approach_exp_slow(m_chorus_delay_time_stage_1, m_chorus_delay_time_current, m_chorus_delay_time_target);
    }

    // The direct sound and the delayed one (at the Level L, 0.0 to 1.0) are both taken down by
    // about 1 / sqrt(1 + L^2), so that the sum keeps about the power of the direct sound alone,
    // as the two are nearly uncorrelated: 1.0 at 0 (the direct sound as it is), and 0.707 at 127,
    // where the two are equal. 1 - L^2 * (0.5 - 0.2071 * L^2), within 0.2 dB of it, by products
    // (13573 = 0.2071 * 2^16), every time whatever the value
    const int32_t chorus_level_q16   = m_chorus_level_current >> 7;
    const int32_t chorus_level_2_q16 = multiply_shift_right(chorus_level_q16, chorus_level_q16, 16);
    m_chorus_mix_gain = (1 << 16) - multiply_shift_right(chorus_level_2_q16, (1 << 15) - multiply_shift_right(13573, chorus_level_2_q16, 16), 16);

    int32_t chorus_depth_current_limited = minimum(minimum(m_chorus_depth_current, m_chorus_delay_time_current << 1),
                                                   ((127 << 6) - m_chorus_delay_time_current) << 1);

    int32_t chorus_lfo_wave_level = get_chorus_lfo_wave_level(m_chorus_lfo_phase);

    m_chorus_lfo_phase += m_chorus_rate;
    m_chorus_lfo_phase &= 0x00FFFFFF;

    int32_t chorus_lfo_level = (chorus_lfo_wave_level * chorus_depth_current_limited) >> 14;

    m_chorus_delay_time_next[0] = (m_chorus_delay_time_current << 4) - chorus_lfo_level;
    m_chorus_delay_time_next[1] = (m_chorus_delay_time_current << 4) + chorus_lfo_level;

    // Rounded up, so that the target is reached by the end of the interval
    for (uint8_t i = 0; i < 2; ++i) {
      const int32_t delta = m_chorus_delay_time_next[i] - m_chorus_delay_time[i];
      m_chorus_delay_time_step[i] = (maximum(delta, -delta) +
                                     ((1 << CONTROL_INTERVAL_BITS) - 1)) >> CONTROL_INTERVAL_BITS;
    }
#endif
  }

  INLINE PRA32_U2_StereoSample process(PRA32_U2_StereoSample input_int24) {
    const int32_t left_input_int24  = input_int24.left;
    const int32_t right_input_int24 = input_int24.right;

    m_chorus_delay_time[0] = approach(m_chorus_delay_time[0], m_chorus_delay_time_next[0], m_chorus_delay_time_step[0]);
    m_chorus_delay_time[1] = approach(m_chorus_delay_time[1], m_chorus_delay_time_next[1], m_chorus_delay_time_step[1]);

    int32_t eff_sample_0 = delay_buff_get(0, get_chorus_delay_time<0>());
    int32_t eff_sample_1 = delay_buff_get(1, get_chorus_delay_time<1>());

    int32_t curr_sample_to_push_0 = multiply_shift_right(left_input_int24,  m_chorus_level_current, 7 + 16);
    int32_t curr_sample_to_push_1 = multiply_shift_right(right_input_int24, m_chorus_level_current, 7 + 16);

#if 0
    // Do not apply LPF to the delay component
    m_lpf_out_0 = curr_sample_to_push_0;
    m_lpf_out_1 = curr_sample_to_push_1;
#endif

    m_lpf_out_0 = curr_sample_to_push_0 - ((curr_sample_to_push_0 - m_lpf_out_0) >> 2);
    m_lpf_out_1 = curr_sample_to_push_1 - ((curr_sample_to_push_1 - m_lpf_out_1) >> 2);

    delay_buff_push(0, m_lpf_out_0);
    delay_buff_push(1, m_lpf_out_1);

    return { multiply_shift_right(left_input_int24  + eff_sample_0, m_chorus_mix_gain, 16),
             multiply_shift_right(right_input_int24 + eff_sample_1, m_chorus_mix_gain, 16) };
  }

private:
  INLINE void delay_buff_push(uint32_t lr, int32_t audio_input_int24) {
    m_delay_wp[lr] = (m_delay_wp[lr] + 1) & (DELAY_BUFF_SIZE - 1);
    m_delay_buff[lr][m_delay_wp[lr]] = audio_input_int24;
  }

  // The delayed sample at a fractional delay (Q8), by the 4-point cubic Hermite (Catmull-Rom) interpolation of the samples
  // at the delays D - 1, D, D + 1, and D + 2 (D the integer part): unlike the linear interpolation, which takes the high frequencies
  // down by the fraction (by up to 6 dB at 16 kHz, at a half), and so modulates them as the delay time sweeps, it keeps them
  // within about 1 dB up to 12 kHz; at D 0, where the sample at D - 1 is not written yet, that at D is used instead.
  // The linear one in the Lite versions (PRA32_U2_USE_LINEAR_CHORUS_INTERPOLATION), for the load
  INLINE int32_t delay_buff_get(uint32_t lr, int32_t sample_delay) {
#if defined(PRA32_U2_USE_LINEAR_CHORUS_INTERPOLATION)
    uint16_t curr_index  = (m_delay_wp[lr] - (sample_delay >> 8)) & (DELAY_BUFF_SIZE - 1);
    uint16_t next_index  = (curr_index - 1) & (DELAY_BUFF_SIZE - 1);
    uint16_t next_weight = (sample_delay & 0xFF);
    int32_t  curr_data   = m_delay_buff[lr][curr_index];
    int32_t  next_data   = m_delay_buff[lr][next_index];

    // lerp
    return curr_data + multiply_shift_right(next_data - curr_data, next_weight << 8, 16);
#else  // defined(PRA32_U2_USE_LINEAR_CHORUS_INTERPOLATION)
    const int32_t* buff      = m_delay_buff[lr];
    const uint32_t delay_int = static_cast<uint32_t>(sample_delay) >> 8;
    const uint32_t index_0   = (m_delay_wp[lr] - delay_int) & (DELAY_BUFF_SIZE - 1);
    const int32_t  x_m1      = buff[(index_0 + (delay_int != 0)) & (DELAY_BUFF_SIZE - 1)];
    const int32_t  x_0       = buff[index_0];
    const int32_t  x_1       = buff[(index_0 - 1) & (DELAY_BUFF_SIZE - 1)];
    const int32_t  x_2       = buff[(index_0 - 2) & (DELAY_BUFF_SIZE - 1)];
    const int32_t  t_q31     = (sample_delay & 0xFF) << 23;

    // ((a * t - b) * t + c) * t + x_0, with a, b, and c doubled (so that the high words of the products by t in Q31 are
    // a * t, and so on): c = (x_1 - x_m1) / 2, a = c + 2 (x_0 - x_1) + (x_2 - x_0) / 2, b = c + (x_0 - x_1) + a
    const int32_t c2 = x_1 - x_m1;
    const int32_t v2 = (x_0 - x_1) << 1;
    const int32_t w2 = c2 + v2;
    const int32_t a2 = w2 + v2 + (x_2 - x_0);
    const int32_t b2 = w2 + a2;
    int32_t result = (multiply_high(a2, t_q31) << 1) - b2;
    result = (multiply_high(result, t_q31) << 1) + c2;
    return multiply_high(result, t_q31) + x_0;
#endif  // defined(PRA32_U2_USE_LINEAR_CHORUS_INTERPOLATION)
  }

  INLINE int32_t get_chorus_lfo_wave_level(uint32_t phase) {
    phase = (phase >> 5);
    int32_t triangle_wave_level = (1 << 17) - std::abs(static_cast<int32_t>(phase) - (1 << 18));
    return triangle_wave_level;
  }
};
