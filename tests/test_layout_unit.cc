// Basic LayoutUnit invariants.
#include <blp/layout_unit.h>

#include "check.h"

using blp::LayoutUnit;

int main() {
  // Construction and conversion.
  BLP_EXPECT_EQ(LayoutUnit().raw(), 0);
  BLP_EXPECT_EQ(LayoutUnit(0).ToInt(), 0);
  BLP_EXPECT_EQ(LayoutUnit(10).ToInt(), 10);
  BLP_EXPECT_EQ(LayoutUnit(-10).ToInt(), -10);

  // 1/64 granularity from float.
  BLP_EXPECT_EQ(LayoutUnit(0.5f).raw(), 32);
  BLP_EXPECT_EQ(LayoutUnit(0.25f).raw(), 16);
  BLP_EXPECT_EQ(LayoutUnit(-0.5f).raw(), -32);

  // Round half to even on float construction.
  BLP_EXPECT_EQ(LayoutUnit(1.0f / 128.0f).raw(), 0);   // 0.5/64 -> 0 (even)
  BLP_EXPECT_EQ(LayoutUnit(3.0f / 128.0f).raw(), 2);   // 1.5/64 -> 2 (even)

  // Arithmetic.
  LayoutUnit a(10);
  LayoutUnit b(20);
  BLP_EXPECT_EQ((a + b).ToInt(), 30);
  BLP_EXPECT_EQ((b - a).ToInt(), 10);
  BLP_EXPECT_EQ((-a).ToInt(), -10);
  BLP_EXPECT_EQ((a * 3).ToInt(), 30);
  BLP_EXPECT_EQ((LayoutUnit(10) / 2).ToInt(), 5);
  BLP_EXPECT_EQ((LayoutUnit(7) * LayoutUnit(2)).ToInt(), 14);
  BLP_EXPECT_EQ((LayoutUnit(10) / LayoutUnit(2)).ToInt(), 5);

  // Floor / Ceil / Round.
  BLP_EXPECT_EQ(LayoutUnit(2.25f).Floor(), 2);
  BLP_EXPECT_EQ(LayoutUnit(2.25f).Ceil(), 3);
  BLP_EXPECT_EQ(LayoutUnit(2.25f).Round(), 2);
  BLP_EXPECT_EQ(LayoutUnit(2.5f).Round(), 3);
  BLP_EXPECT_EQ(LayoutUnit(-2.25f).Floor(), -3);
  BLP_EXPECT_EQ(LayoutUnit(-2.25f).Ceil(), -2);
  BLP_EXPECT_EQ(LayoutUnit(-2.5f).Round(), -3);

  // Saturation.
  BLP_EXPECT_EQ(LayoutUnit::Max() + LayoutUnit(1), LayoutUnit::Max());
  BLP_EXPECT_EQ(LayoutUnit::Min() - LayoutUnit(1), LayoutUnit::Min());
  BLP_EXPECT_EQ(-LayoutUnit::Min(), LayoutUnit::Max());

  // Comparison and ordering (default <=>).
  BLP_EXPECT(LayoutUnit(5) < LayoutUnit(6));
  BLP_EXPECT(LayoutUnit(5) <= LayoutUnit(5));
  BLP_EXPECT(LayoutUnit(5) == LayoutUnit(5));
  BLP_EXPECT(LayoutUnit(7) > LayoutUnit(6));

  // Division by zero saturates.
  BLP_EXPECT_EQ(LayoutUnit(1) / LayoutUnit(0), LayoutUnit::Max());
  BLP_EXPECT_EQ(LayoutUnit(-1) / LayoutUnit(0), LayoutUnit::Min());

  return blp_test::report();
}
