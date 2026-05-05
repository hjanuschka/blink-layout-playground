// ascii_paint.cc - render a fragment tree onto a 2D character grid.

#include <blinkie/ascii_paint.h>

#include <algorithm>
#include <ostream>

namespace blinkie {

void AsciiCanvas::RenderPlain(std::ostream& os) const {
  for (int y = 0; y < rows_; ++y) {
    for (int x = 0; x < cols_; ++x) {
      os.put(cells_[y * cols_ + x]);
    }
    os.put('\n');
  }
}

void AsciiCanvas::RenderAnsi(std::ostream& os) const {
  for (int y = 0; y < rows_; ++y) {
    bool in_bold = false;
    for (int x = 0; x < cols_; ++x) {
      bool b = bold_[y * cols_ + x];
      if (b && !in_bold) { os << "\x1b[1m"; in_bold = true; }
      if (!b && in_bold) { os << "\x1b[0m"; in_bold = false; }
      os.put(cells_[y * cols_ + x]);
    }
    if (in_bold) os << "\x1b[0m";
    os.put('\n');
  }
}

namespace {

void PaintBoxBorder(AsciiCanvas& c, int x0, int y0, int x1, int y1) {
  if (x1 - x0 < 2 || y1 - y0 < 2) return;
  for (int x = x0; x < x1; ++x) { c.Set(x, y0, '-'); c.Set(x, y1 - 1, '-'); }
  for (int y = y0; y < y1; ++y) { c.Set(x0, y, '|'); c.Set(x1 - 1, y, '|'); }
  c.Set(x0, y0, '+'); c.Set(x1 - 1, y0, '+');
  c.Set(x0, y1 - 1, '+'); c.Set(x1 - 1, y1 - 1, '+');
}

void PaintRecursive(const PhysicalFragment& f, AsciiCanvas& canvas,
                    int cell_w, int cell_h, int parent_px, int parent_py) {
  int x0 = parent_px + f.offset().left.ToInt() / cell_w;
  int y0 = parent_py + f.offset().top.ToInt() / cell_h;
  int w = std::max(1, f.size().width.ToInt() / cell_w);
  int h = std::max(1, f.size().height.ToInt() / cell_h);

  switch (f.kind()) {
    case PhysicalFragment::Kind::Box:
      PaintBoxBorder(canvas, x0, y0, x0 + w, y0 + h);
      break;
    case PhysicalFragment::Kind::LineBox:
      // line boxes are layout-only; nothing to draw at the line level.
      break;
    case PhysicalFragment::Kind::Text: {
      const std::string& t = f.text();
      for (size_t i = 0; i < t.size() && static_cast<int>(i) < w; ++i) {
        canvas.Set(x0 + static_cast<int>(i), y0, t[i], f.bold());
      }
      break;
    }
  }

  for (const auto& c : f.children()) {
    PaintRecursive(*c, canvas, cell_w, cell_h, x0, y0);
  }
}

}  // namespace

void PaintFragment(const PhysicalFragment& root, AsciiCanvas& canvas,
                   int cell_w, int cell_h) {
  PaintRecursive(root, canvas, cell_w, cell_h, 0, 0);
}

}  // namespace blinkie
