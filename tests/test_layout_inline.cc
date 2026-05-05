// Inline layout: greedy line breaking, bold propagation.
#include <blinkie/constraint_space.h>
#include <blinkie/layout_algorithm.h>
#include <blinkie/node.h>

#include "check.h"

using namespace blinkie;

int main() {
  // "one two three four" with char_width=8, available=16*8=128 px.
  // 'one'(3) + ' ' + 'two'(3) = 7 chars = 56 px -> fits.
  // + ' ' + 'three'(5) = 13 chars = 104 -> fits.
  // + ' ' + 'four'(4) = 18 chars = 144 -> overflow, break.
  // Line 1: "one two three" (13 chars, 104 px)
  // Line 2: "four" (4 chars, 32 px)
  ComputedStyle s;
  s.display = Display::Block;
  Node root(s);
  root.AddChild(Node::Text("one two three four"));

  auto obj = BuildLayoutTree(root);
  auto cs = ConstraintSpaceBuilder(
      LogicalSize{LayoutUnit(128), LayoutUnit(200)}).Build();
  LayoutResult r = Layout(*obj, cs);

  // Two LineBox children.
  BLINKIE_EXPECT_EQ(r.fragment->children().size(), size_t{2});
  BLINKIE_EXPECT_EQ(r.fragment->children()[0]->kind(),
                    PhysicalFragment::Kind::LineBox);
  BLINKIE_EXPECT_EQ(r.fragment->children()[0]->children().size(), size_t{3});
  BLINKIE_EXPECT_EQ(r.fragment->children()[1]->children().size(), size_t{1});

  // Bold propagation: <span style="bold">word</span>
  {
    ComputedStyle s2;
    s2.display = Display::Block;
    Node r2(s2);
    ComputedStyle bold_inline;
    bold_inline.display = Display::Inline;
    bold_inline.bold = true;
    auto bold_span = std::make_unique<Node>(bold_inline);
    bold_span->AddChild(Node::Text("WORD"));
    r2.AddChild(Node::Text("hi"));
    r2.AddChild(std::move(bold_span));

    auto obj2 = BuildLayoutTree(r2);
    auto cs2 = ConstraintSpaceBuilder(
        LogicalSize{LayoutUnit(200), LayoutUnit(200)}).Build();
    LayoutResult r3 = Layout(*obj2, cs2);
    // First line, two text fragments. Second one ("WORD") must be bold.
    BLINKIE_EXPECT(r3.fragment->children().size() >= 1);
    auto& line = r3.fragment->children()[0];
    BLINKIE_EXPECT_EQ(line->children().size(), size_t{2});
    BLINKIE_EXPECT(!line->children()[0]->bold());
    BLINKIE_EXPECT(line->children()[1]->bold());
    BLINKIE_EXPECT_EQ(line->children()[1]->text(), std::string("WORD"));
  }

  return blinkie_test::report();
}
