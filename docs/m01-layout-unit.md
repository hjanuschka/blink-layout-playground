# M1 - Sub-pixel math without floats

The first thing a layout engine needs is a number type for lengths. The
obvious answer is `float`. The right answer is `LayoutUnit`, a
fixed-point integer with six fractional bits. This post explains why.

## The problem with floats

A page renders thousands of layout positions per frame. Most of them are
the result of long sums: parent offset plus child margin plus child
border plus inline cursor plus glyph advance. Each addition has rounding
error. With floats, those errors accumulate and they accumulate
*differently* on different machines because IEEE-754 implementations are
not bit-identical when fused multiply-add or different vector widths are
in play.

That is fine for graphics. It is not fine for layout, because layout
results feed into the render-tree cache and the compositor: two frames
that should be byte-for-byte identical must actually be byte-for-byte
identical, or the cache misses, the compositor reuploads textures, and
the fps drops on otherwise-static pages. Reproducibility is the budget,
not precision.

The other problem with floats is associativity. `(a + b) + c` is not
guaranteed to equal `a + (b + c)`. Layout's order of operations is not
something you can pin down: child sizes feed their parents, which feed
intrinsic-sizing passes, which feed re-layouts. If you cannot reorder
without changing the result, you cannot cache.

## The shape of the solution

Pick an integer. 32 bits is enough for any reasonable page (32-bit
signed gives ±2.1 billion). Reserve six low bits as the fractional
part. Now you have 26 bits of integer (about ±33 million CSS pixels)
and 1/64-pixel granularity, which is about half a millionth of an inch
on a typical display.

```cpp
class LayoutUnit {
 public:
  static constexpr int kFractionalBits = 6;
  static constexpr int kFractionalDenom = 1 << kFractionalBits;  // 64
  // ...
 private:
  int32_t raw_ = 0;
};
```

That is the entire data layout. Construction from `int` shifts left by
six bits. Construction from `float` multiplies by 64 and rounds. `ToInt`
shifts right by six. Addition is integer addition. Subtraction is
integer subtraction.

Multiplication needs care. Multiplying two fixed-point numbers
multiplies their raw integer values and produces a result that is twice
as wide and contains twice as many fractional bits, which we then shift
back down by six. To avoid wrapping in the intermediate, the raw values
are widened to `int64_t` for the multiply and shifted in 64-bit space.

```cpp
constexpr LayoutUnit operator*(LayoutUnit o) const {
  int64_t product = static_cast<int64_t>(raw_) * o.raw_;
  int64_t shifted = product / kFractionalDenom;
  return FromRaw(SatFromInt64(shifted));
}
```

`SatFromInt64` clamps to `INT32_MIN`/`INT32_MAX`. We saturate, we don't
wrap. A wrap from a positive overflow becomes a large negative offset,
and a large negative offset becomes "your text rendered in the upper-
left corner of the screen for no reason". Saturation just clips, which
is at least visible.

## The trap I almost shipped

I wrote a naive `From-float` first:

```cpp
explicit LayoutUnit(float v) : raw_(static_cast<int32_t>(v * kFractionalDenom)) {}
```

This compiled, passed the obvious tests, and silently produced wrong
answers for `LayoutUnit(0.5)`. The reason: `0.5 * 64 = 32.0`, but
`static_cast<int32_t>(32.0)` is well-defined; the trouble starts at
boundary halves. C++ truncates toward zero, but Blink rounds half to
even ("banker's rounding"). For 1.5/64 the truncation gives raw=0; the
correct rounded answer is raw=2 (the nearest even integer to 1.5).

The fix is `std::nearbyint`, which respects the current rounding mode
and defaults to round-half-to-even. The test that catches this is in
`tests/test_layout_unit.cc`:

```cpp
BLINKIE_EXPECT_EQ(LayoutUnit(1.0f / 128.0f).raw(), 0);   // 0.5/64 -> 0 (even)
BLINKIE_EXPECT_EQ(LayoutUnit(3.0f / 128.0f).raw(), 2);   // 1.5/64 -> 2 (even)
```

Two assertions that look pedantic. They caught a real bug.

## The oracle

I do not trust unit tests for arithmetic. The way to test arithmetic is
against an oracle: a slower implementation that you trust completely.
For `LayoutUnit`, the oracle is `double`.

Pick 10000 random pairs in a "safe" range that does not saturate
(±2²² works — well below the 32-bit boundary). For each pair compute
add, sub, multiply-by-small-int, and compare to the equivalent done in
`double`-space, snapped to the LayoutUnit grid:

```cpp
double oracle = std::trunc(da * 64.0 + db * 64.0) / 64.0;
BLINKIE_EXPECT_EQ((a + b).ToDouble(), oracle);
```

Run it. Run it 10000 times with a known seed. Zero failures means the
implementation is correct, or the oracle has the same bug — and the
oracle is trivial enough that the second possibility is rejected by
inspection.

## What I deferred

`LayoutUnit` in Blink has overloads for every numeric pair you can think
of, including some interaction with `gfx::Vector2dF`. Mine has the
small set: `operator+`, `-`, `*int`, `*LayoutUnit`, `/int`,
`/LayoutUnit`, comparisons, `Floor`/`Ceil`/`Round`. That is enough for
M2-M8 and the demo binary.

Two-argument constructors for "raw" values, `LayoutUnit::FromRawValue`-
style helpers, `inf`/`nan` semantics, `operator<<` for streaming: all
present in mine, but minimal. I will add things as algorithms upstream
need them.

## What's next

M2: take this number type and put it into `Logical{Size,Offset,Rect}`
and `Physical{Size,Offset,Rect}` types, plus the converters that map
between them based on writing-mode and direction. That is where layout
starts to mean something.

[Next post: M2 — Logical, physical, and four writing modes &rarr;](m02-geometry.md)
