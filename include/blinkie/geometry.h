// blinkie/geometry.h - logical/physical sizes, offsets, rects, writing-mode
// converters. Mirrors Blink's core/layout/geometry/*.h.

#pragma once

#include <blinkie/layout_unit.h>

#include <ostream>

namespace blinkie {

enum class WritingMode { HorizontalTb, VerticalRl, VerticalLr };
enum class TextDirection { Ltr, Rtl };

inline bool IsHorizontalWritingMode(WritingMode m) {
  return m == WritingMode::HorizontalTb;
}

struct LogicalSize {
  LayoutUnit inline_size;
  LayoutUnit block_size;
  friend bool operator==(LogicalSize, LogicalSize) = default;
};

struct PhysicalSize {
  LayoutUnit width;
  LayoutUnit height;
  friend bool operator==(PhysicalSize, PhysicalSize) = default;
};

struct LogicalOffset {
  LayoutUnit inline_offset;
  LayoutUnit block_offset;
  friend bool operator==(LogicalOffset, LogicalOffset) = default;
};

struct PhysicalOffset {
  LayoutUnit left;
  LayoutUnit top;
  friend bool operator==(PhysicalOffset, PhysicalOffset) = default;
};

struct LogicalRect {
  LogicalOffset offset;
  LogicalSize size;
  friend bool operator==(LogicalRect, LogicalRect) = default;
};

struct PhysicalRect {
  PhysicalOffset offset;
  PhysicalSize size;
  friend bool operator==(PhysicalRect, PhysicalRect) = default;
};

// Convert logical -> physical given the container's physical size and the
// writing-mode + direction. The container size is needed to flip RTL on the
// inline axis and to flip vertical-rl on the block axis.
inline PhysicalSize ToPhysicalSize(LogicalSize ls, WritingMode mode) {
  if (IsHorizontalWritingMode(mode)) {
    return {ls.inline_size, ls.block_size};
  }
  // Vertical: inline axis is vertical, block axis is horizontal.
  return {ls.block_size, ls.inline_size};
}

inline LogicalSize ToLogicalSize(PhysicalSize ps, WritingMode mode) {
  if (IsHorizontalWritingMode(mode)) {
    return {ps.width, ps.height};
  }
  return {ps.height, ps.width};
}

inline PhysicalRect ToPhysicalRect(LogicalRect r,
                                   PhysicalSize container,
                                   WritingMode mode,
                                   TextDirection dir) {
  PhysicalSize child_phys = ToPhysicalSize(r.size, mode);
  LayoutUnit left;
  LayoutUnit top;
  switch (mode) {
    case WritingMode::HorizontalTb:
      // inline -> x, block -> y.
      if (dir == TextDirection::Ltr) {
        left = r.offset.inline_offset;
      } else {
        left = container.width - r.offset.inline_offset - child_phys.width;
      }
      top = r.offset.block_offset;
      break;
    case WritingMode::VerticalRl:
      // inline -> y, block -> x (right to left).
      // block axis runs from right edge.
      left = container.width - r.offset.block_offset - child_phys.width;
      if (dir == TextDirection::Ltr) {
        top = r.offset.inline_offset;
      } else {
        top = container.height - r.offset.inline_offset - child_phys.height;
      }
      break;
    case WritingMode::VerticalLr:
      // inline -> y, block -> x (left to right).
      left = r.offset.block_offset;
      if (dir == TextDirection::Ltr) {
        top = r.offset.inline_offset;
      } else {
        top = container.height - r.offset.inline_offset - child_phys.height;
      }
      break;
  }
  return PhysicalRect{PhysicalOffset{left, top}, child_phys};
}

inline std::ostream& operator<<(std::ostream& os, LogicalSize s) {
  return os << "LogicalSize{" << s.inline_size << ", " << s.block_size << "}";
}
inline std::ostream& operator<<(std::ostream& os, PhysicalSize s) {
  return os << "PhysicalSize{" << s.width << ", " << s.height << "}";
}
inline std::ostream& operator<<(std::ostream& os, PhysicalOffset o) {
  return os << "PhysicalOffset{" << o.left << ", " << o.top << "}";
}
inline std::ostream& operator<<(std::ostream& os, PhysicalRect r) {
  return os << "PhysicalRect{" << r.offset << ", " << r.size << "}";
}

}  // namespace blinkie
