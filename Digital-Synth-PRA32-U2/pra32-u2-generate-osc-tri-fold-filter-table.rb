require_relative 'pra32-u2-generate-common'

# Osc 1 Tri: the half-band filter that takes the folded wave, 2x oversampled (96 kHz), back to the sampling rate:
# 15 taps, the center 0.5, the ones at the even distances from it 0, and the 4 at the odd distances (1, 3, 5, and 7),
# h(1) to h(4) on each side, so that H(w) = 0.5 + 2 * sum of h(i) * cos((2 i - 1) w) (H(w) + H(pi - w) = 1);
# the least squares of H(w) - 1 over the pass band up to TRI_FOLD_FILTER_PASS_HZ (and so of H(w) over the stop band
# from the sub-sampling rate / 2 - TRI_FOLD_FILTER_PASS_HZ up): about -0.1 dB at 18 kHz, -1 dB at 20 kHz,
# -6 dB at 24 kHz, and about -36 dB at the most from 29 kHz up (what folds back to 19 kHz and below)

TRI_FOLD_FILTER_BITS = 15
TRI_FOLD_FILTER_TAPS = 4
TRI_FOLD_FILTER_PASS_HZ = 19000.0
SUB_SAMPLING_RATE = SAMPLING_RATE * 2

# The normal equations of the least squares (by the trapezoidal rule, 4000 steps), solved by the Gaussian elimination
steps = 4000
w_pass = 2.0 * Math::PI * TRI_FOLD_FILTER_PASS_HZ / SUB_SAMPLING_RATE
ws = (0..steps).map { |k| w_pass * k / steps }
trapezoid = ->(f) { (0...steps).sum { |k| (f.(ws[k]) + f.(ws[k + 1])) / 2.0 } * (w_pass / steps) }
basis = (1..TRI_FOLD_FILTER_TAPS).map { |i| ->(w) { Math.cos((2 * i - 1) * w) } }
a = basis.map { |bi| basis.map { |bj| trapezoid.(->(w) { bi.(w) * bj.(w) }) } }
b = basis.map { |bi| trapezoid.(->(w) { 0.5 * bi.(w) }) }
n = TRI_FOLD_FILTER_TAPS
(0...n).each do |col|
  pivot = (col...n).max_by { |row| a[row][col].abs }
  a[col], a[pivot] = a[pivot], a[col]
  b[col], b[pivot] = b[pivot], b[col]
  ((col + 1)...n).each do |row|
    r = a[row][col] / a[col][col]
    (col...n).each { |k| a[row][k] -= r * a[col][k] }
    b[row] -= r * b[col]
  end
end
u = Array.new(n, 0.0)
(n - 1).downto(0) { |row| u[row] = (b[row] - ((row + 1)...n).sum { |k| a[row][k] * u[k] }) / a[row][row] }

write_header("pra32-u2-osc-tri-fold-filter-table.h") do |file|
  file.print("const uint8_t TRI_FOLD_FILTER_BITS = #{TRI_FOLD_FILTER_BITS};\n\n")
  coefs = u.map { |ui| (ui / 2.0 * (1 << TRI_FOLD_FILTER_BITS)).round }
  write_array(file, "const int32_t g_osc_tri_fold_filter_table[#{TRI_FOLD_FILTER_TAPS}]", coefs, per_line: 4, format: "%+6d")
end
