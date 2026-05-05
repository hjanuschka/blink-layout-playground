# M5 - Immutability as a cache contract

LayoutNG cached results pay for themselves by hitting on common
re-layouts: a window resize that does not change widths, a scroll that
does not change positions, a font load that affects one paragraph. The
cache pays nothing if the inputs are not stable, and it pays *negative*
if the inputs are mutable, because then the cache hits stale entries.
Hence `ConstraintSpace`: the immutable description of "what would the
container like this child to do?".

## The design

`ConstraintSpace` is a value type. No methods that mutate it. No
references that point to mutable state outside it. Every field is a
plain old data field, and the whole struct is constructed once via a
builder and consumed read-only by the algorithm.

```cpp
struct ConstraintSpace {
  LogicalSize available_size;
  LogicalSize percentage_size;
  WritingMode writing_mode = WritingMode::HorizontalTb;
  TextDirection direction = TextDirection::Ltr;
  bool is_intrinsic_sizing = false;

  friend bool operator==(const ConstraintSpace&, const ConstraintSpace&) = default;
};
```

Five fields. `available_size` is what the parent is offering for this
child to occupy. `percentage_size` is the basis for resolving
percentage values inside (e.g. `width: 50%` means 50% of the parent's
inline size, not the child's). The writing-mode and direction
propagate through. The boolean flags whether this is a real layout
pass or an intrinsic-sizing query.

That is *all* the input the algorithm gets. The algorithm cannot reach
back into the parent or into ambient state. Whatever it computes from
this struct is the result.

## The contract this enforces

> Same `ConstraintSpace` plus same input subtree → same `LayoutResult`,
> byte for byte.

This is the cache invariant. It is what gives the cache permission to
exist. If you violate it — if your algorithm reads the system clock,
or pulls a global, or modifies a sibling's state — the cache silently
returns the wrong answer for the next layout pass. The bug ships, the
user sees random text positions, your reviewer files a P1.

In code, the invariant lives in two places. First, the algorithm takes
the constraint space by `const&`. Second, every helper the algorithm
calls also takes by `const&`, transitively. Mutability comes from the
algorithm's own locals (the `BoxFragmentBuilder`) and from the
children's results — never from the input.

## The builder

A child usually inherits most of its constraint space from its parent's,
with a few fields adjusted: a smaller available-inline-size after
padding, a different writing-mode if the child establishes a new
context, an `is_intrinsic_sizing` flag if we are doing two-pass sizing.

```cpp
class ConstraintSpaceBuilder {
 public:
  explicit ConstraintSpaceBuilder(LogicalSize available)
      : space_{available, available, {}, {}, false} {}

  ConstraintSpaceBuilder& Available(LogicalSize s)        { space_.available_size = s; return *this; }
  ConstraintSpaceBuilder& Percentage(LogicalSize s)       { space_.percentage_size = s; return *this; }
  ConstraintSpaceBuilder& Writing(WritingMode m)          { space_.writing_mode = m; return *this; }
  ConstraintSpaceBuilder& Dir(TextDirection d)            { space_.direction = d; return *this; }
  ConstraintSpaceBuilder& Intrinsic(bool b = true)        { space_.is_intrinsic_sizing = b; return *this; }

  ConstraintSpace Build() const { return space_; }

 private:
  ConstraintSpace space_;
};
```

Fluent chain, returns by value. The use site reads:

```cpp
ConstraintSpace child_cs =
    ConstraintSpaceBuilder(child_avail)
        .Percentage({content_inline, cs.percentage_size.block_size})
        .Writing(cs.writing_mode)
        .Dir(cs.direction)
        .Build();
```

That is M6 wiring. Every line is intentional and reads on its own.

## The hash

For the cache to key on `ConstraintSpace`, we need a hash. Mine is a
hand-rolled mix of every field's hash, using the splittable PRNG mixer
that's now standard in modern hash combiners:

```cpp
struct ConstraintSpaceHash {
  size_t operator()(const ConstraintSpace& cs) const noexcept {
    auto mix = [](size_t a, size_t b) {
      return a ^ (b + 0x9e3779b97f4a7c15ULL + (a << 6) + (a >> 2));
    };
    size_t h = 0;
    h = mix(h, std::hash<int32_t>{}(cs.available_size.inline_size.raw()));
    h = mix(h, std::hash<int32_t>{}(cs.available_size.block_size.raw()));
    h = mix(h, std::hash<int32_t>{}(cs.percentage_size.inline_size.raw()));
    h = mix(h, std::hash<int32_t>{}(cs.percentage_size.block_size.raw()));
    h = mix(h, std::hash<int>{}(static_cast<int>(cs.writing_mode)));
    h = mix(h, std::hash<int>{}(static_cast<int>(cs.direction)));
    h = mix(h, std::hash<bool>{}(cs.is_intrinsic_sizing));
    return h;
  }
};
```

Every field participates. If a future field is added — `bfc_offset_`,
`fragmentation_context_`, anything — the rule says: extend the hash in
the same commit. Otherwise, the cache may collide entries that should
be distinct, returning a fragment laid out in the wrong context.

This is the kind of place where a code review comment like "did you
update the hash?" pays for itself five years later.

## The trap

I had `available_size` and `percentage_size` in the same struct
originally without distinguishing them, because the demo always sets
them equal. That works for a single-child block layout. It fails as
soon as the child's inline-size is constrained more than the parent's
percentage basis — common when padding shrinks the available size.

The fix is the obvious one: keep both fields, set them independently,
let the algorithm choose at the call site which one to feed children.
The trap is that a small demo can hide the need for a distinction the
real engine cannot do without.

## `LayoutResult`

The output side is symmetrical and intentionally tiny:

```cpp
struct LayoutResult {
  std::shared_ptr<const PhysicalFragment> fragment;
};
```

A `shared_ptr<const T>` because the fragment is immutable and shared
into the cache. M11 will add an optional break token here when block
fragmentation lands. For now, one field.

## What I deferred

Real Blink's `ConstraintSpace` carries a long list of fields:
fragmentation context, exclusion space (floats), BFC offsets, table
section context, baseline alignment context, and so on. Each one is
real and has a story for why it must be in the cache key. Each one is
also a trap — adding a field without extending the hash is the bug.

I will add fields when M9-M11 require them. The shape is set; the
fields evolve.

## What's next

M6: the algorithm that consumes a `ConstraintSpace` and produces a
`LayoutResult`. The simplest one Blink has, and the entry point to all
the others.

[Next: M6 — The simplest layout algorithm there is &rarr;](m06-block-layout.md)
