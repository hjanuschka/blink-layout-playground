// blinkie/node.h - the input tree (Node) and the layout tree (LayoutObject).
// Mirrors the conceptual DOM-Node + LayoutObject relationship in Blink.

#pragma once

#include <blinkie/computed_style.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace blinkie {

// DOM-ish input node. A Node is either a "box" (with style and children)
// or a "text" leaf carrying a string. The engine takes Node trees and
// produces LayoutObject trees from them.
class Node {
 public:
  enum class Kind { Box, Text };

  // Box constructor.
  Node(ComputedStyle s = ComputedStyle{}) : kind_(Kind::Box), style_(s) {}

  // Text-leaf factory. Inline by default.
  static std::unique_ptr<Node> Text(std::string text, bool bold = false) {
    ComputedStyle s;
    s.display = Display::Inline;
    s.bold = bold;
    auto n = std::make_unique<Node>(s);
    n->kind_ = Kind::Text;
    n->text_ = std::move(text);
    return n;
  }

  Kind kind() const { return kind_; }
  const ComputedStyle& style() const { return style_; }
  ComputedStyle& mutable_style() { return style_; }
  const std::string& text() const { return text_.has_value() ? *text_ : empty_; }
  const std::vector<std::unique_ptr<Node>>& children() const { return children_; }

  Node* AddChild(std::unique_ptr<Node> child) {
    children_.push_back(std::move(child));
    return children_.back().get();
  }

 private:
  Kind kind_ = Kind::Box;
  ComputedStyle style_;
  std::optional<std::string> text_;
  std::vector<std::unique_ptr<Node>> children_;
  static inline const std::string empty_ = "";
};

// LayoutObject mirrors what Blink builds from the DOM. We keep it small:
// a kind tag, a non-owning pointer back to the Node, parent/child links.
// In real Blink this is GC'd via Oilpan; here it's plain C++ ownership.
class LayoutObject {
 public:
  enum class Kind { BlockFlow, Inline, InlineBlock, Text };

  LayoutObject(Kind k, const Node* node) : kind_(k), node_(node) {}

  Kind kind() const { return kind_; }
  const Node* node() const { return node_; }
  const ComputedStyle& style() const { return node_->style(); }
  bool is_text() const { return kind_ == Kind::Text; }
  bool is_block() const { return kind_ == Kind::BlockFlow; }
  bool is_inline() const { return kind_ == Kind::Inline || kind_ == Kind::Text; }

  LayoutObject* parent() const { return parent_; }
  const std::vector<std::unique_ptr<LayoutObject>>& children() const {
    return children_;
  }
  std::vector<std::unique_ptr<LayoutObject>>& mutable_children() {
    return children_;
  }

  LayoutObject* AddChild(std::unique_ptr<LayoutObject> child) {
    child->parent_ = this;
    children_.push_back(std::move(child));
    return children_.back().get();
  }

 private:
  Kind kind_;
  const Node* node_ = nullptr;
  LayoutObject* parent_ = nullptr;
  std::vector<std::unique_ptr<LayoutObject>> children_;
};

// Build a LayoutObject tree from a Node tree. Generates anonymous block
// wrappers around runs of inline children inside a block container with
// mixed children (the "anonymous box generation" rule). For a homogeneous
// container the wrappers are not needed.
std::unique_ptr<LayoutObject> BuildLayoutTree(const Node& root);

// Pretty-print the tree to an output stream, indented.
void DumpTree(const LayoutObject& root, std::ostream& os, int depth = 0);

}  // namespace blinkie
