# M6 - The simplest layout algorithm there is

Block layout is the foundation of every other layout mode. Once you
understand it, flex and grid become "block layout, but with a twist on
sizing" and "block layout, but with a 2D placer". This post walks the
200-line block algorithm that powers blinkie's demo and shows you the
margin-collapsing dance that catches every new contributor.

## What it does

The block algorithm takes a node and a constraint space. It returns a
layout result: a fragment containing one fragment per in-flow child,
sized and positioned for the writing mode of the container.

Roughly:

1. Resolve the container's inline-size from `style.width` against the
   constraint space's available inline-size.
2. Compute padding from style; subtract from the child available
   inline-size.
3. For each in-flow child, in source order:
   1. Build a child constraint space.
   2. Recurse: lay out the child, get its fragment.
   3. Apply margin collapsing on the block axis.
   4. Place the child fragment at the current cursor position.
   5. Advance the cursor by the child's block-size.
4. Resolve the container's block-size: explicit if specified, else
   accumulated.
5. Build a `BoxFragment` containing all the placed children.

That is the whole shape. Here is how it actually reads:

```cpp
LayoutResult LayoutBlock(const LayoutObject& root, const ConstraintSpace& cs) {
  const ComputedStyle& s = root.style();
  LayoutUnit avail_inline = cs.available_size.inline_size;
  LayoutUnit avail_block  = cs.available_size.block_size;
  LayoutUnit container_inline = ResolveInline(s.width, avail_inline, avail_inline);

  LayoutUnit pad_is = ResolveMargin(s.padding_inline_start, avail_inline);
  // ...
  LayoutUnit content_inline = container_inline - pad_is - pad_ie;

  std::vector<std::shared_ptr<const PhysicalFragment>> child_fragments;
  LayoutUnit pending_pos_margin(0), pending_neg_margin(0);
  LayoutUnit cursor_block = pad_bs;

  for (const auto& child_obj : root.children()) {
    // ... build child CS, run Layout, place, collapse margins, advance.
  }

  LayoutUnit container_block = (s.height.tag == LengthOrAuto::Tag::Auto)
      ? cursor_block + pad_be
      : ResolveBlock(s.height, avail_block, cursor_block);
  return LayoutResult{BoxFragmentBuilder({container_inline, container_block})
      .AddChildren(child_fragments).Build()};
}
```

Three resolutions, one loop, one builder. The loop does the work.

## Margin collapsing, gently

CSS 2.1 §8.3.1 specifies how adjacent block-axis margins combine:

> Two margins are adjoining if and only if they meet at a margin
> boundary with no separating padding or border or content.
> Two adjoining margins of the same sign collapse to the maximum.
> Two of different signs collapse to their sum.

The simplest case is two siblings. The bottom margin of sibling A and
the top margin of sibling B meet at a margin boundary with nothing
between them. They collapse. If A wants a 10px bottom margin and B
wants a 20px top margin, the actual gap is 20px, not 30px.

How do we implement that? The pattern is "pending margins":

```cpp
LayoutUnit pending_pos_margin(0);  // max of seen positive margins
LayoutUnit pending_neg_margin(0);  // min of seen negative margins

for (each child) {
  LayoutUnit m_top = ResolveMargin(child.margin_block_start, content_inline);
  if (m_top >= 0) pending_pos_margin = std::max(pending_pos_margin, m_top);
  else            pending_neg_margin = std::min(pending_neg_margin, m_top);

  cursor_block += pending_pos_margin + pending_neg_margin;
  pending_pos_margin = pending_neg_margin = LayoutUnit(0);

  // Lay out child at cursor_block.
  // After the child, accumulate its bottom margin as the next pending.
}
```

The cursor only advances when it's time to place a child, at which point
the pending positives and negatives are flushed in. After the child is
placed, the child's bottom margin becomes the new pending positive (or
negative), to be combined with the next sibling's top margin.

The negative-margin rule is "max of positives plus min of negatives". My
combinator is structurally a `max` over positives and a `min` over
negatives. That gives the same result by construction.

## The test

Two siblings with margins 10 (bottom) and 20 (top). They should sit
20px apart, not 30px:

```cpp
ComputedStyle s2;
Node root2(s2);
ComputedStyle a; a.display = Display::Block;
a.margin_block_end = LengthOrAuto::Fixed(LayoutUnit(10));
auto first = std::make_unique<Node>(a);
first->AddChild(Node::Text("a"));
root2.AddChild(std::move(first));

ComputedStyle c; c.display = Display::Block;
c.margin_block_start = LengthOrAuto::Fixed(LayoutUnit(20));
auto second = std::make_unique<Node>(c);
second->AddChild(Node::Text("b"));
root2.AddChild(std::move(second));

auto obj2 = BuildLayoutTree(root2);
LayoutResult r2 = Layout(*obj2, cs2);

BLINKIE_EXPECT_EQ(r2.fragment->children()[0]->offset().top.ToInt(), 0);
BLINKIE_EXPECT_EQ(r2.fragment->children()[1]->offset().top.ToInt(), 36);
```

Second child at `0 + 16 (line-height) + max(10, 20)` = 36. If margin
collapsing is broken — if the implementation just adds the two margins
— the second child sits at 46. The test runs in CI on every push.

## What I deferred (intentionally)

Real margin collapsing has more cases:

- Through an empty block: a block with no padding, no border, no
  content, and small margins lets its top and bottom margins collapse
  through it.
- First/last child: a block's first child's top margin can collapse
  with the parent's top margin, escaping the parent's box.
- Inside a BFC root: when the parent establishes a new block formatting
  context, no margins escape.

Each case has a one- or two-line test in CSS 2.1 8.3.1. None of them
fit on one screen. M6's collapsing logic gets all the *simple* cases
right and is honest about not implementing the rest. The big trap is
that "simple" handles 90% of real pages, which lets you ship a layout
engine that looks right until somebody loads `display: flow-root` or
nests a margined heading inside a margined section.

## What I deferred (because flex eats it)

Flex layout's main-axis sizing is essentially "block sizing, but along
the inline axis, with grow/shrink redistribution". When M9 lands the
block algorithm here is going to be the reference — not because it is
correct, but because flex needs the same primitives applied
differently.

## What's next

M7: the immutable fragment tree that M6 produces, plus an ASCII paint
pass that lets you actually *see* the output.

[Next: M7 — Why painting walks fragments, not boxes &rarr;](m07-fragments.md)
