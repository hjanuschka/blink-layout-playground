// Paint a fragment tree to ASCII; verify text and bold cells.
#include <blinkie/ascii_paint.h>
#include <blinkie/constraint_space.h>
#include <blinkie/layout_algorithm.h>
#include <blinkie/node.h>

#include <sstream>

#include "check.h"

using namespace blinkie;

int main() {
  // Two-line page: "hi" then "x WORD".
  ComputedStyle s;
  s.display = Display::Block;
  s.width = LengthOrAuto::Fixed(LayoutUnit(80));
  Node root(s);

  ComputedStyle b;
  b.display = Display::Block;
  auto p1 = std::make_unique<Node>(b);
  p1->AddChild(Node::Text("hi"));
  root.AddChild(std::move(p1));

  auto p2 = std::make_unique<Node>(b);
  p2->AddChild(Node::Text("x"));
  ComputedStyle ib;
  ib.display = Display::Inline;
  ib.bold = true;
  auto bold = std::make_unique<Node>(ib);
  bold->AddChild(Node::Text("WORD"));
  p2->AddChild(std::move(bold));
  root.AddChild(std::move(p2));

  auto obj = BuildLayoutTree(root);
  auto cs = ConstraintSpaceBuilder(
      LogicalSize{LayoutUnit(80), LayoutUnit(200)}).Build();
  LayoutResult r = Layout(*obj, cs);

  AsciiCanvas canvas(20, 6);
  PaintFragment(*r.fragment, canvas, /*cell_w=*/8, /*cell_h=*/16);

  std::ostringstream os;
  canvas.RenderPlain(os);
  std::string out = os.str();
  // The text "hi" must appear on the canvas.
  BLINKIE_EXPECT(out.find("hi") != std::string::npos);
  BLINKIE_EXPECT(out.find("WORD") != std::string::npos);

  // Bold flag must be set on the cells where WORD was drawn.
  // We do a coarse search: count bold cells in any row.
  int bold_cells = 0;
  for (int y = 0; y < canvas.rows(); ++y)
    for (int x = 0; x < canvas.cols(); ++x)
      if (canvas.BoldAt(x, y)) ++bold_cells;
  BLINKIE_EXPECT_EQ(bold_cells, 4);  // "WORD" is 4 cells, all bold

  return blinkie_test::report();
}
