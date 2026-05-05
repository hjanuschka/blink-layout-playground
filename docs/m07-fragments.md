# M7 - Why painting walks fragments, not boxes

A `LayoutObject` is mutable. Its style can change between frames. Its
children can be added or removed. Its size can be invalidated and
recomputed. Painting cannot tolerate any of that. Painting needs an
immutable, self-contained snapshot of the world it is asked to draw.

That snapshot is the fragment tree, and it is what M6's
`BoxFragmentBuilder` produces. This post is about why fragments exist
as a separate tree, and how blinkie's tiny ASCII renderer walks it.

## The contract

A `PhysicalFragment` is a value object. Once built, it is frozen. It
carries:

- a kind tag (`Box`, `LineBox`, `Text`),
- a physical size,
- a physical offset relative to its parent,
- a list of immutable child fragments,
- for text fragments: the string and the bold flag.

```cpp
class PhysicalFragment {
 public:
  enum class Kind { Box, LineBox, Text };
  Kind kind() const;
  PhysicalSize size() const;
  PhysicalOffset offset() const;
  const std::vector<std::shared_ptr<const PhysicalFragment>>& children() const;
  const std::string& text() const;
  bool bold() const;
};
```

That is everything paint needs. It does not include style, it does not
include the `LayoutObject` it came from, it does not include any
algorithm scratchpad. Style was consumed at layout time; the result is
on the fragment.

The reason for the discipline: paint must be cheap, deterministic, and
composable. A frame's worth of paint walks thousands of fragments.
Walking back into layout to ask "what color should this be?" would be
expensive and would couple two phases that should not know about each
other.

## One LayoutObject, many fragments

Here is the case that makes the separation pay off: one `LayoutObject`
laid out in a multicol container can produce *many* fragments — one per
column it spills into. The LayoutObject is one identity in the layout
tree; the fragments are several rectangles in the paint tree, each
with their own offset.

If paint walked the layout tree, it would have to deal with this
many-to-one relationship. By walking the fragment tree, it just walks
N rectangles.

M11 (deferred) implements this multi-pass behaviour. M6 only ever
produces one fragment per node, but the data type is set up for N from
the start.

## The builder

Production goes through `BoxFragmentBuilder`. Three operations:
`AddChild`, `Offset`, `Build`. After `Build` the fragment is an
immutable shared pointer:

```cpp
class BoxFragmentBuilder {
 public:
  explicit BoxFragmentBuilder(PhysicalSize size) : size_(size) {}
  BoxFragmentBuilder& AddChild(std::shared_ptr<const PhysicalFragment> c) {
    children_.push_back(std::move(c));
    return *this;
  }
  BoxFragmentBuilder& Offset(PhysicalOffset o) { offset_ = o; return *this; }
  std::shared_ptr<const PhysicalFragment> Build() {
    return std::make_shared<PhysicalFragment>(
        PhysicalFragment::Kind::Box, size_, offset_, std::move(children_), "", false);
  }
};
```

`std::shared_ptr<const PhysicalFragment>` is the ownership shape Blink
uses for its post-NG fragments. The const guarantees no surprise
mutation. The shared owner means the cache (M12) and the user can hold
the fragment without copies.

## Painting it: a tiny ASCII canvas

For a demo, output to a 2D character grid is enough. We have a canvas:

```cpp
class AsciiCanvas {
 public:
  AsciiCanvas(int cols, int rows);
  void Set(int x, int y, char c, bool bold = false);
  // ...
  void RenderPlain(std::ostream&) const;
  void RenderAnsi(std::ostream&) const;
};
```

`Set` records both a character and a bold flag in parallel arrays.
`RenderPlain` walks rows and prints. `RenderAnsi` is similar but
inserts `\e[1m` and `\e[0m` codes around runs of bold cells, so a
terminal renders bold text actually bold.

The walker:

```cpp
void PaintRecursive(const PhysicalFragment& f, AsciiCanvas& canvas,
                    int cell_w, int cell_h, int parent_px, int parent_py) {
  int x0 = parent_px + f.offset().left.ToInt() / cell_w;
  int y0 = parent_py + f.offset().top.ToInt() / cell_h;
  int w = std::max(1, f.size().width.ToInt() / cell_w);
  int h = std::max(1, f.size().height.ToInt() / cell_h);

  switch (f.kind()) {
    case PhysicalFragment::Kind::Box:
      PaintBoxBorder(canvas, x0, y0, x0 + w, y0 + h);
      break;
    case PhysicalFragment::Kind::LineBox:
      break;  // line boxes are layout-only; they don't paint themselves
    case PhysicalFragment::Kind::Text: {
      const std::string& t = f.text();
      for (size_t i = 0; i < t.size() && static_cast<int>(i) < w; ++i)
        canvas.Set(x0 + (int)i, y0, t[i], f.bold());
      break;
    }
  }

  for (const auto& c : f.children())
    PaintRecursive(*c, canvas, cell_w, cell_h, x0, y0);
}
```

Pre-order: paint self, then children. The self draws the box's border
or the text's glyphs. The children draw on top, which is exactly the
paint order CSS specifies (background, then border, then content).
Anything fancier (z-index, transforms, compositing) is somebody else's
phase.

The output of running the demo:

```
+-Hello,-layout.-------------------------------------------+
|                                                          |
| This word is bold.                                       |
| The engine renders both.                                 |
+----------------------------------------------------------+
```

Three blocks of text, the second one with a bold word. In `--ansi`
mode the word `word` actually renders with terminal bold escapes. That
is the proof that the bold flag survived from the input
`Node::Text("word", /*bold=*/true)` through inline layout, into the
fragment tree, out to paint, with the right offset and the right
emphasis.

## The test

```cpp
AsciiCanvas canvas(20, 6);
PaintFragment(*r.fragment, canvas, 8, 16);

int bold_cells = 0;
for (int y = 0; y < canvas.rows(); ++y)
  for (int x = 0; x < canvas.cols(); ++x)
    if (canvas.BoldAt(x, y)) ++bold_cells;
BLINKIE_EXPECT_EQ(bold_cells, 4);  // "WORD" is 4 cells, all bold
```

Render a tree containing the bold word "WORD". Count the bold cells in
the canvas. Four. If the propagation breaks anywhere — Node →
LayoutObject → InlineRun → TextFragment → paint cell — the count goes
to zero or to something larger. Four-or-zero is a binary signal; a
test that fires.

## What I deferred

Real Blink fragments carry inline-fragment items in a flat array
(`FragmentItems`), not a recursive child list. The flat layout is for
cache locality during paint and for fast inline-cursor walking. Mine
is a tree. For block + inline that is small enough to not matter; for
real inline-heavy pages with thousands of glyph fragments, the flat
layout wins.

I also do not produce paint records, paint chunks, or display items —
the entire `PaintRecord` indirection that Blink uses to hand off to
Skia. The ASCII renderer is the demo's display-list equivalent. It is
the minimum that proves the fragment tree is sufficient for output.

## What's next

M8: the inline algorithm that produces the line boxes and text
fragments the demo above renders. Includes a greedy line breaker.

[Next: M8 — A line breaker in 80 lines &rarr;](m08-inline.md)
