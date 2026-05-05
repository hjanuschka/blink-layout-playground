# blink-layout-playground

A pure-C++20 layout engine that mirrors Chromium Blink's LayoutNG concepts.
Built one milestone at a time, with tests, as a reading aid for the real
Blink source.

## Status

| ID  | Concept                              | Status |
|-----|--------------------------------------|--------|
| M1  | LayoutUnit (fixed-point sub-pixel)   | done   |
| M2  | Geometry (logical/physical, writing modes) | todo |
| M3  | ComputedStyle subset                 | todo   |
| M4  | LayoutObject tree + anonymous boxes  | todo   |
| M5  | ConstraintSpace + LayoutResult       | todo   |
| M6  | Block layout algorithm               | todo   |
| M7  | PhysicalFragment + ASCII paint       | todo   |
| M8  | Inline layout (simple)               | todo   |
| M9  | Flex algorithm (main axis)           | todo   |
| M10 | Flex cross axis + alignment          | todo   |
| M11 | Block fragmentation                  | todo   |
| M12 | Layout cache + perf                  | todo   |

## Build

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Layout

```
include/blp/         public headers, one per concept
src/                 implementations
tests/               GoogleTest-free, hand-rolled assertions
docs/                per-milestone notes mirroring Blink files
```

## Mapping to Blink

Every header here is an intentionally simplified mirror of a real
Chromium Blink file. The mapping is:

| this repo                       | Chromium Blink                                                   |
|---------------------------------|------------------------------------------------------------------|
| `include/blp/layout_unit.h`     | `third_party/blink/renderer/platform/geometry/layout_unit.h`     |
| (M2) `geometry.h`               | `third_party/blink/renderer/core/layout/geometry/*.h`            |
| (M3) `computed_style.h`         | `third_party/blink/renderer/core/style/computed_style.h`         |
| (M4) `layout_object.h`          | `third_party/blink/renderer/core/layout/layout_object.h`         |
| (M5) `constraint_space.h`       | `third_party/blink/renderer/core/layout/constraint_space.h`      |
| (M6) `block_layout_algorithm.*` | `third_party/blink/renderer/core/layout/block_layout_algorithm.cc` |
| (M7) `physical_fragment.h`      | `third_party/blink/renderer/core/layout/physical_fragment.h`     |

## License

MIT.
