// blinkie/physical_fragment.h - immutable post-layout output. Mirrors
// core/layout/physical_fragment.h. Once built, a PhysicalFragment is
// frozen; painting walks fragments without coordinating with layout.

#pragma once

#include <blinkie/computed_style.h>
#include <blinkie/geometry.h>

#include <memory>
#include <ostream>
#include <string>
#include <vector>

namespace blinkie {

class PhysicalFragment {
 public:
  enum class Kind { Box, LineBox, Text };

  Kind kind() const { return kind_; }
  PhysicalSize size() const { return size_; }
  PhysicalOffset offset() const { return offset_; }
  const std::vector<std::shared_ptr<const PhysicalFragment>>& children() const {
    return children_;
  }
  // For text fragments only. Empty otherwise.
  const std::string& text() const { return text_; }
  bool bold() const { return bold_; }

  // Builder produces these; clients do not construct directly. Public ctor
  // kept here so `make_shared` works.
  PhysicalFragment(Kind kind,
                   PhysicalSize size,
                   PhysicalOffset offset,
                   std::vector<std::shared_ptr<const PhysicalFragment>> children,
                   std::string text,
                   bool bold)
      : kind_(kind),
        size_(size),
        offset_(offset),
        children_(std::move(children)),
        text_(std::move(text)),
        bold_(bold) {}

 private:
  Kind kind_;
  PhysicalSize size_;
  PhysicalOffset offset_;
  std::vector<std::shared_ptr<const PhysicalFragment>> children_;
  std::string text_;
  bool bold_ = false;
};

inline std::ostream& operator<<(std::ostream& os, PhysicalFragment::Kind k) {
  switch (k) {
    case PhysicalFragment::Kind::Box:     return os << "Box";
    case PhysicalFragment::Kind::LineBox: return os << "LineBox";
    case PhysicalFragment::Kind::Text:    return os << "Text";
  }
  return os << "?";
}

class BoxFragmentBuilder {
 public:
  explicit BoxFragmentBuilder(PhysicalSize size) : size_(size) {}

  BoxFragmentBuilder& AddChild(std::shared_ptr<const PhysicalFragment> c) {
    children_.push_back(std::move(c));
    return *this;
  }
  BoxFragmentBuilder& Offset(PhysicalOffset o) { offset_ = o; return *this; }

  std::shared_ptr<const PhysicalFragment> Build() {
    return std::make_shared<PhysicalFragment>(
        PhysicalFragment::Kind::Box, size_, offset_, std::move(children_), "",
        false);
  }

 private:
  PhysicalSize size_;
  PhysicalOffset offset_;
  std::vector<std::shared_ptr<const PhysicalFragment>> children_;
};

}  // namespace blinkie
