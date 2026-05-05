// Layout cache: hit/miss counts, invalidation.
#include <blinkie/cache.h>
#include <blinkie/constraint_space.h>
#include <blinkie/layout_algorithm.h>
#include <blinkie/node.h>

#include "check.h"

using namespace blinkie;

int main() {
  ComputedStyle s; s.display = Display::Block;
  s.width = LengthOrAuto::Fixed(LayoutUnit(100));
  Node root(s);
  root.AddChild(Node::Text("hello"));
  auto obj = BuildLayoutTree(root);

  auto cs = ConstraintSpaceBuilder(
      LogicalSize{LayoutUnit(100), LayoutUnit(100)}).Build();

  LayoutCache cache;

  // First call: miss.
  auto f1 = cache.Get(obj.get(), cs);
  BLINKIE_EXPECT(!f1);
  BLINKIE_EXPECT_EQ(cache.misses(), size_t{1});

  // Run layout, store.
  LayoutResult r = Layout(*obj, cs);
  cache.Put(obj.get(), cs, r.fragment);

  // Second call: hit.
  auto f2 = cache.Get(obj.get(), cs);
  BLINKIE_EXPECT(f2);
  BLINKIE_EXPECT_EQ(cache.hits(), size_t{1});

  // Different cs: miss.
  auto cs2 = ConstraintSpaceBuilder(
      LogicalSize{LayoutUnit(200), LayoutUnit(100)}).Build();
  auto f3 = cache.Get(obj.get(), cs2);
  BLINKIE_EXPECT(!f3);
  BLINKIE_EXPECT_EQ(cache.misses(), size_t{2});

  // Invalidate.
  cache.Invalidate(obj.get());
  auto f4 = cache.Get(obj.get(), cs);
  BLINKIE_EXPECT(!f4);

  return blinkie_test::report();
}
