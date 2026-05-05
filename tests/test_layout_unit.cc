// Basic LayoutUnit invariants.
#include <blinkie/layout_unit.h>

#include "check.h"

using blinkie::LayoutUnit;

int main() {
  // Construction and conversion.
  BLINKIE_EXPECT_EQ(LayoutUnit().raw(), 0);
  BLINKIE_EXPECT_EQ(LayoutUnit(0).ToInt(), 0);
  BLINKIE_EXPECT_EQ(LayoutUnit(10).ToInt(), 10);
  BLINKIE_EXPECT_EQ(LayoutUnit(-10).ToInt(), -10);

  // 1/64 granularity from float.
  BLINKIE_EXPECT_EQ(LayoutUnit(0.5f).raw(), 32);
  BLINKIE_EXPECT_EQ(LayoutUnit(0.25f).raw(), 16);
  BLINKIE_EXPECT_EQ(LayoutUnit(-0.5f).raw(), -32);

  // Round half to even on float construction.
  BLINKIE_EXPECT_EQ(LayoutUnit(1.0f / 128.0f).raw(), 0);   // 0.5/64 -> 0 (even)
  BLINKIE_EXPECT_EQ(LayoutUnit(3.0f / 128.0f).raw(), 2);   // 1.5/64 -> 2 (even)

  // Arithmetic.
  LayoutUnit a(10);
  LayoutUnit b(20);
  BLINKIE_EXPECT_EQ((a + b).ToInt(), 30);
  BLINKIE_EXPECT_EQ((b - a).ToInt(), 10);
  BLINKIE_EXPECT_EQ((-a).ToInt(), -10);
  BLINKIE_EXPECT_EQ((a * 3).ToInt(), 30);
  BLINKIE_EXPECT_EQ((LayoutUnit(10) / 2).ToInt(), 5);
  BLINKIE_EXPECT_EQ((LayoutUnit(7) * LayoutUnit(2)).ToInt(), 14);
  BLINKIE_EXPECT_EQ((LayoutUnit(10) / LayoutUnit(2)).ToInt(), 5);

  // Floor / Ceil / Round.
  BLINKIE_EXPECT_EQ(LayoutUnit(2.25f).Floor(), 2);
  BLINKIE_EXPECT_EQ(LayoutUnit(2.25f).Ceil(), 3);
  BLINKIE_EXPECT_EQ(LayoutUnit(2.25f).Round(), 2);
  BLINKIE_EXPECT_EQ(LayoutUnit(2.5f).Round(), 3);
  BLINKIE_EXPECT_EQ(LayoutUnit(-2.25f).Floor(), -3);
  BLINKIE_EXPECT_EQ(LayoutUnit(-2.25f).Ceil(), -2);
  BLINKIE_EXPECT_EQ(LayoutUnit(-2.5f).Round(), -3);

  // Saturation.
  BLINKIE_EXPECT_EQ(LayoutUnit::Max() + LayoutUnit(1), LayoutUnit::Max());
  BLINKIE_EXPECT_EQ(LayoutUnit::Min() - LayoutUnit(1), LayoutUnit::Min());
  BLINKIE_EXPECT_EQ(-LayoutUnit::Min(), LayoutUnit::Max());

  // Comparison and ordering (default <=>).
  BLINKIE_EXPECT(LayoutUnit(5) < LayoutUnit(6));
  BLINKIE_EXPECT(LayoutUnit(5) <= LayoutUnit(5));
  BLINKIE_EXPECT(LayoutUnit(5) == LayoutUnit(5));
  BLINKIE_EXPECT(LayoutUnit(7) > LayoutUnit(6));

  // Division by zero saturates.
  BLINKIE_EXPECT_EQ(LayoutUnit(1) / LayoutUnit(0), LayoutUnit::Max());
  BLINKIE_EXPECT_EQ(LayoutUnit(-1) / LayoutUnit(0), LayoutUnit::Min());

  return blinkie_test::report();
}
