// Block layout: stacking, padding, margin collapsing.
#include <blinkie/constraint_space.h>
#include <blinkie/layout_algorithm.h>
#include <blinkie/node.h>

#include "check.h"

using namespace blinkie;

int main() {
  // Three text lines stacked vertically with default line-height=16.
  ComputedStyle s;
  s.width = LengthOrAuto::Fixed(LayoutUnit(200));
  Node root(s);

  ComputedStyle b;
  b.display = Display::Block;
  for (int i = 0; i < 3; ++i) {
    auto blk = std::make_unique<Node>(b);
    blk->AddChild(Node::Text("hello"));
    root.AddChild(std::move(blk));
  }

  auto obj = BuildLayoutTree(root);
  auto cs = ConstraintSpaceBuilder(
      LogicalSize{LayoutUnit(200), LayoutUnit(200)}).Build();
  LayoutResult r = Layout(*obj, cs);

  BLINKIE_EXPECT_EQ(r.fragment->size().width.ToInt(), 200);
  BLINKIE_EXPECT_EQ(r.fragment->size().height.ToInt(), 48);  // 3 * 16
  BLINKIE_EXPECT_EQ(r.fragment->children().size(), size_t{3});

  // Children stacked top-to-bottom.
  BLINKIE_EXPECT_EQ(r.fragment->children()[0]->offset().top.ToInt(), 0);
  BLINKIE_EXPECT_EQ(r.fragment->children()[1]->offset().top.ToInt(), 16);
  BLINKIE_EXPECT_EQ(r.fragment->children()[2]->offset().top.ToInt(), 32);

  // Margin collapsing: two siblings with margins 10 (bottom) and 20 (top)
  // should collapse to 20 between them.
  {
    ComputedStyle s2;
    Node root2(s2);
    ComputedStyle a;
    a.display = Display::Block;
    a.margin_block_end = LengthOrAuto::Fixed(LayoutUnit(10));
    auto first = std::make_unique<Node>(a);
    first->AddChild(Node::Text("a"));
    root2.AddChild(std::move(first));

    ComputedStyle c;
    c.display = Display::Block;
    c.margin_block_start = LengthOrAuto::Fixed(LayoutUnit(20));
    auto second = std::make_unique<Node>(c);
    second->AddChild(Node::Text("b"));
    root2.AddChild(std::move(second));

    auto obj2 = BuildLayoutTree(root2);
    auto cs2 = ConstraintSpaceBuilder(
        LogicalSize{LayoutUnit(200), LayoutUnit(200)}).Build();
    LayoutResult r2 = Layout(*obj2, cs2);
    BLINKIE_EXPECT_EQ(r2.fragment->children().size(), size_t{2});
    // First at 0, second at 0 + 16 + max(10, 20) = 36.
    BLINKIE_EXPECT_EQ(r2.fragment->children()[0]->offset().top.ToInt(), 0);
    BLINKIE_EXPECT_EQ(r2.fragment->children()[1]->offset().top.ToInt(), 36);
  }

  return blinkie_test::report();
}
