# blinkie

A pure-C++20 layout engine that mirrors Chromium Blink's LayoutNG concepts.
Built one milestone at a time, with tests, as a reading aid for the real
Blink source.

## Read the build journal

A blog post per milestone covering the engineering decisions: why
`LayoutUnit` is fixed-point, why `ConstraintSpace` must be immutable, how
margin collapsing actually works, what the cache key includes and why.

Start at [docs/00-why.md](docs/00-why.md). Then walk M1 through M12.

## Status

| ID  | Concept                                                   | Status |
|-----|-----------------------------------------------------------|--------|
| M1  | LayoutUnit (fixed-point sub-pixel)                        | done   |
| M2  | Geometry (logical/physical sizes, writing-mode converters) | done   |
| M3  | ComputedStyle subset                                      | done   |
| M4  | Node + LayoutObject tree, anonymous-box generation        | done   |
| M5  | ConstraintSpace + builder + LayoutResult                  | done   |
| M6  | Block layout algorithm (stacking + margin collapsing + padding) | done |
| M7  | PhysicalFragment + BoxFragmentBuilder + ASCII paint       | done   |
| M8  | Inline layout: tokenize + greedy line breaker + bold      | done   |
| M9  | Flex algorithm (main axis, freeze-loop)                   | future |
| M10 | Flex cross axis + alignment + visibility:collapse         | future |
| M11 | Block fragmentation (BreakToken, multicol, multi-pass)    | future |
| M12 | LayoutCache (key on ConstraintSpace, hit/miss, invalidate) | done   |

The engine renders block-stacked paragraphs with line-broken inline text and
bold runs. M9-M11 are deliberately deferred so the v1 demo stays small.

## Build & test

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Eight tests, all green:

```
test_layout_unit, test_layout_unit_oracle, test_geometry,
test_builder, test_layout_block, test_layout_inline,
test_paint, test_cache
```

## Demo

```
./build/blinkie_demo
./build/blinkie_demo --ansi    # ANSI bold for the bold word
./build/blinkie_demo --tree    # also dump the layout tree
./build/blinkie_demo --frag    # also dump the fragment tree
```

Sample output (plain mode):

```
+-Hello,-layout.-------------------------------------------+
|                                                          |
| This word is bold.                                       |
| The engine renders both.                                 |
+----------------------------------------------------------+
```

In `--ansi` mode the word `word` is emitted with `\e[1m...\e[0m` so a
terminal renders it bold.

## Layout

```
include/blinkie/         public headers, one per concept
src/                     implementations (M4, M6, M7, M8, dispatch)
apps/blinkie_demo.cc     end-to-end "render bold" demo
tests/                   GoogleTest-free, hand-rolled assertions
```

## Mapping to Blink

Every header is an intentionally simplified mirror of a real Chromium Blink
file. The mapping is:

| this repo                         | Chromium Blink                                                    |
|-----------------------------------|-------------------------------------------------------------------|
| `include/blinkie/layout_unit.h`   | `third_party/blink/renderer/platform/geometry/layout_unit.h`     |
| `include/blinkie/geometry.h`      | `third_party/blink/renderer/core/layout/geometry/*.h`            |
| `include/blinkie/computed_style.h` | `third_party/blink/renderer/core/style/computed_style.h`         |
| `include/blinkie/node.h`          | `third_party/blink/renderer/core/layout/layout_object.h`         |
| `include/blinkie/constraint_space.h` | `third_party/blink/renderer/core/layout/constraint_space.h`   |
| `include/blinkie/layout_result.h` | `third_party/blink/renderer/core/layout/layout_result.h`         |
| `include/blinkie/physical_fragment.h` | `third_party/blink/renderer/core/layout/physical_fragment.h` |
| `src/block_layout_algorithm.cc`   | `third_party/blink/renderer/core/layout/block_layout_algorithm.cc` |
| `src/inline_layout_algorithm.cc`  | `third_party/blink/renderer/core/layout/inline/line_breaker.cc`  |
| `include/blinkie/cache.h`         | layout result cache (no single Blink file)                       |

## License

MIT.
