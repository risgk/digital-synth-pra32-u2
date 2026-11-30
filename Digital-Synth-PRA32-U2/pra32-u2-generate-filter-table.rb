require_relative 'pra32-u2-generate-common'

# Coefficients of the ZDF/TPT State Variable Filter
#
# Only one entry per controller value is generated; the filter interpolates
# between the entries at run time
#
# The tables end with a guard entry that repeats the entry for the controller
# value 127, so that the interpolation needs no run-time check at the end of
# the table, and anything above the controller value 127 is treated as 127

# Filter Cutoff controller value -> cutoff frequency (12.98 Hz .. 19912 Hz)
def cutoff_freq(controller_value)
  (A4_FREQ / 32.0) * (2.0 ** ((controller_value - 1.0) / 12.0))
end

# The cutoff frequency, kept below f_s / 2
def cutoff_f_0(controller_value)
  [cutoff_freq(controller_value), SAMPLING_RATE * 0.49].min
end

# g = tan(pi * f_0 / f_s), the TPT integrator gain (prewarped cutoff)
def cutoff_g(controller_value)
  Math.tan(Math::PI * cutoff_f_0(controller_value) / SAMPLING_RATE)
end

# Filter Resonance controller value -> Q (0.707 .. 5.66 at 96, doubling every
# 32 controller values, then rising faster up to 256 at 122); above 96 a
# quadratic term is added to log2(Q), so that the slope grows smoothly from
# 1/32 octave per controller value without a sudden step; above 122 the filter
# self-oscillates, and k = 1 / Q is 0
RESONANCE_CURVE_START = 96.0
RESONANCE_CURVE_C = (8.0 - (122.0 - 16.0) / 32.0) / ((122.0 - RESONANCE_CURVE_START) ** 2)

def resonance_k(controller_value)
  if controller_value <= RESONANCE_CURVE_START
    1.0 / (2.0 ** ((controller_value - 16.0) / 32.0))
  elsif controller_value <= 122
    1.0 / (2.0 ** ((controller_value - 16.0) / 32.0 + RESONANCE_CURVE_C * ((controller_value - RESONANCE_CURVE_START) ** 2)))
  else
    0.0
  end
end

# The self-oscillation takes k below 0 by t * kappa / g, where
# t = (controller value - 122) / 5, clamped to 0 .. 1; the level is about
# 22.8 * sqrt(kappa) (11.4 with the ceiling 4.0 before v3.25.0): the leak of the band pass
# integrator takes out h * A^2 / 256 for the amplitude A where the negative damping puts in g * |k|,
# h being the leak's step (0.5 at 48 kHz), and as both sit in the same
# implicit equation, 1 / g holds the level across the cutoff. kappa is scaled
# by 48000 / f_s, as h is
#
# A loud input weakens or stops the self-oscillation. The input also passes
# through the leak of the band pass integrator, which grows as c^2 / 192 and
# damps the oscillation as well: with the oscillation A cos(w t) and an input
# component B cos(v t) in the state, the cubic gives the oscillation the
# damping (3 / 4) * A^3 + (3 / 2) * A * B^2, so the level falls to about
# sqrt(A_0^2 - 2 * B^2), A_0 being the level without input, and the
# oscillation stops once B reaches about 0.7 * A_0 (asynchronous quenching,
# as in analog filters). B is the input near the cutoff, which the band pass
# state passes: the Square (with harmonics twice those of the Saw) and the
# Multi Saw (with many partials near the cutoff) stop it first, depending on
# the note and the cutoff, while the Sub Osc, far below the cutoff, hardly
# does. An input harmonic near the oscillation pulls it to the pitch of that
# harmonic instead. As kappa alone sets both the level and the A_0 that the
# input has to reach, a quieter self-oscillation is also stopped more easily
#
# 0.5 (with the ceiling 4.0; 1.0 now, see below) balances how much the self-oscillation stands out over the Osc while
# playing against how readily the input stops it (0.4 before v3.8.0, when the
# Osc output was 1 / 1.25 of the current one: the ratio of the two is kept);
# of the Presets, Sync Lead, WT Pad, Fifth Lead, and PWM Lead stop it while
# playing. Below the knee of soft_clip_output() (0.75), so that it leaves the
# Filter as a clean sine (the Filter Drive, x 1 in the Presets, divides what
# leaves the loop by its gain, so a Drive above 0 lowers it: see pra32-u2-filter.h)
#
# 1.0 since v3.25.0, the ceiling of the leak being 8.0 (4.0 before): the same kappa (as 0.5 with 11.4
# before), so that the self-oscillation has the same pitch and tone, twice as high in the loop as the
# whole leak is, and comes out as before (see self_osc_output_level()); an input, the same against a
# self-oscillation twice as high, stops it at about twice the level it did
SELF_OSC_LEVEL = 1.0
SELF_OSC_KAPPA = ((SELF_OSC_LEVEL / 22.8) ** 2) * (48000.0 / SAMPLING_RATE)

# The leak of the band pass integrator gives the self-oscillation a 3rd
# harmonic, which folds back to f_s - 3 * f_0 once 3 * f_0 is above f_s / 2
# (e.g. an inharmonic 11.8 kHz tone for f_0 = 19.9 kHz at 48 kHz). The
# self-oscillation fades out from f_s / 6 to f_s / 4.8, linearly in the cutoff
# controller value, where the folded tone is still above 0.375 * f_s (18 kHz
# at 48 kHz); above f_s / 4.8, the filter acts as at the Resonance 122
#
# An alternative, not adopted for its cost, removes the 3rd harmonic at its
# source (worked out and measured when the band pass state was soft-clipped
# once a sample, before the leak): in the self-oscillation range, the soft
# clipping of the band pass state c is weighted by the low pass state o (both clamped to -4 .. +4),
#   gain = 1 - e / 48,  e = c^2 * (1 - t / 4) + o^2 * (3 * t / 4)
# (e = c^2 at t = 0). Self-oscillating, the two states run at nearly equal
# amplitude a quarter cycle apart, so e holds nearly still over a cycle and
# the oscillation stays nearly a pure sine.
#   - Effect (measured at 48 kHz with the level 0.5): the folded tone falls by
#     30-50 dB up to f_s / 3 (e.g. -43 dBFS to -85 dBFS at 11.8 kHz for the
#     Cutoff 118), but less so near f_s / 2, where the states drift from the
#     quadrature (-59 dBFS for the Cutoff 127). The fade-out would then only
#     be needed from f_s / 3 to f_s / 2.5, keeping the self-oscillation (and
#     its intermodulation with the input) up to 16 kHz
#   - Cost: about 10 more instructions per sample and voice on the Cortex-M33
#     (2 SMULL and 1 SSAT), about 0.7% of a core with 2 voices, against about
#     0.3% for this fade-out
#   - It also removes the 3rd harmonic of the self-oscillation at a low
#     cutoff, which changes the sound of the existing programs
SELF_OSC_FADE_START_FREQ = SAMPLING_RATE / 6.0
SELF_OSC_FADE_END_FREQ   = SAMPLING_RATE / 4.8

def self_osc_weight(controller_value)
  f_0 = cutoff_f_0(controller_value)
  w = Math.log2(SELF_OSC_FADE_END_FREQ / f_0) / Math.log2(SELF_OSC_FADE_END_FREQ / SELF_OSC_FADE_START_FREQ)
  w.clamp(0.0, 1.0)
end

# Before v3.25.0, up to 122 the points (Resonance, dB) were set from the measured RMS of the Saw (Plain Poly,
# Initial, and Saw Lead) against the Resonance: the harmonic near the cutoff that the
# resonance brings up. From 123 the self-oscillation takes over, SELF_OSC_LEVEL * sqrt(t) in
# the loop (0.45 at 123, 0.77 at 125, and 1.0 at 127), and the level is set so that it comes
# out at SELF_OSC_OUTPUT_LEVELS (0.15 at 123, as the output level at 122, -2.8 dB before v3.25.0, went on
# to -3.5 dB there, 0.25 at 125, and 0.3 at 127, with the output level going down with the
# Resonance all the way, to -4.4 dB at 127; -9.5 dB to -10.4 dB now, see above): still louder with the Resonance, but by less, while
# how readily it holds against the input follows the level in the loop as before
#
# Since v3.25.0 (the ceiling of the leak 8.0), the level from 96 to 122 is a power of Q,
#   (Q / Q_96)^-RESONANCE_LEVEL_EXPONENT,  i.e. -0.85 dB an octave of Q (0 dB at 96, -4.7 dB at 122),
# set from the RMS that the resonance gains over the level of 96 (the same Saws, at the notes 36, 48, and
# 60), which it follows within about 0.2 dB, so that the level is about as before, while the resonance
# stands out more (the points [[96, 0.0], [108, -1.3], [116, -2.5], [122, -2.8]] before). The
# self-oscillation comes out as before, so the input is about 6 dB lower from 123, its level in the loop
# (and so the output level) being half as high against the self-oscillation as before; 2 dB of the 6 dB
# is taken from 116 to 122 by a quadratic, -RESONANCE_LEVEL_EASE_DB * ((r - 116) / 6)^2 (-0.2 dB at 118,
# -0.9 dB at 120, and -2.0 dB at 122: -6.7 dB in all at 122), so that the input steps down by about 4 dB
# at 123, not 6 dB: the RMS from 122 to 123 goes up by about 1.5 dB with the Saws (1.7 dB before) and
# down by about 1.2 dB with the Sub Osc of #6 Synth Bass (3.2 dB without this, about 0 dB before)
RESONANCE_LEVEL_EXPONENT = 0.85 / (20.0 * Math.log10(2.0))  # 0.141
RESONANCE_LEVEL_EASE_START = 116.0
RESONANCE_LEVEL_EASE_DB    = 2.0
SELF_OSC_OUTPUT_LEVELS = { 123 => 0.15, 124 => 0.21, 125 => 0.25, 126 => 0.28, 127 => 0.3 }

def self_osc_output_level(controller_value)
  t = (controller_value - 122) / 5.0
  target = SELF_OSC_OUTPUT_LEVELS[controller_value]
  target / (SELF_OSC_LEVEL * Math.sqrt(t))
end

def resonance_level_db(controller_value)
  r = controller_value.clamp(0, 127)
  if r >= 123
    20.0 * Math.log10(self_osc_output_level(r))
  elsif r > RESONANCE_CURVE_START
    ease = (r > RESONANCE_LEVEL_EASE_START) ? ((r - RESONANCE_LEVEL_EASE_START) / (122.0 - RESONANCE_LEVEL_EASE_START)) ** 2 : 0.0
    -20.0 * RESONANCE_LEVEL_EXPONENT * Math.log10(resonance_k(RESONANCE_CURVE_START) / resonance_k(r)) -  # Q = 1 / k
      RESONANCE_LEVEL_EASE_DB * ease
  else
    0.0
  end
end

def filter_table_entries(name, fraction_bits)
  controller_values_with_guard(FILTER_TABLE_LENGTH).each_with_index.map do |controller_value, index|
    value = yield(controller_value)
    raise "#{name}[#{index}] out of range" if value.abs >= (2 ** (31 - fraction_bits))
    (value * (1 << fraction_bits)).round
  end
end

def write_filter_table(file, name, comment, fraction_bits, &block)
  entries = filter_table_entries(name, fraction_bits, &block)
  file.print("// #{comment}\n")
  # Not const, so that the small tables are placed in the SRAM, not in the flash
  write_array(file, "int32_t #{name}[FILTER_TABLE_LENGTH]", entries, per_line: 8, format: "%+11d")
end

write_header("pra32-u2-filter-table.h") do |file|
  g_entries = filter_table_entries("g", FILTER_G_FRACTION_BITS) do |controller_value|
    g = cutoff_g(controller_value)
    printf("cutoff: %3d, f_0: %9.3f, g: %9.6f\n", controller_value, cutoff_f_0(controller_value), g)
    g
  end

  # The filter multiplies this by t * 5, so that t needs no division
  self_osc_entries = filter_table_entries("kappa / g / 5", FILTER_TABLE_FRACTION_BITS) do |controller_value|
    h = SELF_OSC_KAPPA / cutoff_g(controller_value) / 5.0
    printf("cutoff: %3d, kappa / g / 5: %9.6f\n", controller_value, h)
    h
  end

  # The filter scales the Resonance above 122 by this
  self_osc_weight_entries = filter_table_entries("self-oscillation weight", FILTER_TABLE_FRACTION_BITS) do |controller_value|
    w = self_osc_weight(controller_value)
    printf("cutoff: %3d, self-oscillation weight: %9.6f\n", controller_value, w)
    w
  end

  # The three by the cutoff in a row each (FILTER_CUTOFF_TABLE_WIDTH), so that one index and one fraction serve them all
  file.print("// By the cutoff: g = tan(pi * f_0 / f_s), kappa / g / 5, and the weight of the self-oscillation (1 .. 0)\n")
  write_array(file, "int32_t g_filter_cutoff_table[FILTER_TABLE_LENGTH * FILTER_CUTOFF_TABLE_WIDTH]",
              g_entries.zip(self_osc_entries, self_osc_weight_entries).flatten, per_line: 3, format: "%+11d")

  # k = 1 / Q, the damping of the ZDF/TPT State Variable Filter
  write_filter_table(file, "g_filter_k_table", "k = 1 / Q", FILTER_TABLE_FRACTION_BITS) do |controller_value|
    k = resonance_k(controller_value)
    printf("reso  : %3d, q  : %9.3f, k: %9.6f\n", controller_value, (k > 0.0) ? 1.0 / k : Float::INFINITY, k)
    k
  end

  # The output level by the Resonance (after the self-oscillation's fade at a high cutoff),
  # in Q16: 1.0 up to 96, where the Presets are, and lower above it, so that a sound
  # at a high Resonance (the harmonic near the cutoff, and the self-oscillation from 123) is
  # about as loud as one at 96, while the loop, and so how readily the self-oscillation
  # starts and holds against the input, stays as it was (see RESONANCE_LEVEL_POINTS)
  write_filter_table(file, "g_filter_resonance_level_table", "Output level by the Resonance, Q16", 16) do |controller_value|
    db = resonance_level_db(controller_value)
    level = 10.0 ** (db / 20.0)
    printf("reso  : %3d, level: %9.4f (%5.1f dB)\n", controller_value, level, db)
    level
  end

  # The gain of the Filter Drive and the Distortion Drive, 2^(value / 24): 1.0 at 0, 4.0 at 48,
  # 32.0 at 120, and 39.2 at 127 (6 dB every 24 values), in Q16
  write_filter_table(file, "g_filter_drive_gain_table", "Drive gain = 2^(value / 24), Q16", 16) do |controller_value|
    gain = 2.0 ** (controller_value / 24.0)
    printf("drive : %3d, gain: %9.4f\n", controller_value, gain)
    gain
  end
end
