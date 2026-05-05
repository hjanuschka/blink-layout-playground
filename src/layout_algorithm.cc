// layout_algorithm.cc - top-level dispatch.

#include <blinkie/layout_algorithm.h>

namespace blinkie {

LayoutResult LayoutBlock(const LayoutObject& root, const ConstraintSpace& cs);
LayoutResult LayoutInline(const LayoutObject& root, const ConstraintSpace& cs);

namespace {

// A block container whose direct children are all inline-level produces a
// single inline formatting context. We detect that here and dispatch to the
// inline algorithm.
bool ChildrenAreAllInline(const LayoutObject& root) {
  if (root.children().empty()) return false;
  for (const auto& c : root.children()) {
    if (c->kind() == LayoutObject::Kind::BlockFlow) return false;
  }
  return true;
}

}  // namespace

LayoutResult Layout(const LayoutObject& root, const ConstraintSpace& cs) {
  if (root.kind() == LayoutObject::Kind::Text) {
    // Standalone text outside an inline context: zero-size fragment carrying
    // the text. Block layout above will convert it via inline aggregation.
    PhysicalSize size{
        LayoutUnit(static_cast<int>(root.node()->text().size())
                   * root.style().char_width.ToInt()),
        root.style().line_height};
    auto f = std::make_shared<PhysicalFragment>(
        PhysicalFragment::Kind::Text, size, PhysicalOffset{},
        std::vector<std::shared_ptr<const PhysicalFragment>>{},
        root.node()->text(), root.style().bold);
    return LayoutResult{f};
  }
  if (root.kind() == LayoutObject::Kind::BlockFlow &&
      ChildrenAreAllInline(root)) {
    return LayoutInline(root, cs);
  }
  return LayoutBlock(root, cs);
}

}  // namespace blinkie
