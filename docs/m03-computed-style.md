# M3 - The smallest ComputedStyle that works

`ComputedStyle` in Blink is a 1500-line class with hundreds of
properties. It models every CSS property that can be set on an element.
Mine is a struct with twelve fields. This post is about which twelve
and why.

## The principle: pull, don't push

Blink's `ComputedStyle` is the result of style resolution: the parser
produces declarations, the cascade picks winners, inheritance fills
gaps, and the computed result is frozen for the layout phase. Layout
reads it, never writes it.

That is the only contract M3 needs to honor. There is no parser, no
cascade, no inheritance — the demo builds Node trees programmatically.
A field exists in `ComputedStyle` if a downstream algorithm in this
engine is going to read it, and not before.

So I started by listing what M6 (block layout) and M8 (inline
layout) need, then walked through the list field by field.

## The fields

```cpp
struct ComputedStyle {
  Display display = Display::Block;
  WritingMode writing_mode = WritingMode::HorizontalTb;
  TextDirection direction = TextDirection::Ltr;

  LengthOrAuto width = LengthOrAuto::Auto();
  LengthOrAuto height = LengthOrAuto::Auto();

  LengthOrAuto margin_inline_start;
  LengthOrAuto margin_inline_end;
  LengthOrAuto margin_block_start;
  LengthOrAuto margin_block_end;

  LengthOrAuto padding_inline_start;
  LengthOrAuto padding_inline_end;
  LengthOrAuto padding_block_start;
  LengthOrAuto padding_block_end;

  LayoutUnit line_height = LayoutUnit(16);
  LayoutUnit char_width = LayoutUnit(8);
  bool bold = false;
};
```

Twelve interesting fields, plus `Display`/`WritingMode`/`TextDirection`
enums. A few notes on each cluster.

**Display**: `Block`, `Inline`, `InlineBlock`, `None`. That is the
minimum required to dispatch to the right layout algorithm and to
generate anonymous boxes. Flex, grid, table, contents — all left out.
When the engine grows to M9 (flex), I will add `Flex` to this enum and
handle it in the dispatcher.

**Writing mode + direction**: see M2. These two fields determine every
inline-vs-block axis decision in the engine.

**Width and height**: as `LengthOrAuto`, a tiny tagged union with
`Auto`, fixed `length`, and `percent`. Real CSS has `min-content`,
`max-content`, `fit-content`, calc(), and named things. Mine has three
cases. When intrinsic sizing matters (it doesn't until later phases),
this gets a fourth case.

**Margins and padding**: logical edges, not physical. `inline_start`,
`inline_end`, `block_start`, `block_end`. A flex CL that hard-codes
`margin_left` is broken in vertical-rl; mine cannot make that mistake
because the field doesn't exist.

**Line-height and char-width**: this is the M3-only fudge. Real Blink
gets these from font metrics, which require a font loader, font
fallback, and shaping — a stack I am not building. The demo uses a
single 8x16 monospace font, so I store the metrics as fixed values on
`ComputedStyle`. The `char_width` field doubles as glyph advance.

**Bold**: one bit. The inline algorithm propagates it through
descendants. The paint pass treats bold cells specially.

## The percent-resolution helper

`LengthOrAuto::Resolve` is the only logic on the type:

```cpp
bool Resolve(LayoutUnit basis, LayoutUnit& out) const {
  switch (tag) {
    case Tag::Auto:    return false;
    case Tag::Length:  out = length;                                       return true;
    case Tag::Percent: out = LayoutUnit(basis.ToFloat() * percent / 100); return true;
  }
  return false;
}
```

Three cases, no allocations, no branches in the hot path that the
compiler does not erase. Returns `false` for `Auto`, which signals to
the caller that they need to fall back. The caller is M6:

```cpp
LayoutUnit container_inline = ResolveInline(s.width, avail_inline, avail_inline);
```

`ResolveInline` is a one-liner that calls `Resolve` and falls back to
the available size when it fails. M6 contains two of these: one for
inline-size, one for block-size. The percent-handling, the auto-
handling, and the units are all out of the way.

## What I deferred

Inheritance. A child's `ComputedStyle` does not pull values from its
parent — every field is set explicitly on the node. For `bold`, the
inline algorithm at M8 propagates it manually as it walks the inline
tree. For other inheriting properties, the demo just sets them.

A real engine treats inheritance as part of style resolution, not
layout. Blink does this in `style_resolver.cc` and the result is a
sealed `ComputedStyle` per element. Mine pushes that work onto the
test author; for the demo it is one line per node.

## The test

There is no `test_computed_style.cc`. The struct is so simple that the
right test surface is the layout tests that consume it. Every test
constructs styles and runs an algorithm against them. If
`ComputedStyle` had a bug, those tests would catch it before any
artificial unit test would.

This is the right call until proven otherwise. Adding tests for value
types is busywork. Adding tests for behavior is value.

## What's next

M4: a layout-object tree built from a `Node` tree, including the
notorious anonymous-box generation rule. The `ComputedStyle` we just
defined is the input.

[Next: M4 — A layout tree, including its anonymous boxes &rarr;](m04-tree.md)
