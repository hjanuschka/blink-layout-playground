// blinkie/layout_result.h - output of an algorithm: an immutable fragment and
// (eventually, in M11) an optional break token.

#pragma once

#include <blinkie/physical_fragment.h>

#include <memory>

namespace blinkie {

struct LayoutResult {
  std::shared_ptr<const PhysicalFragment> fragment;
};

}  // namespace blinkie
