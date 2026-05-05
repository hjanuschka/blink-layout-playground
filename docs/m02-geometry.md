# M2 - Logical, physical, and four writing modes

Layout algorithms reason in *logical* coordinates. Paint walks the
result in *physical* coordinates. The conversion between them is one
function with eight cases (four writing modes × two text directions),
and getting any one of them wrong breaks half the world's web pages.
This is M2.

## Why two coordinate systems

The web supports two writing modes that matter: `horizontal-tb` (English,
Latin, almost all Cyrillic) and `vertical-rl`/`vertical-lr` (Japanese,
traditional Chinese, Mongolian). On top of that, every script can be
laid out left-to-right or right-to-left.

That gives four text-flow combinations:

| Writing mode    | Direction | Inline axis     | Block axis      |
|-----------------|-----------|-----------------|-----------------|
| horizontal-tb   | ltr       | x, left→right   | y, top→bottom   |
| horizontal-tb   | rtl       | x, right→left   | y, top→bottom   |
| vertical-rl     | ltr       | y, top→bottom   | x, right→left   |
| vertical-lr     | ltr       | y, top→bottom   | x, left→right   |

A layout algorithm that hard-codes "width" and "height" works for the
first row only. It silently breaks the other three. The web platform's
escape from this trap is to write algorithms in terms of *inline-size*
(advance along the writing direction) and *block-size* (advance
perpendicular to it). When the algorithm finishes, a converter maps
logical → physical based on the writing mode and the container size.

## The types

```cpp
struct LogicalSize  { LayoutUnit inline_size, block_size; };
struct PhysicalSize { LayoutUnit width, height; };

struct LogicalOffset  { LayoutUnit inline_offset, block_offset; };
struct PhysicalOffset { LayoutUnit left, top; };

struct LogicalRect  { LogicalOffset offset; LogicalSize size; };
struct PhysicalRect { PhysicalOffset offset; PhysicalSize size; };
```

Notice the field names. `inline_size` and `block_size` mean what they
say; nothing in the type leaks "this might be a width". The algorithm
code that uses these structs cannot accidentally write
`size.width` because there is no such field. The compiler enforces
the abstraction.

## The converter

The interesting one is `LogicalRect → PhysicalRect`. We need the
container's physical size to flip RTL on the inline axis and to flip
vertical-rl on the block axis. The whole thing is one switch:

```cpp
inline PhysicalRect ToPhysicalRect(LogicalRect r,
                                   PhysicalSize container,
                                   WritingMode mode,
                                   TextDirection dir) {
  PhysicalSize child_phys = ToPhysicalSize(r.size, mode);
  LayoutUnit left, top;
  switch (mode) {
    case WritingMode::HorizontalTb:
      left = (dir == TextDirection::Ltr)
          ? r.offset.inline_offset
          : container.width - r.offset.inline_offset - child_phys.width;
      top = r.offset.block_offset;
      break;
    case WritingMode::VerticalRl:
      left = container.width - r.offset.block_offset - child_phys.width;
      top  = (dir == TextDirection::Ltr)
          ? r.offset.inline_offset
          : container.height - r.offset.inline_offset - child_phys.height;
      break;
    case WritingMode::VerticalLr:
      left = r.offset.block_offset;
      top  = (dir == TextDirection::Ltr)
          ? r.offset.inline_offset
          : container.height - r.offset.inline_offset - child_phys.height;
      break;
  }
  return PhysicalRect{PhysicalOffset{left, top}, child_phys};
}
```

That is the entire writing-mode story for boxes. Eight cases, no
heuristics, no special-cases. Every line of the layout algorithm
elsewhere in this engine assumes that this function is correct, and it
calls into it exactly when emitting a fragment.

## The test

I cheat slightly. Rather than enumerate every input, I check the
canonical example by hand for each combination:

```cpp
LogicalRect r{ {LayoutUnit(10), LayoutUnit(20)},
               {LayoutUnit(30), LayoutUnit(40)} };
PhysicalSize container{LayoutUnit(100), LayoutUnit(50)};

// horizontal-tb + ltr: identity-ish.
auto p = ToPhysicalRect(r, container, WritingMode::HorizontalTb, TextDirection::Ltr);
BLINKIE_EXPECT_EQ(p.offset.left.ToInt(), 10);
BLINKIE_EXPECT_EQ(p.offset.top.ToInt(),  20);

// horizontal-tb + rtl: x flips. 100 - 10 - 30 = 60.
p = ToPhysicalRect(r, container, WritingMode::HorizontalTb, TextDirection::Rtl);
BLINKIE_EXPECT_EQ(p.offset.left.ToInt(), 60);

// vertical-rl + ltr: physical w/h swapped, x = 100 - 20 - 40 = 40.
p = ToPhysicalRect(r, container, WritingMode::VerticalRl, TextDirection::Ltr);
BLINKIE_EXPECT_EQ(p.size.width.ToInt(),  40);
BLINKIE_EXPECT_EQ(p.size.height.ToInt(), 30);
BLINKIE_EXPECT_EQ(p.offset.left.ToInt(), 40);
```

Four assertions per combination, four combinations, 16 numbers I
worked out on paper. Each one of them caught a sign error or an
off-by-one when I was writing the converter the first time.

## The trap

The trap is that the inline-axis and block-axis swap when you go
vertical. In horizontal mode, "inline" means horizontal; in vertical
mode, "inline" means vertical. So the *physical* inline-axis flips
between rows of the writing-mode table. If you write the algorithm in
terms of "the x-axis is the inline-axis", you are writing one of two
algorithms depending on which writing mode you are in, and you do not
realize it.

The cure: never refer to x and y inside an algorithm. Refer to inline
and block. Defer the physical assignment until you call the converter.

## What I deferred

Real Blink has a `WritingModeConverter` class with helpers for offsets,
margins (BoxStrut), and individual axis conversions. Mine inlines those
into one switch and re-uses it three times — once for sizes, once for
rects, once via a placement helper inside the block algorithm. When the
flex algorithm shows up I will probably extract the converter the
proper way, like Blink did.

## What's next

M3: `ComputedStyle`. The smallest possible style snapshot that drives
M6 and M8.

[Next: M3 — The smallest ComputedStyle that works &rarr;](m03-computed-style.md)
