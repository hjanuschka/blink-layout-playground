# M12 - Caching layout results

Layout runs hundreds of times during a page's life. Most of those runs
recompute the same answer because the inputs have not changed. A
reasonable engine caches its work: same inputs, same output, byte for
byte.

This post is about the cache that makes blinkie's layout pipeline
honest about that promise.

## The key

The cache is keyed on `(LayoutObject*, ConstraintSpace)`. The value is
a shared pointer to the `PhysicalFragment` produced by laying out that
object with that constraint space.

```cpp
class LayoutCache {
 public:
  std::shared_ptr<const PhysicalFragment> Get(const LayoutObject*, const ConstraintSpace&);
  void Put(const LayoutObject*, const ConstraintSpace&,
           std::shared_ptr<const PhysicalFragment>);
  void Invalidate(const LayoutObject*);

  size_t hits()   const;
  size_t misses() const;
};
```

That is the whole interface. The implementation is an
`unordered_map<Key, FragmentPtr>` with a custom hash that combines the
pointer's hash with the constraint space's hash from M5.

The contract is: if `Get` returns a fragment, that fragment is correct
for this layout call. If `Get` returns null, the caller runs the
algorithm and `Put`s the result. Invalidation removes entries.

## Why the pointer is part of the key

It is tempting to key only on `ConstraintSpace`. After all, two
layout objects with the same inputs *and* the same node should produce
the same output. But two different objects with the same constraint
space produce different output if their styles or children differ.
The pointer carries the identity of "the algorithm input" beyond what
the constraint space carries.

In real Blink the storage is a member on `LayoutBox` itself, not a
shared map. Mine is a map because it is conceptually the same and
syntactically simpler — the key is more visible in the code.

## The hash

```cpp
struct KeyHash {
  size_t operator()(const Key& k) const noexcept {
    size_t h1 = std::hash<const void*>{}(k.first);
    size_t h2 = ConstraintSpaceHash{}(k.second);
    return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
  }
};
```

The same SplitMix-derived combiner used in `ConstraintSpaceHash`. Pure
function of the key fields. No mutation, no global state.

## Invalidation

`Invalidate(o)` walks the map and removes every entry whose
`LayoutObject*` matches. In real Blink this happens implicitly: the
cache entry hangs off the layout box, so when the box is invalidated,
its cache slot is invalidated. Mine is a separate map, so the eviction
walks. For the demo's tens-of-objects scale that is fine.

Real invalidation also propagates: when child A is invalidated, its
ancestors up to the BFC root are too, because their fragments contain
A's fragment as a child and would need to be rebuilt anyway. Mine
does not climb. M11 (fragmentation) and the eventual style-system
integration would put that climb in.

## What the test asserts

The test exercises three behaviors:

```cpp
LayoutCache cache;

// 1. First call: miss.
auto f1 = cache.Get(obj.get(), cs);
BLINKIE_EXPECT(!f1);
BLINKIE_EXPECT_EQ(cache.misses(), size_t{1});

// 2. Run layout, store, second call: hit.
LayoutResult r = Layout(*obj, cs);
cache.Put(obj.get(), cs, r.fragment);
auto f2 = cache.Get(obj.get(), cs);
BLINKIE_EXPECT(f2);
BLINKIE_EXPECT_EQ(cache.hits(), size_t{1});

// 3. Different constraint space: miss again.
auto cs2 = ConstraintSpaceBuilder({LayoutUnit(200), LayoutUnit(100)}).Build();
auto f3 = cache.Get(obj.get(), cs2);
BLINKIE_EXPECT(!f3);
BLINKIE_EXPECT_EQ(cache.misses(), size_t{2});

// 4. Invalidate clears.
cache.Invalidate(obj.get());
auto f4 = cache.Get(obj.get(), cs);
BLINKIE_EXPECT(!f4);
```

Three assertions of cache behavior plus one of invalidation. If the
hash returns the same value for two distinct constraint spaces (a
collision), the test would *still* pass, because `unordered_map` falls
back to `==` after the hash match. The hash function is for speed, not
correctness; the equality is for correctness.

This matters because there is a class of cache-correctness bugs that
get the equality right but the hash wrong, and they go undetected until
performance regresses on real pages. A small unit test asserting `hits`
and `misses` counts catches the obvious wrong-direction cases.

## What I deferred

A real layout cache has more knobs:

- *Multiple results per object*: under fragmentation, one object
  produces N fragments, one per pass. The cache stores them as a list
  keyed by the incoming `BreakToken`. M11 work.
- *Eviction policy*: real Blink does not grow the cache without bound;
  it ages out entries when memory pressure rises. Mine grows.
- *Threading*: Blink layout is single-threaded per document, but the
  cache might be inspected from secondary threads (e.g. via DevTools).
  Mine is single-threaded.
- *Fast-path heuristics*: many layouts can be served by a "simplified"
  cache hit that updates positions without re-running the full
  algorithm. That is its own cleverness.

## The reflection

M12 is the smallest milestone in lines of code, and it is the one
where a wrong call corrupts the entire engine silently. Adding a new
field to `ConstraintSpace` without extending the hash returns wrong
fragments forever. Forgetting to `Invalidate` after a style change
returns stale fragments forever. The cache is small but it is hostile.

The defense is: tests that exercise the cache, hash functions that
participate in every key field, code review that grep for `Hash` when
new fields appear. Same defense that real Blink uses.

## What's next

That is the v1 of blinkie. Eight milestones implemented, four deferred,
one demo that renders a bold word. The next stretch goal is M9 — flex
main-axis with the freeze-loop. When I get there, you will see it
here.

The point of writing this engine was not to ship it. It was to read
the real one with familiar eyes. Mission accomplished.
