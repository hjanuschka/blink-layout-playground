// block_layout_algorithm.cc - the simplest LayoutNG-style algorithm.
// Stacks block-level children top-to-bottom, applies basic margin
// collapsing, computes container size, and emits a BoxFragment.
//
// Mirrors core/layout/block_layout_algorithm.cc at a tiny scale.

#include <blinkie/computed_style.h>
#include <blinkie/constraint_space.h>
#include <blinkie/geometry.h>
#include <blinkie/layout_algorithm.h>
#include <blinkie/layout_result.h>
#include <blinkie/node.h>
#include <blinkie/physical_fragment.h>

#include <algorithm>

namespace blinkie {

namespace {

// Resolve a logical size against an inline-size basis. Returns the resolved
// available size for a child, defaulting to the parent's available_size.
LayoutUnit ResolveInline(const LengthOrAuto& v, LayoutUnit basis,
                         LayoutUnit fallback) {
  LayoutUnit out;
  if (v.Resolve(basis, out)) return out;
  return fallback;
}

LayoutUnit ResolveBlock(const LengthOrAuto& v, LayoutUnit basis,
                        LayoutUnit fallback) {
  LayoutUnit out;
  if (v.Resolve(basis, out)) return out;
  return fallback;
}

LayoutUnit ResolveMargin(const LengthOrAuto& v, LayoutUnit basis) {
  LayoutUnit out;
  if (v.Resolve(basis, out)) return out;
  return LayoutUnit(0);  // 'auto' margins resolve to 0 in non-flex block flow
                          // for our minimal engine.
}

}  // namespace

LayoutResult LayoutBlock(const LayoutObject& root, const ConstraintSpace& cs);
LayoutResult LayoutInline(const LayoutObject& root, const ConstraintSpace& cs);

LayoutResult LayoutBlock(const LayoutObject& root, const ConstraintSpace& cs) {
  const ComputedStyle& s = root.style();

  // Resolve container size.
  LayoutUnit avail_inline = cs.available_size.inline_size;
  LayoutUnit avail_block = cs.available_size.block_size;
  LayoutUnit container_inline = ResolveInline(s.width, avail_inline, avail_inline);

  // Padding (block axis used; inline padding shrinks child available_size).
  LayoutUnit pad_is = ResolveMargin(s.padding_inline_start, avail_inline);
  LayoutUnit pad_ie = ResolveMargin(s.padding_inline_end, avail_inline);
  LayoutUnit pad_bs = ResolveMargin(s.padding_block_start, avail_inline);
  LayoutUnit pad_be = ResolveMargin(s.padding_block_end, avail_inline);
  LayoutUnit content_inline = container_inline - pad_is - pad_ie;
  if (content_inline < LayoutUnit(0)) content_inline = LayoutUnit(0);

  std::vector<std::shared_ptr<const PhysicalFragment>> child_fragments;

  // Margin collapsing tracker. We collapse adjacent block-axis margins by
  // taking the maximum of positives plus the minimum of negatives.
  LayoutUnit pending_pos_margin = LayoutUnit(0);
  LayoutUnit pending_neg_margin = LayoutUnit(0);
  auto collapse = [](LayoutUnit a, LayoutUnit b) {
    return a > b ? a : b;
  };

  LayoutUnit cursor_block = pad_bs;

  // Lay out each child in source order.
  for (const auto& child_obj : root.children()) {
    const ComputedStyle& cs_child = child_obj->style();

    // Build child constraint space.
    LogicalSize child_avail{content_inline,
                             avail_block - cursor_block};
    if (child_avail.block_size < LayoutUnit(0))
      child_avail.block_size = LayoutUnit(0);
    ConstraintSpace child_cs =
        ConstraintSpaceBuilder(child_avail)
            .Percentage({content_inline, cs.percentage_size.block_size})
            .Writing(cs.writing_mode)
            .Dir(cs.direction)
            .Build();

    // Margin collapsing - upper margin contribution.
    LayoutUnit m_top = ResolveMargin(cs_child.margin_block_start, content_inline);
    if (m_top >= LayoutUnit(0)) {
      pending_pos_margin = collapse(pending_pos_margin, m_top);
    } else {
      pending_neg_margin = pending_neg_margin < m_top ? pending_neg_margin : m_top;
    }
    cursor_block += pending_pos_margin + pending_neg_margin;
    pending_pos_margin = LayoutUnit(0);
    pending_neg_margin = LayoutUnit(0);

    // Run the child's algorithm.
    LayoutResult child_res = Layout(*child_obj, child_cs);
    PhysicalSize child_size = child_res.fragment->size();
    LayoutUnit child_block_size =
        IsHorizontalWritingMode(cs.writing_mode) ? child_size.height
                                                 : child_size.width;

    // Place the child. We treat the container as horizontal-tb for
    // simplicity in the placement; the writing-mode converter would map
    // logical->physical otherwise.
    LayoutUnit m_left = ResolveMargin(cs_child.margin_inline_start, content_inline);
    PhysicalOffset child_offset{pad_is + m_left, cursor_block};

    auto repositioned = std::make_shared<PhysicalFragment>(
        child_res.fragment->kind(), child_size, child_offset,
        std::vector(child_res.fragment->children().begin(),
                    child_res.fragment->children().end()),
        std::string(child_res.fragment->text()),
        child_res.fragment->bold());
    child_fragments.push_back(std::move(repositioned));

    cursor_block += child_block_size;

    // Lower margin contribution becomes the next pending margin.
    LayoutUnit m_bottom =
        ResolveMargin(cs_child.margin_block_end, content_inline);
    if (m_bottom >= LayoutUnit(0))
      pending_pos_margin = m_bottom;
    else
      pending_neg_margin = m_bottom;
  }

  // Flush trailing pending margin (no collapsing through this container's
  // bottom padding for the demo).
  cursor_block += pending_pos_margin + pending_neg_margin;
  cursor_block += pad_be;

  // Resolve container block-size.
  LayoutUnit container_block = ResolveBlock(s.height, avail_block, cursor_block);
  if (s.height.tag == LengthOrAuto::Tag::Auto) container_block = cursor_block;

  PhysicalSize container_phys{container_inline, container_block};

  BoxFragmentBuilder fb(container_phys);
  for (auto& f : child_fragments) fb.AddChild(f);
  return LayoutResult{fb.Build()};
}

}  // namespace blinkie
