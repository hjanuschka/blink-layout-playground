// blinkie_demo.cc - tiny end-to-end demo. Builds a Node tree
// programmatically (no HTML parser), runs layout, paints the resulting
// fragment tree to ASCII (or ANSI, with --ansi).
//
//   blinkie_demo               # plain ASCII output
//   blinkie_demo --ansi        # ANSI bold for bold text
//   blinkie_demo --tree        # also print the layout tree
//   blinkie_demo --frag        # also dump the fragment tree
//
// This is the engine's "render a bold word" proof.

#include <blinkie/ascii_paint.h>
#include <blinkie/constraint_space.h>
#include <blinkie/layout_algorithm.h>
#include <blinkie/node.h>

#include <cstring>
#include <iostream>
#include <memory>
#include <string>

using namespace blinkie;

namespace {

void DumpFragment(const PhysicalFragment& f, std::ostream& os, int depth) {
  for (int i = 0; i < depth; ++i) os << "  ";
  switch (f.kind()) {
    case PhysicalFragment::Kind::Box:     os << "Box";     break;
    case PhysicalFragment::Kind::LineBox: os << "LineBox"; break;
    case PhysicalFragment::Kind::Text:    os << "Text(\"" << f.text() << "\""
                                            << (f.bold() ? ", bold" : "") << ")";
                                          break;
  }
  os << " size=" << f.size() << " offset=" << f.offset() << "\n";
  for (const auto& c : f.children()) DumpFragment(*c, os, depth + 1);
}

std::unique_ptr<Node> BuildSamplePage() {
  // <div style="display:block; padding:8 16; line-height:16; char-width:8;
  //              width:480px">
  //   <div>Hello, layout.</div>
  //   <div>This <b>word</b> is bold.</div>
  //   <div>The engine renders both.</div>
  // </div>
  ComputedStyle root_s;
  root_s.display = Display::Block;
  root_s.width = LengthOrAuto::Fixed(LayoutUnit(480));
  root_s.padding_inline_start = LengthOrAuto::Fixed(LayoutUnit(16));
  root_s.padding_inline_end   = LengthOrAuto::Fixed(LayoutUnit(16));
  root_s.padding_block_start  = LengthOrAuto::Fixed(LayoutUnit(8));
  root_s.padding_block_end    = LengthOrAuto::Fixed(LayoutUnit(8));
  auto root = std::make_unique<Node>(root_s);

  auto add_block = [&](const std::string& prelude, const std::string& bold,
                       const std::string& post) {
    ComputedStyle s;
    s.display = Display::Block;
    s.margin_block_end = LengthOrAuto::Fixed(LayoutUnit(8));
    auto block = std::make_unique<Node>(s);
    block->AddChild(Node::Text(prelude, /*bold=*/false));
    if (!bold.empty()) block->AddChild(Node::Text(bold, /*bold=*/true));
    if (!post.empty()) block->AddChild(Node::Text(post, /*bold=*/false));
    root->AddChild(std::move(block));
  };

  add_block("Hello, layout.", "", "");
  add_block("This", "word", "is bold.");
  add_block("The engine renders both.", "", "");
  return root;
}

}  // namespace

int main(int argc, char** argv) {
  bool ansi = false;
  bool dump_tree = false;
  bool dump_frag = false;
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--ansi") == 0) ansi = true;
    else if (std::strcmp(argv[i], "--tree") == 0) dump_tree = true;
    else if (std::strcmp(argv[i], "--frag") == 0) dump_frag = true;
  }

  auto root_node = BuildSamplePage();
  auto root_obj = BuildLayoutTree(*root_node);

  if (dump_tree) {
    std::cout << "--- layout tree ---\n";
    DumpTree(*root_obj, std::cout);
    std::cout << "\n";
  }

  ConstraintSpace cs =
      ConstraintSpaceBuilder(LogicalSize{LayoutUnit(480), LayoutUnit(200)})
          .Build();
  LayoutResult result = Layout(*root_obj, cs);

  if (dump_frag) {
    std::cout << "--- fragment tree ---\n";
    DumpFragment(*result.fragment, std::cout, 0);
    std::cout << "\n";
  }

  // 1 char cell = 8x16 CSS px.
  AsciiCanvas canvas(60, 12);
  PaintFragment(*result.fragment, canvas, /*cell_w=*/8, /*cell_h=*/16);
  if (ansi) canvas.RenderAnsi(std::cout);
  else      canvas.RenderPlain(std::cout);
  return 0;
}
