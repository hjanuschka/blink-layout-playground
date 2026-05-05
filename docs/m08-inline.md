# M8 - A line breaker in 80 lines

Inline layout is the part of CSS that wraps text. It is also,
historically, the most complex algorithm in any browser engine —
shaping, bidi, ruby, baseline alignment, hyphenation, justification,
international break-rules, and a dozen edge cases. Blink's
implementation is several thousand lines.

The minimum that makes a paragraph word-wrap is much smaller. Eighty
lines of inline layout is enough to render a real-looking page,
provided you accept a single font, no bidi, ASCII text, and greedy
breaks. That is exactly what M8 is.

## What "inline" means here

A block container whose direct children are all inline-level (text,
inline elements, atomic inline-blocks) establishes an inline formatting
context. Inside, content flows along the inline axis until it overflows
the available size. At the overflow point, the algorithm picks a
break opportunity (whitespace, in our case) and starts a new line on
the block axis. Repeat.

Output: a sequence of `LineBox` fragments stacked top-to-bottom, each
containing the text fragments that fit on that line.

## The pipeline

1. **Gather** the inline runs by walking the inline-level descendants
   of the container. Whitespace splits runs into words.
2. **Greedy break** the runs into lines, fitting as many as possible
   per line.
3. **Emit** one `LineBoxFragment` per line, containing the text
   fragments at their final inline offsets.

Step 1 is recursion through `LayoutObject` children, propagating
the bold flag:

```cpp
void GatherRuns(const LayoutObject& obj, std::vector<InlineRun>& out,
                bool inherit_bold) {
  for (const auto& c : obj.children()) {
    bool b = inherit_bold || c->style().bold;
    if (c->kind() == LayoutObject::Kind::Text) {
      std::istringstream is(c->node()->text());
      std::string word;
      while (is >> word) out.push_back(InlineRun{word, b});
    } else if (c->kind() == LayoutObject::Kind::Inline ||
               c->kind() == LayoutObject::Kind::InlineBlock) {
      GatherRuns(*c, out, b);
    }
  }
}
```

The bold inheritance is propagated explicitly rather than read from a
parent style chain. M3 deferred CSS inheritance; this is what that
deferral costs.

Step 2 is the line breaker. Greedy: place runs left-to-right; when the
next run plus a leading space would overflow, emit the line and start
fresh. The next-line decision is one comparison:

```cpp
LayoutUnit run_w(static_cast<int>(r.text.size()) * char_w.ToInt());
LayoutUnit space_w = first_on_line ? LayoutUnit(0) : char_w;
if (!first_on_line && cursor_inline + space_w + run_w > avail) {
  flush_line();
  first_on_line = true;
  space_w = LayoutUnit(0);
}
```

The very first run on a line never has a leading space. After the
first, every run is preceded by one cell of space. If the next run
would not fit, the current line is flushed and the new run starts at
inline 0 of the next line.

Step 3 is fragment construction. Each run becomes a `Text` fragment
at the line-relative inline offset. The line itself is a `LineBox`
fragment positioned at the block-axis cursor. After laying out all
runs, the container fragment wraps everything:

```cpp
PhysicalSize total{avail, cursor_block};
BoxFragmentBuilder fb(total);
for (auto& l : lines) fb.AddChild(l);
return LayoutResult{fb.Build()};
```

## Bold survives end-to-end

The most satisfying part of M8 is that the bold flag, set in the input
`Node::Text("word", true)`, lives all the way through:

- captured at gather time as `r.bold`;
- baked into the `TextFragment` at line-build time as `frag->bold()`;
- read by the paint pass at canvas-write time as `canvas.Set(..., bold)`;
- emitted as ANSI bold by the canvas's `RenderAnsi`.

A test asserts the chain:

```cpp
auto& line = r3.fragment->children()[0];
BLINKIE_EXPECT_EQ(line->children().size(), size_t{2});
BLINKIE_EXPECT(!line->children()[0]->bold());
BLINKIE_EXPECT(line->children()[1]->bold());
BLINKIE_EXPECT_EQ(line->children()[1]->text(), std::string("WORD"));
```

Plain run, then bold run, then their texts. Each link of the chain has
to be right; if any one is wrong, the assertion fails.

## The dispatch quirk

Block containers can be in inline mode (all children are inline-level)
or in block mode (any child is block-level). The dispatcher decides at
the algorithm level:

```cpp
LayoutResult Layout(const LayoutObject& root, const ConstraintSpace& cs) {
  if (root.kind() == LayoutObject::Kind::BlockFlow && ChildrenAreAllInline(root))
    return LayoutInline(root, cs);
  return LayoutBlock(root, cs);
}
```

`ChildrenAreAllInline` checks: zero `BlockFlow` children means inline
mode. After M4 (anonymous-box generation), this is exactly the right
predicate, because anonymous wrapping turns mixed-children containers
into pure-block containers whose anonymous children handle inline
runs.

This dispatch is also where a real engine grows a third arm for flex
and a fourth for grid. The shape stays the same: predicate, then
delegate.

## What I deferred

Bidi. The runs gather here is left-to-right only. Real Blink runs the
Unicode bidirectional algorithm to determine run order before line
breaking, so `שלום world` lays out with the Hebrew run reversed. That
is its own subsystem in `core/layout/inline/bidi_paragraph.h`.

Shaping. Real text rendering uses HarfBuzz to measure glyph advances
per shaped cluster. My `char_width` is one fixed value, sufficient for
ASCII in a monospace font. Real text wraps based on shaped widths, which
depend on the script, the font, and the surrounding context.

Hyphenation, justification, ruby, atomic inlines. Each is its own arc;
each is missing.

What is *not* deferred is the shape: gather, break, emit. Adding bidi
inserts a step before break; adding shaping replaces the cell-width
multiplication with a real font-metrics call; adding atomic inlines
adds a fragment kind. The pipeline holds.

## What's next

M9-M11 (flex, fragmentation) are deferred. The next implemented
milestone is M12: caching layout results so re-runs are not free
re-runs.

[Next: M12 — Caching layout results &rarr;](m12-cache.md)
