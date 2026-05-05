// blinkie/ascii_paint.h - paint a fragment tree onto a 2D character grid.
// Used by the demo binary and tests.

#pragma once

#include <blinkie/computed_style.h>
#include <blinkie/physical_fragment.h>

#include <ostream>
#include <string>
#include <vector>

namespace blinkie {

class AsciiCanvas {
 public:
  AsciiCanvas(int cols, int rows)
      : cols_(cols),
        rows_(rows),
        cells_(static_cast<size_t>(cols) * rows, ' '),
        bold_(static_cast<size_t>(cols) * rows, false) {}

  int cols() const { return cols_; }
  int rows() const { return rows_; }

  void Set(int x, int y, char c, bool bold = false) {
    if (x < 0 || y < 0 || x >= cols_ || y >= rows_) return;
    cells_[y * cols_ + x] = c;
    bold_[y * cols_ + x] = bold;
  }
  char At(int x, int y) const {
    if (x < 0 || y < 0 || x >= cols_ || y >= rows_) return ' ';
    return cells_[y * cols_ + x];
  }
  bool BoldAt(int x, int y) const {
    if (x < 0 || y < 0 || x >= cols_ || y >= rows_) return false;
    return bold_[y * cols_ + x];
  }

  // Plain-ASCII render: drop bold. One char per cell.
  void RenderPlain(std::ostream& os) const;

  // ANSI-coloured render for terminals: bold cells wrapped in \e[1m...\e[0m
  // run-length compressed per line.
  void RenderAnsi(std::ostream& os) const;

 private:
  int cols_, rows_;
  std::vector<char> cells_;
  std::vector<bool> bold_;
};

// Paint a fragment tree onto canvas. cell_w and cell_h convert from
// LayoutUnit to character cells. Pass the demo font's width/height.
void PaintFragment(const PhysicalFragment& root, AsciiCanvas& canvas,
                   int cell_w, int cell_h);

}  // namespace blinkie
