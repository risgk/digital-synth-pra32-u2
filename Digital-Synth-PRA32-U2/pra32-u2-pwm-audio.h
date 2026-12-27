#pragma once

// PWM Audio Output (independent of the Arduino-Pico PWMAudio library)
//
// - The sample period is (sys_clk / sampling rate) cycles, and it is divided into 5 PWM periods (subperiods)
//   (the PWM carrier is sampling rate * 5; fixed, so that the load does not depend on a setting)
//   - Each PWM slice paces its DMA by its own wrap DREQ, so exactly one subperiod level is latched at each PWM wrap
//     (no sample drops or repeats due to clock or phase mismatch)
// - setSysClk(48000) sets sys_clk to 150 MHz (the same as I2S), so the sample period is exactly 3125 cycles
//   - The PWM period is 625 cycles (carrier: 240 kHz instead of 48 kHz)
// - The level of a sample (3125 steps) is split into the subperiods (e.g. 1001 = 201 + 200 + 200 + 200 + 200),
//   so the sum (the average) is exact, and the resolution is the same as with 1 subperiod
//   - Each subperiod gets the level's quotient by the subperiods, and the remainder is spread as one
//     more on as many of them, spread over the sample (subperiods 0, 2, 4, 1, then 3); the words
//     that add the one more are taken from a table by the two remainders, so a sample costs the
//     quotients and one add and store a subperiod
//   - A higher carrier is more attenuated by the input filters of amplifiers and active speakers,
//     and is less likely to cause audible beat or alias tones (e.g. 48 kHz aliases to 3.9 kHz with a 44.1 kHz ADC)
//   - The extra CPU load is only a few additions and writes per sample (the noise shaping is still once per sample)
// - See "pra32-u2-audio-ring-buffer.h" for the transmit buffer (setBufferFrames())
// - write24() takes the same 32-bit (left-justified 24-bit) samples as PRA32_U2_I2SOutput::write24(), but a buffer of them
//   (left and right), and blocks while the buffer is full; a buffer at a time, so that the state stays in the registers
// - The quantization errors of the PWM level (3125 steps) of the last 3 samples are fed back (3rd-order noise shaping,
//   the noise transfer function (1 - z^-1)(1 - 0.5 z^-1 + 0.25 z^-2), the products by shifts), which moves the quantization
//   noise from the low frequencies to the high frequencies: against no noise shaping, -20 dB at 1 kHz, -11 dB at 3 kHz,
//   -6 dB at 6 kHz, -1 dB at 10 kHz, and +2 dB at 12 kHz to +10 dB at 20 kHz (the 1st order, 1 - z^-1, before:
//   -18, -8, -2, +2, +3, and +6 dB), lower than the 1st order below 13 kHz (by 2.5 to 3.7 dB), where the ear is
//   more sensitive to it (ITU-R 468 weighted: -2.9 dB against the 1st order; A-weighted: about the same)
// - TPDF dither (-1 to +1 step, the sum of 2 uniform random values) is added before the quantization,
//   so that the quantization error does not depend on the signal (no distortion or idle tones in quiet sounds)
//   - The dither is included in the fed back errors, so it is also noise shaped
//   - The 4 uniform values of a sample (2 a channel) are the 4 bytes of one xorshift32 step, in 1/256 of a step
// - The level is scaled to 10 steps less than the period and raised by 5, so that the dither and the fed
//   back errors (each -1 to +2 steps, 1.5 e1 - 0.75 e2 + 0.25 e3: -3.25 to +4.25 steps), within -4.25 and +5.25 steps together,
//   keep it in 0 to period without a clamp; the 0.3% of level and the half step of offset this costs are below anything the output shows

#include "pra32-u2-audio-ring-buffer.h"
#include <hardware/pwm.h>
#include <hardware/clocks.h>
#include <hardware/gpio.h>

#if defined(PRA32_U2_PWM_AUDIO_SUBPERIODS)
#error "PRA32_U2_PWM_AUDIO_SUBPERIODS is not supported any more (the PWM carrier is fixed at 240 kHz)"
#endif

class PRA32_U2_PWMAudioOutput : public PRA32_U2_AudioRingBuffer {
  static constexpr uint32_t SUBPERIODS = 5;  // PWM periods a sample (PWM carrier: 240 kHz)

  uint32_t  m_pin[2];
  uint32_t  m_slice[2];
  uint32_t  m_shift[2];
  uint32_t  m_period;     // Sample period
  uint32_t  m_subperiod;  // PWM period
  uint32_t  m_level_scale;  // period - 10: what a 16-bit sample is multiplied by
  int32_t   m_level_bias;   // 5 steps, Q16
  uint32_t  m_base_mul[2];  // What the quotients of L and R are multiplied by, with both channels on one slice
  // The words that add one more to a subperiod: with both channels on one slice, by the remainders
  // of L and R (l * SUBPERIODS + r), and on two slices, by the remainder of either (A and B alike)
  uint32_t  m_inc_one_ring[SUBPERIODS * SUBPERIODS][SUBPERIODS];
  uint32_t  m_inc_two_rings[SUBPERIODS][SUBPERIODS];
  int32_t   m_error[3][2];  // Q16 errors of the PWM level of the last 3 samples (the last first), L and R
  uint32_t  m_dither_seed;

  // Subperiod i's place in the order the one mores are given out: 0, 2, 4, 1, 3
  static uint32_t place_of(uint32_t i) {
    return (i * 3) % SUBPERIODS;
  }

public:
  PRA32_U2_PWMAudioOutput(uint32_t pin_l, uint32_t pin_r)
  : m_pin{pin_l, pin_r}
  , m_slice{}
  , m_shift{}
  , m_period()
  , m_subperiod()
  , m_level_scale()
  , m_level_bias()
  , m_base_mul{}
  , m_inc_one_ring{}
  , m_inc_two_rings{}
  , m_error{}
  , m_dither_seed(1)
  {}

  bool setSysClk(int sampling_rate) {
    // 150 MHz = 48 kHz * 3125 (sample period)
    if ((sampling_rate <= 0) || ((150000000 % sampling_rate) != 0)) {
      return false;
    }
    return set_sys_clock_khz(150000, false);
  }

  bool begin(uint32_t sampling_rate) {
    const uint32_t subperiods = SUBPERIODS;

    m_subperiod = (clock_get_hz(clk_sys) + (sampling_rate * subperiods / 2)) / (sampling_rate * subperiods);
    if (m_subperiod * subperiods > 16384) {
      m_subperiod = 16384 / subperiods;  // So that the Q16 level fits in int32_t
    }
    m_period = m_subperiod * subperiods;
    m_level_scale = m_period - 10;
    m_level_bias = 5 << 16;
    uint32_t mid_level = m_subperiod / 2;
    for (uint32_t i = 0; i < 3; ++i) {
      m_error[i][0] = 0;
      m_error[i][1] = 0;
    }

    for (uint32_t ch = 0; ch < 2; ++ch) {
      m_slice[ch] = pwm_gpio_to_slice_num(m_pin[ch]);
      m_shift[ch] = (pwm_gpio_to_channel(m_pin[ch]) == PWM_CHAN_B) ? 16 : 0;
    }

    // If L and R are on the same slice, 1 ring (1 word per frame) has both L (CC A or B) and R (CC B or A)
    // Otherwise, 2 rings for each slice are used (both CC A and B have the same level)
    // 1 frame = SUBPERIODS words
    bool one_ring = (m_slice[0] == m_slice[1]);
    ring_allocate(one_ring ? 1 : 2, subperiods, mid_level | (mid_level << 16));

    // Subperiod i gets the quotient of the level by the subperiods, and one more where the
    // remainder is above i's place in the order (place_of()), so the sum is exactly the level,
    // and the one mores are spread over the period
    m_base_mul[0] = 1u << m_shift[0];
    m_base_mul[1] = 1u << m_shift[1];
    for (uint32_t rem_l = 0; rem_l < subperiods; ++rem_l) {
      for (uint32_t i = 0; i < subperiods; ++i) {
        uint32_t one_l = (rem_l > place_of(i)) ? 1u : 0u;
        m_inc_two_rings[rem_l][i] = one_l * 0x00010001u;
        for (uint32_t rem_r = 0; rem_r < subperiods; ++rem_r) {
          uint32_t one_r = (rem_r > place_of(i)) ? 1u : 0u;
          m_inc_one_ring[rem_l * subperiods + rem_r][i] = (one_l << m_shift[0]) | (one_r << m_shift[1]);
        }
      }
    }

    uint32_t enable_mask = 0;
    for (uint32_t k = 0; k < m_number_of_rings; ++k) {
      uint32_t slice = m_slice[k];

      pwm_config pwm_cfg = pwm_get_default_config();
      pwm_config_set_clkdiv_int(&pwm_cfg, 1);
      pwm_config_set_wrap(&pwm_cfg, m_subperiod - 1);  // The PWM period is (TOP + 1) cycles
      pwm_init(slice, &pwm_cfg, false);
      pwm_hw->slice[slice].cc = mid_level | (mid_level << 16);

      ring_configure_dma(k, pwm_get_dreq(slice), &pwm_hw->slice[slice].cc);

      enable_mask |= 1u << slice;
    }

    for (uint32_t ch = 0; ch < 2; ++ch) {
      gpio_set_function(m_pin[ch], GPIO_FUNC_PWM);
    }

    ring_start_dma();

    // Start the slices at the same time, so that L and R are always in phase
    hw_set_bits(&pwm_hw->en, enable_mask);
    return true;
  }

  // Writes n frames, and blocks while the buffer is full
  void __not_in_flash_func(write24)(const int32_t* left, const int32_t* right, uint32_t n) {
    while (n != 0) {
      ring_wait_for_writable();
      uint32_t count = ring_writable_in_a_row(n);
      if (m_number_of_rings == 2) {
        write_frames<true>(left, right, count);
      } else {
        write_frames<false>(left, right, count);
      }
      left += count;
      right += count;
      n -= count;
    }
  }

private:
  // The PWM level of a sample, 0 to period (no clamp needed), and the errors
  INLINE uint32_t level_of(int32_t sample, uint32_t dither, uint32_t scale, int32_t bias, int32_t& e1, int32_t& e2, int32_t& e3) {
    // The fed back errors: 1.5 e1 - 0.75 e2 + 0.25 e3 (the noise transfer function (1 - z^-1)(1 - 0.5 z^-1 + 0.25 z^-2))
    int32_t feedback = e1 + (e1 >> 1) - ((e2 * 3) >> 2) + (e3 >> 2);

    // The level in Q16, 5 to (period - 5) steps for the sample's range, plus the fed back errors
    int32_t level_q16 = static_cast<int32_t>(((static_cast<uint32_t>(sample) ^ 0x80000000u) >> 16) * scale) + bias + feedback;

    // TPDF dither in Q16: -65280 to 65280 (-1 to +1 step, in 1/256 of a step)
    uint32_t level = static_cast<uint32_t>((level_q16 + static_cast<int32_t>(dither << 8) - 65280) >> 16);
    e3 = e2;
    e2 = e1;
    e1 = level_q16 - static_cast<int32_t>(level << 16);  // Includes the dither
    return level;
  }

  // Writes the words of a sample: the quotient, and one more from the table where the remainder says so
  static INLINE void write_words(uint32_t* words, uint32_t base, const uint32_t* inc) {
    static_assert(SUBPERIODS == 5);
    uint32_t w0 = base + inc[0];
    uint32_t w1 = base + inc[1];
    uint32_t w2 = base + inc[2];
    uint32_t w3 = base + inc[3];
    uint32_t w4 = base + inc[4];
    words[0] = w0;
    words[1] = w1;
    words[2] = w2;
    words[3] = w3;
    words[4] = w4;
  }

  // Writes the frames that are writable in a row; the state is in local variables, for the registers
  template <bool TWO_RINGS>
  INLINE void write_frames(const int32_t* left, const int32_t* right, uint32_t count) {
    const uint32_t scale = m_level_scale;
    const int32_t  bias  = m_level_bias;
    uint32_t seed = m_dither_seed;
    int32_t l1 = m_error[0][0], l2 = m_error[1][0], l3 = m_error[2][0];
    int32_t r1 = m_error[0][1], r2 = m_error[1][1], r3 = m_error[2][1];
    uint32_t* words_0 = &m_ring[0][m_write_index];
    uint32_t* words_1 = TWO_RINGS ? &m_ring[1][m_write_index] : nullptr;

    for (const int32_t* left_end = left + count; left != left_end; ) {
      // 4 8-bit uniform random values (the bytes of one xorshift32 step), 2 a channel
      seed ^= seed << 13;
      seed ^= seed >> 17;
      seed ^= seed << 5;
      uint32_t level_l = level_of(*left++,  ((seed >> 24) & 0xFFu) + ((seed >> 16) & 0xFFu), scale, bias, l1, l2, l3);
      uint32_t level_r = level_of(*right++, ((seed >> 8)  & 0xFFu) + (seed & 0xFFu),         scale, bias, r1, r2, r3);

      // The quotients by the subperiods, 5: exact up to 81919 (written out, as -Os would divide)
      uint32_t quotient_l = (level_l * 52429u) >> 18;
      uint32_t quotient_r = (level_r * 52429u) >> 18;
      uint32_t rem_l = level_l - quotient_l * SUBPERIODS;
      uint32_t rem_r = level_r - quotient_r * SUBPERIODS;
      if (TWO_RINGS) {
        write_words(words_0, quotient_l * 0x00010001u, m_inc_two_rings[rem_l]);
        write_words(words_1, quotient_r * 0x00010001u, m_inc_two_rings[rem_r]);
        words_1 += SUBPERIODS;
      } else {
        write_words(words_0, quotient_l * m_base_mul[0] + quotient_r * m_base_mul[1], m_inc_one_ring[rem_l * SUBPERIODS + rem_r]);
      }
      words_0 += SUBPERIODS;
    }

    m_dither_seed = seed;
    m_error[0][0] = l1; m_error[1][0] = l2; m_error[2][0] = l3;
    m_error[0][1] = r1; m_error[1][1] = r2; m_error[2][1] = r3;
    ring_advance(count);
  }
};
