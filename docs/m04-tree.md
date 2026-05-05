# M4 - A layout tree, including its anonymous boxes

The DOM tree is what the parser produces. The layout tree is what the
engine actually lays out. They are *not* the same shape, and the
difference is one of the things that catches every new contributor to
Blink. This post builds the second tree from the first, including the
synthetic boxes that show up in nobody's HTML but every layout dump.

## Two trees, two responsibilities

The DOM tree carries the source structure: parents, children,
attributes, text content. It is what `document.querySelector` walks. It
is what your editor sees.

The layout tree carries the *box* structure: which boxes flow with
which siblings, which boxes establish formatting contexts, what
anonymous wrappers exist. Every node that matters for layout has a
matching `LayoutObject`. Some nodes have none (`display: none`,
`<head>`, `<script>`). Some `LayoutObject`s have no DOM node at all —
those are the anonymous ones.

In Blink the rules for generating these boxes are spread across CSS
2.1, CSS Display 3, and a dozen historical decisions. Mine implements
the simplest non-trivial rule: when a block container has both
block-level and inline-level children, every run of inline children
gets wrapped in an anonymous block.

## The shape

```cpp
class LayoutObject {
 public:
  enum class Kind { BlockFlow, Inline, InlineBlock, Text };

  LayoutObject(Kind k, const Node* node) : kind_(k), node_(node) {}

  // Tree.
  LayoutObject* parent() const { return parent_; }
  const std::vector<std::unique_ptr<LayoutObject>>& children() const { return children_; }
  LayoutObject* AddChild(std::unique_ptr<LayoutObject> child) {
    child->parent_ = this;
    children_.push_back(std::move(child));
    return children_.back().get();
  }

  // Identity.
  Kind kind() const { return kind_; }
  const Node* node() const { return node_; }
  const ComputedStyle& style() const { return node_->style(); }

 private:
  Kind kind_;
  const Node* node_ = nullptr;
  LayoutObject* parent_ = nullptr;
  std::vector<std::unique_ptr<LayoutObject>> children_;
};
```

`unique_ptr` for ownership. `node_` non-owning, points back at the DOM
node. The kind tag is so paint and layout can dispatch without an
RTTI walk.

In Blink this would be `Member<LayoutObject>` because the layout tree
is GC-managed via Oilpan. I do not have Oilpan in blinkie. I have
`unique_ptr`, which gives me the same lifetime invariants without the
GC machinery — children outlive their parent because the parent owns
them, and the engine never holds a raw pointer across a tree mutation.

## The anonymous-box rule

Pseudocode:

```
for each block container in the layout tree:
  if its children mix inline and block kinds:
    for each run of inline children in source order:
      wrap them in a single anonymous BlockFlow
  else:
    leave them alone
```

In code, that is `BuildChildren` in `src/builder.cc`:

```cpp
void BuildChildren(const Node& parent, LayoutObject* parent_obj) {
  bool any_block = false, any_inline = false;
  for (const auto& c : parent.children()) {
    if (c->style().display == Display::None) continue;
    if (IsInlineLevel(*c)) any_inline = true;
    else                   any_block = true;
  }
  bool wrap = any_block && any_inline && parent_obj->is_block();

  std::vector<const Node*> run;
  for (const auto& c : parent.children()) {
    if (c->style().display == Display::None) continue;
    if (IsInlineLevel(*c)) {
      run.push_back(c.get());
    } else {
      EmitInlineRun(run, parent_obj, wrap);
      run.clear();
      auto obj = std::make_unique<LayoutObject>(ObjectKindFor(*c), c.get());
      LayoutObject* added = parent_obj->AddChild(std::move(obj));
      BuildChildren(*c, added);
    }
  }
  EmitInlineRun(run, parent_obj, wrap);
}
```

Two passes: first decide whether wrapping is needed, then walk the
children. `EmitInlineRun` either emits the run as direct children or
emits an anonymous wrapper around them.

The anonymous wrapper points to a static-storage `Node` carrying a
default block style. It has no DOM owner, but it does have a stable
identity, which lets the cache key it (M12).

## The test that sells it

```cpp
ComputedStyle root_s;
Node root(root_s);
root.AddChild(Node::Text("a"));
root.AddChild(Node::Text("b"));
ComputedStyle blk;
blk.display = Display::Block;
auto inner = std::make_unique<Node>(blk);
inner->AddChild(Node::Text("c"));
root.AddChild(std::move(inner));
root.AddChild(Node::Text("d"));
root.AddChild(Node::Text("e"));

auto tree = BuildLayoutTree(root);
std::ostringstream os;
DumpTree(*tree, os);
```

Five children: text, text, block, text, text. Mixed. Expected dump:

```
BlockFlow
  AnonymousBlock
    Text("a")
    Text("b")
  BlockFlow
    Text("c")
  AnonymousBlock
    Text("d")
    Text("e")
```

Two anonymous blocks bracketing the explicit one. The test asserts
exactly that string structure. Run in CI; passes.

The complementary test is for the *non-mixed* case: a container of
all-inline children must not produce anonymous wrappers. That is what
keeps a paragraph from gaining a useless wrapper layer.

## The trap

I had `wrap = any_block && any_inline` first. Looked correct. But it
fired even for inline-only containers because `any_block` was set when
the container itself was a block — I had confused "any block child"
with "the container is a block". The fix is the explicit
`parent_obj->is_block()` check, plus the `any_block` flag tracking
*children* only.

The bug was subtle and the test caught it. The lesson: when a rule has
the form "X containing Y", make sure your check for X talks about
children of Y, not Y itself.

## What I deferred

The full set of Blink's anonymous-box rules covers:

- Tables: anonymous table-row, table-section, table-cell wrappers when
  intermediate elements are missing.
- `display: contents` on inline-block and similar host children.
- `::first-letter` and `::first-line` pseudo-elements.
- List markers.
- Multicol flow threads.

Each of those is its own subroutine in real Blink. The structure I
have generalizes; I would add them as new "should this run wrap?"
predicates in `BuildChildren`.

## What's next

M5 introduces the unit of communication between the algorithm and the
node it lays out: `ConstraintSpace`. This is where caching becomes a
real concern.

[Next: M5 — Immutability as a cache contract &rarr;](m05-constraint-space.md)
