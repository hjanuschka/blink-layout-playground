// blinkie/layout_algorithm.h - dispatch to the right algorithm for a node.

#pragma once

#include <blinkie/constraint_space.h>
#include <blinkie/layout_result.h>
#include <blinkie/node.h>

namespace blinkie {

// Top-level entry point. Picks an algorithm based on the LayoutObject's kind
// and returns a LayoutResult.
LayoutResult Layout(const LayoutObject& root, const ConstraintSpace& cs);

}  // namespace blinkie
