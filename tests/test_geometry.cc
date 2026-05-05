// Geometry conversions for all 4 mode/dir combos.
#include <blinkie/geometry.h>

#include "check.h"

using namespace blinkie;

int main() {
  PhysicalSize container{LayoutUnit(100), LayoutUnit(50)};

  LogicalRect r{
      LogicalOffset{LayoutUnit(10), LayoutUnit(20)},
      LogicalSize{LayoutUnit(30), LayoutUnit(40)}};

  // horizontal-tb + ltr: inline -> x at 10, block -> y at 20.
  {
    PhysicalRect p = ToPhysicalRect(r, container, WritingMode::HorizontalTb,
                                    TextDirection::Ltr);
    BLINKIE_EXPECT_EQ(p.offset.left.ToInt(), 10);
    BLINKIE_EXPECT_EQ(p.offset.top.ToInt(), 20);
    BLINKIE_EXPECT_EQ(p.size.width.ToInt(), 30);
    BLINKIE_EXPECT_EQ(p.size.height.ToInt(), 40);
  }
  // horizontal-tb + rtl: inline flips on x. Container width 100, inline-size 30.
  // x = 100 - 10 - 30 = 60.
  {
    PhysicalRect p = ToPhysicalRect(r, container, WritingMode::HorizontalTb,
                                    TextDirection::Rtl);
    BLINKIE_EXPECT_EQ(p.offset.left.ToInt(), 60);
    BLINKIE_EXPECT_EQ(p.offset.top.ToInt(), 20);
  }
  // vertical-rl + ltr: inline -> y, block -> x from right.
  // physical width = block_size = 40.
  // x = container.width - block_offset - phys_w = 100 - 20 - 40 = 40.
  // y = inline_offset = 10.
  {
    PhysicalRect p = ToPhysicalRect(r, container, WritingMode::VerticalRl,
                                    TextDirection::Ltr);
    BLINKIE_EXPECT_EQ(p.size.width.ToInt(), 40);
    BLINKIE_EXPECT_EQ(p.size.height.ToInt(), 30);
    BLINKIE_EXPECT_EQ(p.offset.left.ToInt(), 40);
    BLINKIE_EXPECT_EQ(p.offset.top.ToInt(), 10);
  }
  // vertical-lr + ltr: inline -> y, block -> x from left.
  // x = block_offset = 20. y = inline_offset = 10.
  {
    PhysicalRect p = ToPhysicalRect(r, container, WritingMode::VerticalLr,
                                    TextDirection::Ltr);
    BLINKIE_EXPECT_EQ(p.size.width.ToInt(), 40);
    BLINKIE_EXPECT_EQ(p.size.height.ToInt(), 30);
    BLINKIE_EXPECT_EQ(p.offset.left.ToInt(), 20);
    BLINKIE_EXPECT_EQ(p.offset.top.ToInt(), 10);
  }

  return blinkie_test::report();
}
