# Why blinkie exists

I am training to become an OWNER of `third_party/blink/renderer/core/layout/`.
The path is five years long, two hours a day. The single highest-leverage
exercise inside that path is *writing a tiny version of the thing you want
to understand*. So this is mine.

Blinkie is a pure-C++20 layout engine that mirrors the shape of Chromium
Blink's LayoutNG. Same names, same data flow, same invariants. Smaller
files, no Oilpan, no IDL, no IPC. The point is not to compete with Blink.
The point is that when I open `block_layout_algorithm.cc` in Chromium and
read 2000 lines of post-margin-collapsing-floats-with-fragmentation logic,
I have already written the 200-line version myself. The shape feels
familiar. The names mean what they say.

I am writing one milestone at a time. After each, a blog post: what I
built, what I left out, what surprised me, and the test that makes it
non-fiction. The posts are in this directory.

## The 12 milestones

| Post | Title |
|---|---|
| [M1](m01-layout-unit.md) | Sub-pixel math without floats |
| [M2](m02-geometry.md) | Logical, physical, and four writing modes |
| [M3](m03-computed-style.md) | The smallest ComputedStyle that works |
| [M4](m04-tree.md) | A layout tree, including its anonymous boxes |
| [M5](m05-constraint-space.md) | Immutability as a cache contract |
| [M6](m06-block-layout.md) | The simplest layout algorithm there is |
| [M7](m07-fragments.md) | Why painting walks fragments, not boxes |
| [M8](m08-inline.md) | A line breaker in 80 lines |
| M9 | Flex main-axis (deferred) |
| M10 | Flex cross-axis (deferred) |
| M11 | Block fragmentation (deferred) |
| [M12](m12-cache.md) | Caching layout results |

## Reading order

Top to bottom. Each post assumes the previous ones. You will see the same
types pop up across milestones — `LayoutUnit`, `LogicalSize`,
`ConstraintSpace`, `PhysicalFragment`. Once they are familiar, the real
Blink code reads as a denser version of these same nouns and verbs.

If you are following the daily curriculum at
<https://static.januschka.com/layout/>, the engine posts pair with weeks 1,
8, 11, 12, 18, 21, 22, 24, 28 of the schedule. Each daily lesson links
out to the relevant post.
