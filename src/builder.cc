// builder.cc - turn a Node tree into a LayoutObject tree, generating
// anonymous block wrappers around runs of inline children of a block
// container with mixed children. Mirrors Blink's anonymous box rule.

#include <blinkie/node.h>

#include <ostream>
#include <string>

namespace blinkie {

namespace {

LayoutObject::Kind ObjectKindFor(const Node& n) {
  if (n.kind() == Node::Kind::Text) return LayoutObject::Kind::Text;
  switch (n.style().display) {
    case Display::Block:       return LayoutObject::Kind::BlockFlow;
    case Display::Inline:      return LayoutObject::Kind::Inline;
    case Display::InlineBlock: return LayoutObject::Kind::InlineBlock;
    case Display::None:        return LayoutObject::Kind::Inline;  // skipped by caller
  }
  return LayoutObject::Kind::BlockFlow;
}

bool IsInlineLevel(const Node& n) {
  if (n.kind() == Node::Kind::Text) return true;
  return n.style().display == Display::Inline ||
         n.style().display == Display::InlineBlock;
}

// Synthetic anonymous block. We don't own a Node, so we point at a static
// default node carrying a default block style.
const Node& AnonymousBlockNode() {
  static const Node n = []() {
    ComputedStyle s;
    s.display = Display::Block;
    return Node(s);
  }();
  return n;
}

void BuildChildren(const Node& parent, LayoutObject* parent_obj);

void EmitInlineRun(const std::vector<const Node*>& run,
                   LayoutObject* parent_obj,
                   bool wrap_anonymous) {
  if (run.empty()) return;
  LayoutObject* host = parent_obj;
  if (wrap_anonymous) {
    auto anon = std::make_unique<LayoutObject>(LayoutObject::Kind::BlockFlow,
                                               &AnonymousBlockNode());
    host = parent_obj->AddChild(std::move(anon));
  }
  for (const Node* child : run) {
    auto obj = std::make_unique<LayoutObject>(ObjectKindFor(*child), child);
    LayoutObject* added = host->AddChild(std::move(obj));
    BuildChildren(*child, added);
  }
}

void BuildChildren(const Node& parent, LayoutObject* parent_obj) {
  // Detect mixed children. If any child is block and any is inline, runs of
  // inline children get wrapped in anonymous blocks.
  bool any_block = false, any_inline = false;
  for (const auto& c : parent.children()) {
    if (c->style().display == Display::None) continue;
    if (IsInlineLevel(*c)) any_inline = true;
    else any_block = true;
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

}  // namespace

std::unique_ptr<LayoutObject> BuildLayoutTree(const Node& root) {
  auto obj = std::make_unique<LayoutObject>(ObjectKindFor(root), &root);
  BuildChildren(root, obj.get());
  return obj;
}

void DumpTree(const LayoutObject& root, std::ostream& os, int depth) {
  for (int i = 0; i < depth; ++i) os << "  ";
  switch (root.kind()) {
    case LayoutObject::Kind::BlockFlow:
      os << (root.node() == &AnonymousBlockNode() ? "AnonymousBlock"
                                                  : "BlockFlow");
      break;
    case LayoutObject::Kind::Inline:       os << "Inline"; break;
    case LayoutObject::Kind::InlineBlock:  os << "InlineBlock"; break;
    case LayoutObject::Kind::Text:
      os << "Text(\"" << root.node()->text() << "\""
         << (root.style().bold ? ", bold" : "") << ")";
      break;
  }
  os << "\n";
  for (const auto& c : root.children()) DumpTree(*c, os, depth + 1);
}

}  // namespace blinkie
