// inline_layout_algorithm.cc - very simple inline layout: tokenize text
// runs by whitespace, greedy-break into lines, emit a LineBox fragment per
// line containing TextFragment children. Mirrors a tiny piece of Blink's
// inline/line_breaker.cc.
//
// Bold inline children carry through to TextFragment::bold(); the ASCII
// paint pass renders bold cells specially.

#include <blinkie/computed_style.h>
#include <blinkie/constraint_space.h>
#include <blinkie/geometry.h>
#include <blinkie/layout_algorithm.h>
#include <blinkie/layout_result.h>
#include <blinkie/node.h>
#include <blinkie/physical_fragment.h>

#include <algorithm>
#include <sstream>
#include <string>

namespace blinkie {

namespace {

struct InlineRun {
  std::string text;
  bool bold;
};

void GatherRuns(const LayoutObject& obj, std::vector<InlineRun>& out,
                bool inherit_bold) {
  for (const auto& c : obj.children()) {
    bool b = inherit_bold || c->style().bold;
    if (c->kind() == LayoutObject::Kind::Text) {
      const std::string& t = c->node()->text();
      // Split on whitespace into individual runs so the line breaker can
      // place break opportunities between them.
      std::istringstream is(t);
      std::string word;
      while (is >> word) {
        out.push_back(InlineRun{word, b});
      }
    } else if (c->kind() == LayoutObject::Kind::Inline ||
               c->kind() == LayoutObject::Kind::InlineBlock) {
      GatherRuns(*c, out, b);
    }
  }
}

}  // namespace

LayoutResult LayoutInline(const LayoutObject& root, const ConstraintSpace& cs) {
  const ComputedStyle& s = root.style();
  std::vector<InlineRun> runs;
  GatherRuns(root, runs, s.bold);

  LayoutUnit avail = cs.available_size.inline_size;
  LayoutUnit line_h = s.line_height;
  LayoutUnit char_w = s.char_width;

  std::vector<std::shared_ptr<const PhysicalFragment>> lines;
  std::vector<std::shared_ptr<const PhysicalFragment>> current_line;
  LayoutUnit cursor_inline(0);
  LayoutUnit cursor_block(0);

  auto flush_line = [&]() {
    if (current_line.empty()) return;
    PhysicalSize line_size{cursor_inline, line_h};
    auto line = std::make_shared<PhysicalFragment>(
        PhysicalFragment::Kind::LineBox, line_size,
        PhysicalOffset{LayoutUnit(0), cursor_block},
        std::move(current_line), "", false);
    current_line.clear();
    lines.push_back(std::move(line));
    cursor_block += line_h;
    cursor_inline = LayoutUnit(0);
  };

  bool first_on_line = true;
  for (const auto& r : runs) {
    LayoutUnit run_w(static_cast<int>(r.text.size()) * char_w.ToInt());
    LayoutUnit space_w = first_on_line ? LayoutUnit(0) : char_w;
    // Does it fit on the current line? If not, flush.
    if (!first_on_line && cursor_inline + space_w + run_w > avail) {
      flush_line();
      first_on_line = true;
      space_w = LayoutUnit(0);
    }
    LayoutUnit x = cursor_inline + space_w;
    auto frag = std::make_shared<PhysicalFragment>(
        PhysicalFragment::Kind::Text,
        PhysicalSize{run_w, line_h},
        PhysicalOffset{x, LayoutUnit(0)},
        std::vector<std::shared_ptr<const PhysicalFragment>>{}, r.text, r.bold);
    current_line.push_back(std::move(frag));
    cursor_inline = x + run_w;
    first_on_line = false;
  }
  flush_line();

  PhysicalSize total{avail, cursor_block};
  BoxFragmentBuilder fb(total);
  for (auto& l : lines) fb.AddChild(l);
  return LayoutResult{fb.Build()};
}

}  // namespace blinkie
