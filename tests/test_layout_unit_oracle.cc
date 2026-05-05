// Oracle: 10000 random pairs vs double, allow within one fractional unit.
//
// This is the test that actually proves the implementation is reasonable.
// double has 52 bits of mantissa; LayoutUnit has 32 bits with 6 fractional.
// As long as both operands fit comfortably in int32 range, the oracle is
// exact and we expect zero error within 1/64.

#include <blinkie/layout_unit.h>

#include <cmath>
#include <cstdint>
#include <random>

#include "check.h"

using blinkie::LayoutUnit;

namespace {

// We sample raw values in a "safe" middle range so that addition and
// multiplication do not saturate spuriously. The implementation is tested
// for saturation in test_layout_unit.cc.
constexpr int32_t kSafeMin = -(1 << 22);
constexpr int32_t kSafeMax = (1 << 22) - 1;

double Snap(double v) {
  // Snap to LayoutUnit grid (1/64) toward zero, matching int->raw conversion.
  double scaled = v * LayoutUnit::kFractionalDenom;
  double snapped = std::trunc(scaled) / LayoutUnit::kFractionalDenom;
  return snapped;
}

}  // namespace

int main() {
  std::mt19937 rng(0xC0FFEE);
  std::uniform_int_distribution<int32_t> dist(kSafeMin, kSafeMax);

  for (int i = 0; i < 10000; ++i) {
    int32_t ra = dist(rng);
    int32_t rb = dist(rng);
    LayoutUnit a = LayoutUnit::FromRaw(ra);
    LayoutUnit b = LayoutUnit::FromRaw(rb);
    double da = a.ToDouble();
    double db = b.ToDouble();

    // Add.
    {
      double oracle = Snap(da + db);
      BLINKIE_EXPECT_EQ((a + b).ToDouble(), oracle);
    }
    // Sub.
    {
      double oracle = Snap(da - db);
      BLINKIE_EXPECT_EQ((a - b).ToDouble(), oracle);
    }
    // Mul by small int (kept small to avoid sat).
    {
      int s = (rb % 7);  // -6..+6
      double oracle = Snap(da * s);
      BLINKIE_EXPECT_EQ((a * s).ToDouble(), oracle);
    }
  }

  return blinkie_test::report();
}
