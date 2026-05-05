// blinkie/constraint_space.h - immutable input to a layout algorithm.
// Mirrors a tiny subset of core/layout/constraint_space.h.

#pragma once

#include <blinkie/geometry.h>

#include <cstddef>
#include <functional>

namespace blinkie {

struct ConstraintSpace {
  LogicalSize available_size;     // available_size for the child to fill
  LogicalSize percentage_size;    // basis for percentage resolution
  WritingMode writing_mode = WritingMode::HorizontalTb;
  TextDirection direction = TextDirection::Ltr;
  bool is_intrinsic_sizing = false;

  friend bool operator==(const ConstraintSpace&, const ConstraintSpace&) = default;
};

// Stable hash for use in the layout cache. The cache invariant is: same
// ConstraintSpace + same input subtree -> same LayoutResult, byte for byte.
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

class ConstraintSpaceBuilder {
 public:
  explicit ConstraintSpaceBuilder(LogicalSize available)
      : space_{available, available, {}, {}, false} {}

  ConstraintSpaceBuilder& Available(LogicalSize s) { space_.available_size = s; return *this; }
  ConstraintSpaceBuilder& Percentage(LogicalSize s) { space_.percentage_size = s; return *this; }
  ConstraintSpaceBuilder& Writing(WritingMode m) { space_.writing_mode = m; return *this; }
  ConstraintSpaceBuilder& Dir(TextDirection d) { space_.direction = d; return *this; }
  ConstraintSpaceBuilder& Intrinsic(bool b = true) { space_.is_intrinsic_sizing = b; return *this; }

  ConstraintSpace Build() const { return space_; }

 private:
  ConstraintSpace space_;
};

}  // namespace blinkie
