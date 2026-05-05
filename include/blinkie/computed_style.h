// blinkie/computed_style.h - minimal style snapshot. Mirrors a tiny slice of
// core/style/computed_style.h: enough to drive block + inline layout with
// bold text rendering.

#pragma once

#include <blinkie/geometry.h>
#include <blinkie/layout_unit.h>

namespace blinkie {

enum class Display { Inline, Block, InlineBlock, None };

// Either auto, a fixed length, or a percentage of the containing block's
// inline-size. Mirrors a tiny subset of CSS Lengths.
struct LengthOrAuto {
  enum class Tag { Auto, Length, Percent };
  Tag tag = Tag::Auto;
  LayoutUnit length;
  float percent = 0.0f;

  static LengthOrAuto Auto() { return {}; }
  static LengthOrAuto Fixed(LayoutUnit l) { return {Tag::Length, l, 0.0f}; }
  static LengthOrAuto Percent(float p) { return {Tag::Percent, {}, p}; }

  // Resolve against an inline-size percentage basis. Returns nullopt-style
  // sentinel via has_value flag.
  bool Resolve(LayoutUnit basis, LayoutUnit& out) const {
    switch (tag) {
      case Tag::Auto: return false;
      case Tag::Length: out = length; return true;
      case Tag::Percent: out = LayoutUnit(basis.ToFloat() * percent / 100.0f); return true;
    }
    return false;
  }
};

struct ComputedStyle {
  Display display = Display::Block;
  WritingMode writing_mode = WritingMode::HorizontalTb;
  TextDirection direction = TextDirection::Ltr;

  LengthOrAuto width = LengthOrAuto::Auto();
  LengthOrAuto height = LengthOrAuto::Auto();

  LengthOrAuto margin_inline_start;
  LengthOrAuto margin_inline_end;
  LengthOrAuto margin_block_start;
  LengthOrAuto margin_block_end;

  LengthOrAuto padding_inline_start;
  LengthOrAuto padding_inline_end;
  LengthOrAuto padding_block_start;
  LengthOrAuto padding_block_end;

  // Text rendering knobs. The engine renders monospaced; line_height is in
  // CSS px and char_width is the glyph advance for the demo font.
  LayoutUnit line_height = LayoutUnit(16);
  LayoutUnit char_width = LayoutUnit(8);
  bool bold = false;
};

}  // namespace blinkie
