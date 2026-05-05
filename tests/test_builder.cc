// LayoutObject tree builder + anonymous box generation.
#include <blinkie/node.h>

#include <sstream>

#include "check.h"

using namespace blinkie;

int main() {
  // Mixed: a block container with [inline, inline, block, inline, inline].
  // Expected layout-tree shape:
  //   BlockFlow
  //     AnonymousBlock
  //       Text("a")
  //       Text("b")
  //     BlockFlow
  //       Text("c")
  //     AnonymousBlock
  //       Text("d")
  //       Text("e")
  ComputedStyle root_s;
  Node root(root_s);
  root.AddChild(Node::Text("a"));
  root.AddChild(Node::Text("b"));
  ComputedStyle blk;
  blk.display = Display::Block;
  auto inner = std::make_unique<Node>(blk);
  inner->AddChild(Node::Text("c"));
  root.AddChild(std::move(inner));
  root.AddChild(Node::Text("d"));
  root.AddChild(Node::Text("e"));

  auto tree = BuildLayoutTree(root);
  std::ostringstream os;
  DumpTree(*tree, os);
  std::string s = os.str();

  // First child of root must be an AnonymousBlock.
  BLINKIE_EXPECT(s.find("AnonymousBlock\n") != std::string::npos);
  BLINKIE_EXPECT(s.find("BlockFlow\n  AnonymousBlock\n") != std::string::npos);
  // Three child rows in the dump.
  size_t anon_count = 0, pos = 0;
  while ((pos = s.find("AnonymousBlock", pos)) != std::string::npos) {
    ++anon_count; ++pos;
  }
  BLINKIE_EXPECT_EQ(anon_count, size_t{2});

  // Pure-inline container: no anonymous wrapping.
  {
    ComputedStyle s2;
    Node r(s2);
    r.AddChild(Node::Text("x"));
    r.AddChild(Node::Text("y"));
    auto t = BuildLayoutTree(r);
    std::ostringstream os2;
    DumpTree(*t, os2);
    BLINKIE_EXPECT(os2.str().find("AnonymousBlock") == std::string::npos);
  }

  return blinkie_test::report();
}
