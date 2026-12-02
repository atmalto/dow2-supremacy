#include "hud_layout.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr unsigned long kBack = 0xFF16181C;
constexpr unsigned long kEdge = 0xFF6B6F76;
constexpr unsigned long kWhite = 0xFFF2F2F2;
constexpr unsigned long kGrey = 0xFFB4B8BE;
constexpr unsigned long kGold = 0xFFF0CD6E;
constexpr unsigned long kButton = 0xFF2C2F35;

// In units of 1/720 of the screen height; the button's sides are measured from the screen's middle.
constexpr float kWidth = 400;
constexpr float kHeadHeight = 96;  // points, time and goal
constexpr float kBarRow = 46;
constexpr float kTextRow = 26;
constexpr float kSmallWidth = 260;  // still wider than the stock widgets
constexpr float kSmallHeight = 50;  // at least: it covers the stock widgets
constexpr float kSmallHead = 26;    // points and time
constexpr float kSmallLine = 16;
constexpr float kSmallBarLine = 22;  // a line and its thin bar
constexpr float kMargin = 16;
constexpr float kTopGap = 3;  // above the panel (R13)
constexpr float kRadius = 4;  // of its corners
constexpr float kButtonLeft = 47, kButtonRight = 63, kButtonTop = 4, kButtonBottom = 20;  // between two headings

std::string as_clock(int seconds) {
  const int left = std::max(0, seconds);
  const int rest = left % 60;
  return std::to_string(left / 60) + (rest < 10 ? ":0" : ":") + std::to_string(rest);
}

// A rectangle with rounded corners (R13), as one block and single rows above and below it; the pixel where a row
// meets the curve is faded by the share of it that is inside.
void fill_rounded(std::vector<HudFill>& fills, const ScreenRect& area, float radius, unsigned long colour) {
  const int rows = static_cast<int>(radius + 0.5f);
  fills.push_back({{area.left, area.top + rows, area.right, area.bottom - rows}, colour});
  for (int row = 0; row < rows; ++row) {
    const float rise = rows - row - 0.5f;
    const float inset = rows - std::sqrt(static_cast<float>(rows * rows) - rise * rise);
    const float solid = std::ceil(inset);
    const unsigned long alpha = static_cast<unsigned long>((solid - inset) * (colour >> 24));
    const unsigned long faded = (alpha << 24) | (colour & 0x00FFFFFF);
    for (const float y : {area.top + row, area.bottom - row - 1}) {
      fills.push_back({{area.left + solid, y, area.right - solid, y + 1}, colour});
      fills.push_back({{area.left + solid - 1, y, area.left + solid, y + 1}, faded});
      fills.push_back({{area.right - solid, y, area.right - solid + 1, y + 1}, faded});
    }
  }
}

// Collects a layout; heights are given in units from the panel's top, sideways positions in pixels.
class HudSketch {
 public:
  HudSketch(int width, int height, float panel_width, float panel_height)
      : unit(height / 720.0f), centre(width / 2.0f), top(kTopGap * unit) {
    const float left = centre - panel_width / 2 * unit;
    layout.panel = {left, top, left + panel_width * unit, top + panel_height * unit};
    // The edge colour first; the background leaves a lip of it along the bottom.
    fill_rounded(layout.fills, layout.panel, kRadius * unit, kEdge);
    ScreenRect back = layout.panel;
    back.bottom -= 2 * unit;
    fill_rounded(layout.fills, back, kRadius * unit, kBack);
  }

  void fill(float x1, float y1, float x2, float y2, unsigned long colour) {
    layout.fills.push_back({{x1, top + y1 * unit, x2, top + y2 * unit}, colour});
  }

  void text(const std::string& what, float x, float y, float size, unsigned long colour,
            HudAlign align = HudAlign::Centre) {
    layout.texts.push_back({what, x, top + y * unit, size * unit, colour, align});
  }

  // A bar row's bar, filled by its value out of its max (for morale: the kills still needed, R4).
  void bar(float from, float to, float top, float bottom, const HudRow& row) {
    fill(from, top, to, bottom, kHudEmpty);
    const int filled = std::min(std::max(row.value, 0), row.max);
    if (filled > 0) fill(from, top, from + (to - from) * filled / row.max, bottom, kHudTheirs);
  }

  const float unit;
  const float centre;
  const float top;
  HudLayout layout;
};

void draw_button(HudLayout& layout, float unit, const ScreenRect& button, HudView view) {
  layout.fills.push_back({button, kEdge});
  layout.fills.push_back(
      {{button.left + unit, button.top + unit, button.right - unit, button.bottom - unit}, kButton});
  layout.texts.push_back({view == HudView::Kept ? "-" : "+", (button.left + button.right) / 2,
                          (button.top + button.bottom) / 2, 16 * unit, kWhite, HudAlign::Centre});
}

// The order drawn: lowest rank first, equal ranks in the order sent (mode/features R18, R19).
std::vector<HudRow> by_rank(const HudRecord& record) {
  std::vector<HudRow> rows = record.rows;
  std::stable_sort(rows.begin(), rows.end(), [](const HudRow& a, const HudRow& b) { return a.rank < b.rank; });
  return rows;
}

std::string as_count(const HudRow& row) { return std::to_string(row.value) + "/" + std::to_string(row.max); }

// The line the minimized panel gives a row (mode/features R19).
std::string in_short(const HudRow& row) {
  if (row.kind == "bar") return row.detail.empty() ? row.label : row.detail;
  if (row.kind == "timer") return row.label + " " + as_clock(row.value);
  if (row.kind == "counter") return row.label + " " + as_count(row);
  return row.label;
}

HudLayout lay_out_small(int width, int height, const HudRecord& record) {
  const std::vector<HudRow> rows = by_rank(record);
  const bool counting = record.win >= 0;
  const bool idle = !counting && rows.empty();
  float tall = kSmallHead + (counting || idle ? kSmallLine : 0);
  for (const HudRow& row : rows) tall += row.kind == "bar" ? kSmallBarLine : kSmallLine;
  HudSketch sketch(width, height, kSmallWidth, std::max(kSmallHeight, tall + 2));
  const float unit = sketch.unit;
  sketch.text(std::to_string(record.mine), sketch.centre - 100 * unit, 15, 26, kHudMine);
  sketch.text(as_clock(record.left), sketch.centre, 14, 21, kWhite);
  sketch.text(std::to_string(record.theirs), sketch.centre + 100 * unit, 15, 26, kHudTheirs);

  float from = kSmallHead;
  const auto line = [&](const std::string& what, unsigned long colour) {
    sketch.text(what, sketch.centre, from + 7, 14, colour);
    from += kSmallLine;
  };
  if (counting) line("Victory in " + std::to_string(record.win) + " s", kGold);
  if (idle) line("Hold all 3 points to win", kGrey);
  const float half = (kSmallWidth / 2 - kMargin / 2) * unit;
  for (const HudRow& row : rows) {
    line(in_short(row), row.kind == "message" ? kGold : kGrey);
    if (row.kind != "bar") continue;
    sketch.bar(sketch.centre - half, sketch.centre + half, from, from + 4, row);
    from += kSmallBarLine - kSmallLine;
  }
  return sketch.layout;
}

// One row below `from`, between the panel's margins. Returns where the next one starts.
float draw_row(HudSketch& sketch, float from, float left, float right, const HudRow& row) {
  sketch.fill(left, from, right, from + 1, kEdge);
  if (row.kind == "bar") {
    sketch.text(row.label, left, from + 15, 16, kWhite, HudAlign::Left);
    sketch.text(row.detail, right, from + 15, 14, kGrey, HudAlign::Right);
    sketch.bar(left, right, from + 28, from + 42, row);
    return from + kBarRow;
  }
  const std::string what = row.detail.empty() ? row.label : row.label + " - " + row.detail;
  sketch.text(what, left, from + 14, 15, row.kind == "message" ? kGold : kWhite, HudAlign::Left);
  if (row.kind == "timer") sketch.text(as_clock(row.value), right, from + 14, 15, kWhite, HudAlign::Right);
  if (row.kind == "counter") sketch.text(as_count(row), right, from + 14, 15, kWhite, HudAlign::Right);
  return from + kTextRow;
}

HudLayout lay_out_expanded(int width, int height, const HudRecord& record) {
  const std::vector<HudRow> rows = by_rank(record);
  float tall = kHeadHeight;
  for (const HudRow& row : rows) tall += row.kind == "bar" ? kBarRow : kTextRow;
  HudSketch sketch(width, height, kWidth, tall);
  const float unit = sketch.unit;
  const float centre = sketch.centre;
  const float inner_left = sketch.layout.panel.left + kMargin * unit;
  const float inner_width = (kWidth - 2 * kMargin) * unit;
  const float inner_right = inner_left + inner_width;
  const float column = inner_width / 3;
  const float middle[] = {inner_left + column / 2, centre, inner_right - column / 2};
  sketch.text("Your points", middle[0], 12, 15, kGrey);
  sketch.text("Time left", middle[1], 12, 15, kGrey);
  sketch.text("Enemy points", middle[2], 12, 15, kGrey);
  sketch.text(std::to_string(record.mine), middle[0], 35, 30, kHudMine);
  sketch.text(as_clock(record.left), middle[1], 35, 26, kWhite);
  sketch.text(std::to_string(record.theirs), middle[2], 35, 30, kHudTheirs);

  // One mark per victory point (R1).
  for (int mark = 0; mark < 3; ++mark) {
    const unsigned long colour =
        mark < record.mine ? kHudMine : (mark >= 3 - record.theirs ? kHudTheirs : kHudEmpty);
    const float from = inner_left + mark * column;
    sketch.fill(from + 2 * unit, 54, from + column - 2 * unit, 64, colour);
  }

  if (record.win >= 0) {
    sketch.text("Victory in " + std::to_string(record.win) + " s - keep all 3 points", centre, 80, 17, kGold);
  } else {
    sketch.text("Hold all 3 points for " + std::to_string(record.hold) + " s to win", centre, 80, 17, kWhite);
  }
  float from = kHeadHeight - 2;
  for (const HudRow& row : rows) from = draw_row(sketch, from, inner_left, inner_right, row);
  return sketch.layout;
}
}  // namespace

ScreenRect place_hud_button(int width, int height) {
  const float unit = height / 720.0f;
  const float centre = width / 2.0f;
  return {centre + kButtonLeft * unit, (kTopGap + kButtonTop) * unit, centre + kButtonRight * unit,
          (kTopGap + kButtonBottom) * unit};
}

HudLayout lay_out_hud(int width, int height, const HudRecord& record, HudView view) {
  HudLayout layout = view == HudView::Minimized ? lay_out_small(width, height, record)
                                                : lay_out_expanded(width, height, record);
  draw_button(layout, height / 720.0f, place_hud_button(width, height), view);
  return layout;
}
