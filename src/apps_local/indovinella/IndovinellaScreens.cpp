#include "IndovinellaScreens.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../ui/ToyboxTokens.h"

namespace indovinellaui {
namespace {

using indovinella::ArchiveTab;
using indovinella::Category;
using indovinella::CategoryFilter;
using indovinella::Difficulty;
using indovinella::Game;
using indovinella::KeyboardMode;

const fui::Paint kBlack = fui::Paint::solid(fui::Color::Black);
const fui::Paint kWhite = fui::Paint::solid(fui::Color::White);
const fui::Paint kLightGray = fui::Paint::dither(fui::Color::LightGray);
const fui::Paint kDarkGray = fui::Paint::dither(fui::Color::DarkGray);

bool pointInRect(const fui::Rect& r, int x, int y) {
  return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height;
}

void drawAlignedText(fui::DrawTarget& target, const fui::Rect& box, const char* text, fui::FontId font,
                     fui::Color color, fui::TextAlign align) {
  if (!text || text[0] == '\0') return;
  fui::TextStyle style;
  style.font = font;
  style.align = align;
  style.color = color;
  const int16_t lineH = target.lineHeight(font);
  const int16_t ty = static_cast<int16_t>(box.y + (box.height - lineH) / 2);
  target.text(fui::makeRect(box.x, ty, box.width, lineH), text, style);
}

void drawCenteredText(fui::DrawTarget& target, const fui::Rect& box, const char* text, fui::FontId font,
                      fui::Color color) {
  drawAlignedText(target, box, text, font, color, fui::TextAlign::Center);
}

void drawLeftText(fui::DrawTarget& target, const fui::Rect& box, const char* text, fui::FontId font,
                  fui::Color color) {
  drawAlignedText(target, box, text, font, color, fui::TextAlign::Left);
}

void drawRightText(fui::DrawTarget& target, const fui::Rect& box, const char* text, fui::FontId font,
                   fui::Color color) {
  drawAlignedText(target, box, text, font, color, fui::TextAlign::Right);
}

int16_t drawWrappedText(fui::DrawTarget& target, int16_t x, int16_t y, int16_t width, const char* text,
                        fui::FontId font, fui::Color color, int maxCharsPerLine, int maxLines, int16_t lineGap = 2) {
  if (!text || text[0] == '\0') return y;
  const int16_t lineH = target.lineHeight(font);
  fui::TextStyle style;
  style.font = font;
  style.align = fui::TextAlign::Left;
  style.color = color;

  const char* p = text;
  int16_t cy = y;
  int linesDrawn = 0;

  while (*p != '\0' && linesDrawn < maxLines) {
    while (*p == ' ') ++p;
    if (*p == '\0') break;

    int len = 0;
    int lastSpace = -1;
    while (p[len] != '\0' && len < maxCharsPerLine) {
      if (p[len] == ' ') lastSpace = len;
      ++len;
    }

    int take = len;
    if (p[len] != '\0' && lastSpace > 0) {
      take = lastSpace;
    }

    char buf[72] = {};
    const int cpy = std::min<int>(take, static_cast<int>(sizeof(buf) - 1));
    std::memcpy(buf, p, static_cast<size_t>(cpy));
    buf[cpy] = '\0';

    target.text(fui::makeRect(x, cy, width, lineH), buf, style);
    cy = static_cast<int16_t>(cy + lineH + lineGap);
    ++linesDrawn;
    p += take;
  }
  return cy;
}

// 1-bit procedural Bresenham line built purely on target.fill() so it renders identically on device & host.
void drawLine1Bit(fui::DrawTarget& target, int x0, int y0, int x1, int y1, int16_t thickness, const fui::Paint& paint) {
  int dx = std::abs(x1 - x0);
  int dy = -std::abs(y1 - y0);
  int sx = (x0 < x1) ? 1 : -1;
  int sy = (y0 < y1) ? 1 : -1;
  int err = dx + dy;
  const int half = thickness / 2;

  for (;;) {
    target.fill(fui::makeRect(static_cast<int16_t>(x0 - half), static_cast<int16_t>(y0 - half), thickness, thickness),
                paint, 0);
    if (x0 == x1 && y0 == y1) break;
    const int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void drawFilledDot(fui::DrawTarget& target, int16_t cx, int16_t cy, int16_t r, const fui::Paint& paint) {
  target.fill(fui::makeRect(static_cast<int16_t>(cx - r), static_cast<int16_t>(cy - r), static_cast<int16_t>(r * 2),
                            static_cast<int16_t>(r * 2)),
              paint, r);
}

void drawCircleOutline(fui::DrawTarget& target, int16_t cx, int16_t cy, int16_t r, int16_t strokeW,
                       const fui::Paint& paint) {
  target.stroke(fui::makeRect(static_cast<int16_t>(cx - r), static_cast<int16_t>(cy - r), static_cast<int16_t>(r * 2),
                              static_cast<int16_t>(r * 2)),
                paint, strokeW, r);
}

void drawTriangle(fui::DrawTarget& target, int16_t cx, int16_t cy, int16_t r, bool filled) {
  const int16_t xTop = cx;
  const int16_t yTop = static_cast<int16_t>(cy - r);
  const int16_t xL = static_cast<int16_t>(cx - r);
  const int16_t xR = static_cast<int16_t>(cx + r);
  const int16_t yBot = static_cast<int16_t>(cy + r);
  if (filled) {
    const int16_t h = static_cast<int16_t>(yBot - yTop);
    for (int16_t row = 0; row <= h; ++row) {
      const int16_t halfW = static_cast<int16_t>((row * r) / std::max<int16_t>(1, h));
      target.fill(fui::makeRect(static_cast<int16_t>(cx - halfW), static_cast<int16_t>(yTop + row),
                                static_cast<int16_t>(halfW * 2 + 1), 1),
                  kBlack, 0);
    }
  } else {
    drawLine1Bit(target, xTop, yTop, xL, yBot, 2, kBlack);
    drawLine1Bit(target, xTop, yTop, xR, yBot, 2, kBlack);
    drawLine1Bit(target, xL, yBot, xR, yBot, 2, kBlack);
  }
}

void drawDiamond(fui::DrawTarget& target, int16_t cx, int16_t cy, int16_t r, bool filled) {
  if (filled) {
    for (int16_t dy = -r; dy <= r; ++dy) {
      const int16_t halfW = static_cast<int16_t>(r - std::abs(dy));
      target.fill(fui::makeRect(static_cast<int16_t>(cx - halfW), static_cast<int16_t>(cy + dy),
                                static_cast<int16_t>(halfW * 2 + 1), 1),
                  kBlack, 0);
    }
  } else {
    drawLine1Bit(target, cx, cy - r, cx + r, cy, 2, kBlack);
    drawLine1Bit(target, cx + r, cy, cx, cy + r, 2, kBlack);
    drawLine1Bit(target, cx, cy + r, cx - r, cy, 2, kBlack);
    drawLine1Bit(target, cx - r, cy, cx, cy - r, 2, kBlack);
  }
}

void drawShapeGlyph(fui::DrawTarget& target, int16_t cx, int16_t cy, int16_t r, int shapeCode) {
  const int kind = shapeCode % 4;
  const bool filled = ((shapeCode / 4) % 2) != 0;
  switch (kind) {
    case 0:  // Circle
      if (filled) {
        drawFilledDot(target, cx, cy, r, kBlack);
      } else {
        drawCircleOutline(target, cx, cy, r, 2, kBlack);
      }
      break;
    case 1:  // Square
      if (filled) {
        target.fill(fui::makeRect(static_cast<int16_t>(cx - r), static_cast<int16_t>(cy - r),
                                  static_cast<int16_t>(r * 2), static_cast<int16_t>(r * 2)),
                    kBlack, 0);
      } else {
        target.stroke(fui::makeRect(static_cast<int16_t>(cx - r), static_cast<int16_t>(cy - r),
                                    static_cast<int16_t>(r * 2), static_cast<int16_t>(r * 2)),
                      kBlack, 2, 0);
      }
      break;
    case 2:  // Triangle
      drawTriangle(target, cx, cy, r, filled);
      break;
    case 3:  // Diamond
      drawDiamond(target, cx, cy, r, filled);
      break;
  }
}

void drawClockIcon(fui::DrawTarget& target, int16_t cx, int16_t cy, int16_t r, const fui::Paint& paint) {
  drawCircleOutline(target, cx, cy, r, 2, paint);
  target.fill(fui::makeRect(static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy - r + 4), 2,
                            static_cast<int16_t>(r - 3)),
              paint, 0);
  target.fill(fui::makeRect(cx, static_cast<int16_t>(cy - 1), static_cast<int16_t>(r - 4), 2), paint, 0);
}

void drawRadio(fui::DrawTarget& target, int16_t rx, int16_t ry, bool selected) {
  target.stroke(fui::makeRect(rx, ry, 20, 20), selected ? kWhite : kBlack, 2, 0);
  if (selected) {
    target.fill(fui::makeRect(static_cast<int16_t>(rx + 5), static_cast<int16_t>(ry + 5), 10, 10), kWhite, 0);
  }
}

void drawHeaderBand(toybox::Frame& frame, const fui::Rect& area, const char* title, bool withMenuBtn,
                    const char* rightText, bool rightBoxWhite, ActionId rightAction) {
  auto& target = frame.target();
  const int16_t bandH = 60;
  const fui::Rect band = fui::makeRect(area.x, area.y, area.width, bandH);
  target.fill(band, kBlack, 0);

  if (withMenuBtn) {
    const fui::Rect menuBtn = fui::makeRect(static_cast<int16_t>(area.x + 14), static_cast<int16_t>(area.y + 10), 106, 40);
    target.stroke(menuBtn, kWhite, 2, 0);
    for (int i = 0; i < 3; ++i) {
      target.fill(fui::makeRect(static_cast<int16_t>(menuBtn.x + 10), static_cast<int16_t>(menuBtn.y + 12 + i * 7), 15, 3),
                  kWhite, 0);
    }
    drawLeftText(target, fui::makeRect(static_cast<int16_t>(menuBtn.x + 32), menuBtn.y, 68, 40), "MENU",
                 toybox::kTileFont, fui::Color::White);
    frame.hit(menuBtn, ActionOpenMenu, 0);

    drawCenteredText(target, fui::makeRect(static_cast<int16_t>(area.x + 124), area.y,
                                           static_cast<int16_t>(area.width - 248), bandH),
                     title, toybox::kDisplayFont, fui::Color::White);
  } else {
    drawLeftText(target, fui::makeRect(static_cast<int16_t>(area.x + 16), area.y,
                                       static_cast<int16_t>(area.width - 140), bandH),
                 title, toybox::kDisplayFont, fui::Color::White);
  }

  if (rightText && rightText[0] != '\0') {
    if (rightAction != ActionNone) {
      const int16_t bw = 44;
      const fui::Rect rbox = fui::makeRect(static_cast<int16_t>(area.x + area.width - 14 - bw),
                                           static_cast<int16_t>(area.y + 10), bw, 40);
      target.stroke(rbox, kWhite, 2, 0);
      drawCenteredText(target, rbox, rightText, toybox::kUiFont, fui::Color::White);
      frame.hit(rbox, rightAction, 0);
    } else if (rightBoxWhite) {
      const int16_t bw = 96;
      const fui::Rect rbox = fui::makeRect(static_cast<int16_t>(area.x + area.width - 14 - bw),
                                           static_cast<int16_t>(area.y + 10), bw, 40);
      target.fill(rbox, kWhite, 0);
      drawCenteredText(target, rbox, rightText, toybox::kDisplayFont, fui::Color::Black);
    } else {
      drawRightText(target, fui::makeRect(static_cast<int16_t>(area.x + area.width - 134), area.y, 120, bandH),
                    rightText, toybox::kTileFont, fui::Color::White);
    }
  }
}

void drawDiagram(fui::DrawTarget& target, const fui::Rect& box, const indovinella::RiddleEntry& r) {
  switch (r.diagramKind) {
    case 1: {  // RavenDots3x3
      const int16_t cell = 64;
      const int16_t side = cell * 3;
      const int16_t x0 = static_cast<int16_t>(box.x + (box.width - side) / 2);
      const int16_t y0 = static_cast<int16_t>(box.y + (box.height - side) / 2);
      for (int idx = 0; idx < 9; ++idx) {
        const int row = idx / 3;
        const int col = idx % 3;
        const int16_t cx0 = static_cast<int16_t>(x0 + col * cell);
        const int16_t cy0 = static_cast<int16_t>(y0 + row * cell);
        target.fill(fui::makeRect(cx0, cy0, cell, cell), kWhite, 0);
        target.stroke(fui::makeRect(cx0, cy0, cell, cell), kBlack, 2, 0);
        const int cnt = r.params[idx];
        if (cnt < 0) {
          target.fill(fui::makeRect(static_cast<int16_t>(cx0 + 3), static_cast<int16_t>(cy0 + 3),
                                    static_cast<int16_t>(cell - 6), static_cast<int16_t>(cell - 6)),
                      kLightGray, 0);
          target.fill(fui::makeRect(static_cast<int16_t>(cx0 + 12), static_cast<int16_t>(cy0 + 12),
                                    static_cast<int16_t>(cell - 24), static_cast<int16_t>(cell - 24)),
                      kWhite, 0);
          drawCenteredText(target, fui::makeRect(cx0, cy0, cell, cell), "?", toybox::kDisplayFont, fui::Color::Black);
        } else {
          const int16_t mx = static_cast<int16_t>(cx0 + cell / 2);
          const int16_t my = static_cast<int16_t>(cy0 + cell / 2);
          const int16_t dotR = 6;
          static constexpr int8_t kOff[6][6][2] = {
              {{0, 0}},
              {{-14, 0}, {14, 0}},
              {{-15, 11}, {0, -12}, {15, 11}},
              {{-14, -14}, {14, -14}, {-14, 14}, {14, 14}},
              {{-15, -15}, {15, -15}, {0, 0}, {-15, 15}, {15, 15}},
              {{-15, -16}, {15, -16}, {-15, 0}, {15, 0}, {-15, 16}, {15, 16}},
          };
          const int clamped = std::clamp(cnt, 1, 6);
          for (int d = 0; d < clamped; ++d) {
            drawFilledDot(target, static_cast<int16_t>(mx + kOff[clamped - 1][d][0]),
                          static_cast<int16_t>(my + kOff[clamped - 1][d][1]), dotR, kBlack);
          }
        }
      }
      target.stroke(fui::makeRect(x0, y0, side, side), kBlack, 3, 0);
      break;
    }
    case 2: {  // ShapeMatrix3x3
      const int16_t cell = 64;
      const int16_t side = cell * 3;
      const int16_t x0 = static_cast<int16_t>(box.x + (box.width - side) / 2);
      const int16_t y0 = static_cast<int16_t>(box.y + (box.height - side) / 2);
      for (int idx = 0; idx < 9; ++idx) {
        const int row = idx / 3;
        const int col = idx % 3;
        const int16_t cx0 = static_cast<int16_t>(x0 + col * cell);
        const int16_t cy0 = static_cast<int16_t>(y0 + row * cell);
        target.fill(fui::makeRect(cx0, cy0, cell, cell), kWhite, 0);
        target.stroke(fui::makeRect(cx0, cy0, cell, cell), kBlack, 2, 0);
        if (r.params[idx] < 0) {
          target.fill(fui::makeRect(static_cast<int16_t>(cx0 + 3), static_cast<int16_t>(cy0 + 3),
                                    static_cast<int16_t>(cell - 6), static_cast<int16_t>(cell - 6)),
                      kLightGray, 0);
          target.fill(fui::makeRect(static_cast<int16_t>(cx0 + 12), static_cast<int16_t>(cy0 + 12),
                                    static_cast<int16_t>(cell - 24), static_cast<int16_t>(cell - 24)),
                      kWhite, 0);
          drawCenteredText(target, fui::makeRect(cx0, cy0, cell, cell), "?", toybox::kDisplayFont, fui::Color::Black);
        } else {
          drawShapeGlyph(target, static_cast<int16_t>(cx0 + cell / 2), static_cast<int16_t>(cy0 + cell / 2), 18,
                         r.params[idx]);
        }
      }
      target.stroke(fui::makeRect(x0, y0, side, side), kBlack, 3, 0);
      break;
    }
    case 3: {  // ClockFace
      const int16_t rad = 82;
      const int16_t cx = static_cast<int16_t>(box.x + box.width / 2);
      const int16_t cy = static_cast<int16_t>(box.y + box.height / 2);
      drawCircleOutline(target, cx, cy, rad, 3, kBlack);
      // 12 hour tick marks
      constexpr float kPi = 3.14159265f;
      for (int h = 0; h < 12; ++h) {
        const float ang = (static_cast<float>(h) * 30.0f - 90.0f) * kPi / 180.0f;
        const int x1 = cx + static_cast<int>(std::cos(ang) * (rad - 12));
        const int y1 = cy + static_cast<int>(std::sin(ang) * (rad - 12));
        const int x2 = cx + static_cast<int>(std::cos(ang) * (rad - 4));
        const int y2 = cy + static_cast<int>(std::sin(ang) * (rad - 4));
        drawLine1Bit(target, x1, y1, x2, y2, (h % 3 == 0) ? 3 : 2, kBlack);
      }
      const int hr = r.params[0];
      const int mn = r.params[1];
      const float minAng = (static_cast<float>(mn) * 6.0f - 90.0f) * kPi / 180.0f;
      const float hrAng = ((static_cast<float>(hr % 12) + static_cast<float>(mn) / 60.0f) * 30.0f - 90.0f) * kPi / 180.0f;
      drawLine1Bit(target, cx, cy, cx + static_cast<int>(std::cos(minAng) * (rad - 18)),
                   cy + static_cast<int>(std::sin(minAng) * (rad - 18)), 3, kBlack);
      drawLine1Bit(target, cx, cy, cx + static_cast<int>(std::cos(hrAng) * (rad - 36)),
                   cy + static_cast<int>(std::sin(hrAng) * (rad - 36)), 5, kBlack);
      drawFilledDot(target, cx, cy, 5, kBlack);
      break;
    }
    case 4: {  // BalanceScale (2 rows of equations drawn as crisp 1-bit balance beams)
      const int16_t rowH = 88;
      const int16_t startY = static_cast<int16_t>(box.y + (box.height - 2 * rowH) / 2);
      for (int b = 0; b < 2; ++b) {
        const int16_t by = static_cast<int16_t>(startY + b * rowH);
        const int16_t beamY = static_cast<int16_t>(by + 58);
        const int16_t cx = static_cast<int16_t>(box.x + box.width / 2);
        // Fulcrum triangle
        drawTriangle(target, cx, static_cast<int16_t>(beamY + 12), 10, true);
        // Horizontal beam
        target.fill(fui::makeRect(static_cast<int16_t>(cx - 120), beamY, 240, 3), kBlack, 0);
        // Left pan shapes
        const int cnt = r.params[b * 3 + 0];
        const int shp = r.params[b * 3 + 1];
        const int val = r.params[b * 3 + 2];
        if (b == 1 && cnt == 1 && shp == 2) {
          // Special case: 1 circle + 1 triangle
          drawShapeGlyph(target, static_cast<int16_t>(cx - 86), static_cast<int16_t>(beamY - 22), 14, 0);
          drawShapeGlyph(target, static_cast<int16_t>(cx - 46), static_cast<int16_t>(beamY - 22), 14, 2);
        } else {
          for (int k = 0; k < cnt; ++k) {
            const int16_t sx = static_cast<int16_t>(cx - 102 + k * 34);
            drawShapeGlyph(target, sx, static_cast<int16_t>(beamY - 22), 13, shp);
          }
        }
        // Right pan numeric weight box
        char wbuf[12];
        std::snprintf(wbuf, sizeof(wbuf), "%d", val);
        const fui::Rect wbox = fui::makeRect(static_cast<int16_t>(cx + 42), static_cast<int16_t>(beamY - 40), 66, 36);
        target.fill(wbox, kBlack, 0);
        drawCenteredText(target, wbox, wbuf, toybox::kDisplayFont, fui::Color::White);
      }
      break;
    }
    case 5: {  // GridNum3x3
      const int16_t cell = 64;
      const int16_t side = cell * 3;
      const int16_t x0 = static_cast<int16_t>(box.x + (box.width - side) / 2);
      const int16_t y0 = static_cast<int16_t>(box.y + (box.height - side) / 2);
      for (int idx = 0; idx < 9; ++idx) {
        const int row = idx / 3;
        const int col = idx % 3;
        const int16_t cx0 = static_cast<int16_t>(x0 + col * cell);
        const int16_t cy0 = static_cast<int16_t>(y0 + row * cell);
        target.fill(fui::makeRect(cx0, cy0, cell, cell), kWhite, 0);
        target.stroke(fui::makeRect(cx0, cy0, cell, cell), kBlack, 2, 0);
        if (r.params[idx] < 0) {
          target.fill(fui::makeRect(static_cast<int16_t>(cx0 + 3), static_cast<int16_t>(cy0 + 3),
                                    static_cast<int16_t>(cell - 6), static_cast<int16_t>(cell - 6)),
                      kLightGray, 0);
          target.fill(fui::makeRect(static_cast<int16_t>(cx0 + 12), static_cast<int16_t>(cy0 + 12),
                                    static_cast<int16_t>(cell - 24), static_cast<int16_t>(cell - 24)),
                      kWhite, 0);
          drawCenteredText(target, fui::makeRect(cx0, cy0, cell, cell), "?", toybox::kDisplayFont, fui::Color::Black);
        } else {
          char nbuf[12];
          std::snprintf(nbuf, sizeof(nbuf), "%d", static_cast<int>(r.params[idx]));
          drawCenteredText(target, fui::makeRect(cx0, cy0, cell, cell), nbuf, toybox::kDisplayFont, fui::Color::Black);
        }
      }
      target.stroke(fui::makeRect(x0, y0, side, side), kBlack, 3, 0);
      break;
    }
    case 6: {  // SquaresGrid NxN
      const int n = std::clamp<int>(r.params[0], 2, 4);
      const int16_t side = 180;
      const int16_t cell = static_cast<int16_t>(side / n);
      const int16_t actualSide = static_cast<int16_t>(cell * n);
      const int16_t x0 = static_cast<int16_t>(box.x + (box.width - actualSide) / 2);
      const int16_t y0 = static_cast<int16_t>(box.y + (box.height - actualSide) / 2);
      target.fill(fui::makeRect(x0, y0, actualSide, actualSide), kWhite, 0);
      for (int i = 1; i < n; ++i) {
        target.fill(fui::makeRect(static_cast<int16_t>(x0 + i * cell), y0, 2, actualSide), kBlack, 0);
        target.fill(fui::makeRect(x0, static_cast<int16_t>(y0 + i * cell), actualSide, 2), kBlack, 0);
      }
      target.stroke(fui::makeRect(x0, y0, actualSide, actualSide), kBlack, 3, 0);
      break;
    }
    default:
      break;
  }
}

void drawKeyboard(toybox::Frame& frame, const fui::Rect& area, int16_t topY, const Game& game, ScreenLayout& layout) {
  auto& target = frame.target();
  const int16_t mx = 14;
  const int16_t cw = static_cast<int16_t>(area.width - 2 * mx);
  const int16_t baseX = static_cast<int16_t>(area.x + mx);

  if (game.keyboardMode() == KeyboardMode::Alpha) {
    static constexpr const char* kRows[3] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
    const int16_t keyH = 52;
    const int16_t gap = 4;

    // Row 0: 10 keys
    const int16_t kw0 = static_cast<int16_t>((cw - 9 * gap) / 10);
    const int16_t rx0 = static_cast<int16_t>(baseX + (cw - (10 * kw0 + 9 * gap)) / 2);
    for (int i = 0; i < 10; ++i) {
      const fui::Rect r = fui::makeRect(static_cast<int16_t>(rx0 + i * (kw0 + gap)), topY, kw0, keyH);
      target.fill(r, kWhite, 0);
      target.stroke(r, kBlack, 2, 0);
      char s[2] = {kRows[0][i], '\0'};
      drawCenteredText(target, r, s, toybox::kDisplayFont, fui::Color::Black);
      if (layout.keyCount < ScreenLayout::kMaxKeys) layout.keys[layout.keyCount++] = {r, kRows[0][i]};
    }

    // Row 1: 9 keys
    const int16_t y1 = static_cast<int16_t>(topY + keyH + gap);
    const int16_t kw1 = 44;
    const int16_t rx1 = static_cast<int16_t>(baseX + (cw - (9 * kw1 + 8 * gap)) / 2);
    for (int i = 0; i < 9; ++i) {
      const fui::Rect r = fui::makeRect(static_cast<int16_t>(rx1 + i * (kw1 + gap)), y1, kw1, keyH);
      target.fill(r, kWhite, 0);
      target.stroke(r, kBlack, 2, 0);
      char s[2] = {kRows[1][i], '\0'};
      drawCenteredText(target, r, s, toybox::kDisplayFont, fui::Color::Black);
      if (layout.keyCount < ScreenLayout::kMaxKeys) layout.keys[layout.keyCount++] = {r, kRows[1][i]};
    }

    // Row 2: [123] + 7 keys + [CANC]
    const int16_t y2 = static_cast<int16_t>(y1 + keyH + gap);
    const int16_t sideW = 62;
    const int16_t kw2 = 44;
    const int16_t row2W = static_cast<int16_t>(sideW + gap + 7 * kw2 + 6 * gap + gap + sideW);
    const int16_t rx2 = static_cast<int16_t>(baseX + (cw - row2W) / 2);

    const fui::Rect r123 = fui::makeRect(rx2, y2, sideW, keyH);
    target.fill(r123, kWhite, 0);
    target.stroke(r123, kBlack, 2, 0);
    drawCenteredText(target, r123, "123", toybox::kTileFont, fui::Color::Black);
    frame.hit(r123, ActionToggleKb, 0);

    int16_t xcur = static_cast<int16_t>(rx2 + sideW + gap);
    for (int i = 0; i < 7; ++i) {
      const fui::Rect r = fui::makeRect(xcur, y2, kw2, keyH);
      target.fill(r, kWhite, 0);
      target.stroke(r, kBlack, 2, 0);
      char s[2] = {kRows[2][i], '\0'};
      drawCenteredText(target, r, s, toybox::kDisplayFont, fui::Color::Black);
      if (layout.keyCount < ScreenLayout::kMaxKeys) layout.keys[layout.keyCount++] = {r, kRows[2][i]};
      xcur = static_cast<int16_t>(xcur + kw2 + gap);
    }

    const fui::Rect rCanc = fui::makeRect(xcur, y2, sideW, keyH);
    target.fill(rCanc, kWhite, 0);
    target.stroke(rCanc, kBlack, 2, 0);
    drawCenteredText(target, rCanc, "CANC", toybox::kTileFont, fui::Color::Black);
    frame.hit(rCanc, ActionBackspace, 0);

    // Single hit region covering the 26 letter keys (dispatched via keyAt)
    frame.hit(fui::makeRect(rx0, topY, static_cast<int16_t>(10 * kw0 + 9 * gap), static_cast<int16_t>(3 * keyH + 2 * gap)),
              ActionKeyboard, 0);

    // Row 3: Action bar [INDIZIO] [SPAZIO] [ARRESA/SALTA] [INVIA]
    const int16_t y3 = static_cast<int16_t>(y2 + keyH + 8);
    const int16_t bh = 52;
    const int16_t wInd = 104;
    const int16_t wSp = 114;
    const int16_t wSol = 96;
    const int16_t wOk = static_cast<int16_t>(cw - wInd - wSp - wSol - 18);

    const fui::Rect rInd = fui::makeRect(baseX, y3, wInd, bh);
    const bool canHint = !game.isTimedMode() && game.hintsRevealed() < 2;
    target.fill(rInd, canHint ? kWhite : kLightGray, 0);
    target.stroke(rInd, kBlack, 2, 0);
    drawCenteredText(target, rInd, game.isTimedMode() ? "--" : "INDIZIO", toybox::kTileFont, fui::Color::Black);
    if (canHint) frame.hit(rInd, ActionHint, 0);

    const fui::Rect rSp = fui::makeRect(static_cast<int16_t>(baseX + wInd + 6), y3, wSp, bh);
    target.fill(rSp, kWhite, 0);
    target.stroke(rSp, kBlack, 2, 0);
    drawCenteredText(target, rSp, "SPAZIO", toybox::kTileFont, fui::Color::Black);
    frame.hit(rSp, ActionSpace, 0);

    const fui::Rect rSol = fui::makeRect(static_cast<int16_t>(rSp.x + wSp + 6), y3, wSol, bh);
    target.fill(rSol, kWhite, 0);
    target.stroke(rSol, kBlack, 2, 0);
    drawCenteredText(target, rSol, game.isTimedMode() ? "SALTA" : "ARRESA", toybox::kTileFont, fui::Color::Black);
    frame.hit(rSol, ActionGiveUp, 0);

    const fui::Rect rOk = fui::makeRect(static_cast<int16_t>(rSol.x + wSol + 6), y3, wOk, bh);
    target.fill(rOk, kBlack, 0);
    drawCenteredText(target, rOk, "INVIA", toybox::kDisplayFont, fui::Color::White);
    frame.hit(rOk, ActionSubmit, 0);
  } else {
    // 2x5 big numeric keypad (Sudoku style)
    const int16_t kw = 84;
    const int16_t kh = 66;
    const int16_t gx = 8;
    const int16_t gy = 8;
    const int16_t padW = static_cast<int16_t>(5 * kw + 4 * gx);
    const int16_t px0 = static_cast<int16_t>(area.x + (area.width - padW) / 2);
    static constexpr char kDigits[10] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '0'};
    for (int i = 0; i < 10; ++i) {
      const int col = i % 5;
      const int row = i / 5;
      const fui::Rect r = fui::makeRect(static_cast<int16_t>(px0 + col * (kw + gx)),
                                        static_cast<int16_t>(topY + row * (kh + gy)), kw, kh);
      target.fill(r, kWhite, 0);
      target.stroke(r, kBlack, 3, 0);
      char s[2] = {kDigits[i], '\0'};
      drawCenteredText(target, r, s, toybox::kDisplayFont, fui::Color::Black);
      if (layout.keyCount < ScreenLayout::kMaxKeys) layout.keys[layout.keyCount++] = {r, kDigits[i]};
    }
    frame.hit(fui::makeRect(px0, topY, padW, static_cast<int16_t>(2 * kh + gy)), ActionKeyboard, 0);

    // Bottom action row: [ABC] [CANC] [INDIZIO/SALTA] [INVIA]
    const int16_t y3 = static_cast<int16_t>(topY + 2 * (kh + gy) + 8);
    const int16_t bh = 54;
    const int16_t wAbc = 82;
    const int16_t wCanc = 86;
    const int16_t wSol = 114;
    const int16_t wOk = static_cast<int16_t>(padW - wAbc - wCanc - wSol - 18);

    const fui::Rect rAbc = fui::makeRect(px0, y3, wAbc, bh);
    target.fill(rAbc, kWhite, 0);
    target.stroke(rAbc, kBlack, 2, 0);
    drawCenteredText(target, rAbc, "ABC", toybox::kTileFont, fui::Color::Black);
    frame.hit(rAbc, ActionToggleKb, 0);

    const fui::Rect rCanc = fui::makeRect(static_cast<int16_t>(px0 + wAbc + 6), y3, wCanc, bh);
    target.fill(rCanc, kWhite, 0);
    target.stroke(rCanc, kBlack, 2, 0);
    drawCenteredText(target, rCanc, "CANC", toybox::kTileFont, fui::Color::Black);
    frame.hit(rCanc, ActionBackspace, 0);

    const fui::Rect rSol = fui::makeRect(static_cast<int16_t>(rCanc.x + wCanc + 6), y3, wSol, bh);
    target.fill(rSol, kWhite, 0);
    target.stroke(rSol, kBlack, 2, 0);
    if (game.isTimedMode()) {
      drawCenteredText(target, rSol, "SALTA", toybox::kTileFont, fui::Color::Black);
      frame.hit(rSol, ActionGiveUp, 0);
    } else if (game.hintsRevealed() < 2) {
      drawCenteredText(target, rSol, "INDIZIO", toybox::kTileFont, fui::Color::Black);
      frame.hit(rSol, ActionHint, 0);
    } else {
      drawCenteredText(target, rSol, "ARRESA", toybox::kTileFont, fui::Color::Black);
      frame.hit(rSol, ActionGiveUp, 0);
    }

    const fui::Rect rOk = fui::makeRect(static_cast<int16_t>(rSol.x + wSol + 6), y3, wOk, bh);
    target.fill(rOk, kBlack, 0);
    drawCenteredText(target, rOk, "INVIA", toybox::kDisplayFont, fui::Color::White);
    frame.hit(rOk, ActionSubmit, 0);
  }
}

void drawArchiveTabs(toybox::Frame& frame, const fui::Rect& area, ArchiveTab active) {
  auto& target = frame.target();
  const int16_t mx = 16;
  const int16_t cw = static_cast<int16_t>(area.width - 2 * mx);
  const int16_t gap = 8;
  const int16_t tw = static_cast<int16_t>((cw - 2 * gap) / 3);
  const int16_t ty = static_cast<int16_t>(area.y + 72);
  const int16_t th = 42;
  static constexpr const char* kNames[3] = {"RESIDUI", "PROFILO", "TOP 10"};
  for (int i = 0; i < 3; ++i) {
    const fui::Rect tab = fui::makeRect(static_cast<int16_t>(area.x + mx + i * (tw + gap)), ty, tw, th);
    const bool act = (static_cast<int>(active) == i);
    target.fill(tab, act ? kBlack : kWhite, 0);
    target.stroke(tab, kBlack, 3, 0);
    drawCenteredText(target, tab, kNames[i], toybox::kTileFont, act ? fui::Color::White : fui::Color::Black);
    frame.hit(tab, ActionArchiveTab, i);
  }
}

}  // namespace

char keyAt(const ScreenLayout& layout, int x, int y) {
  for (int i = 0; i < layout.keyCount; ++i) {
    if (pointInRect(layout.keys[i].rect, x, y)) return layout.keys[i].ch;
  }
  return 0;
}

ScreenLayout buildMenu(toybox::Screen& screen, const Game& game) {
  ScreenLayout layout;
  auto& frame = screen.frame();
  auto& target = frame.target();
  const fui::Rect area = frame.safeRect();

  drawHeaderBand(frame, area, "INDOVINELLA", false, "120 ENIGMI", false, ActionNone);

  const int16_t mx = 16;
  const int16_t contentX = static_cast<int16_t>(area.x + mx);
  const int16_t cw = static_cast<int16_t>(area.width - 2 * mx);

  drawLeftText(target, fui::makeRect(contentX, static_cast<int16_t>(area.y + 70), cw, 22), "DIFFICOLTA",
               toybox::kTileFont, fui::Color::Black);

  int16_t y = static_cast<int16_t>(area.y + 96);
  for (int i = 0; i < indovinella::kDifficultyCount; ++i) {
    const Difficulty d = static_cast<Difficulty>(i);
    const bool sel = (game.difficulty() == d);
    const int16_t ch = 68;
    const fui::Rect card = fui::makeRect(contentX, y, cw, ch);
    target.fill(card, sel ? kBlack : kWhite, 0);
    target.stroke(card, kBlack, 3, 0);
    const fui::Color fg = sel ? fui::Color::White : fui::Color::Black;
    drawLeftText(target, fui::makeRect(static_cast<int16_t>(card.x + 14), static_cast<int16_t>(card.y + 8),
                                       static_cast<int16_t>(cw - 60), 28),
                 indovinella::difficultyName(d), toybox::kUiFont, fg);
    char sub[64];
    std::snprintf(sub, sizeof(sub), "%s  |  %d/%d rimasti", indovinella::difficultySubLabel(d),
                  game.remainingForDifficulty(d), game.totalForDifficulty(d));
    drawLeftText(target, fui::makeRect(static_cast<int16_t>(card.x + 14), static_cast<int16_t>(card.y + 38),
                                       static_cast<int16_t>(cw - 60), 22),
                 sub, toybox::kTileFont, fg);
    drawRadio(target, static_cast<int16_t>(card.x + cw - 34), static_cast<int16_t>(card.y + (ch - 20) / 2), sel);
    frame.hit(card, ActionMenuDifficulty, i);
    y = static_cast<int16_t>(y + ch + 10);
  }

  drawLeftText(target, fui::makeRect(contentX, static_cast<int16_t>(y + 4), cw, 22), "CATEGORIA (MODALITA LIBERA)",
               toybox::kTileFont, fui::Color::Black);
  y = static_cast<int16_t>(y + 28);

  static constexpr const char* kFreeLabels[6] = {"RANDOM (5)", "LOGICA", "LATERALE", "VISIVO", "NUMERICO", "VERBALE"};
  const int16_t gap = 8;
  const int16_t chipW = static_cast<int16_t>((cw - 2 * gap) / 3);
  const int16_t chipH = 44;
  for (int i = 0; i < 6; ++i) {
    const int row = i / 3;
    const int col = i % 3;
    const fui::Rect chip = fui::makeRect(static_cast<int16_t>(contentX + col * (chipW + gap)),
                                         static_cast<int16_t>(y + row * (chipH + gap)), chipW, chipH);
    const bool sel = (static_cast<int>(game.categoryFilter()) == i);
    target.fill(chip, sel ? kBlack : kWhite, 0);
    target.stroke(chip, kBlack, 2, 0);
    drawCenteredText(target, chip, kFreeLabels[i], toybox::kTileFont, sel ? fui::Color::White : fui::Color::Black);
    frame.hit(chip, ActionMenuCategory, i);
  }

  y = static_cast<int16_t>(y + 2 * (chipH + gap) + 4);
  const int16_t rh = 50;
  const fui::Rect rifBox = fui::makeRect(contentX, y, cw, rh);
  const bool rifSel = (game.categoryFilter() == CategoryFilter::Riflesso);
  target.fill(rifBox, rifSel ? kBlack : kWhite, 0);
  target.stroke(rifBox, kBlack, 3, 0);
  const fui::Color rifFg = rifSel ? fui::Color::White : fui::Color::Black;
  drawClockIcon(target, static_cast<int16_t>(rifBox.x + 24), static_cast<int16_t>(rifBox.y + rh / 2), 10,
                rifSel ? kWhite : kBlack);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(rifBox.x + 44), rifBox.y, 240, rh), "RIFLESSO  (A TEMPO)",
               toybox::kTileFont, rifFg);
  char rifRem[32];
  std::snprintf(rifRem, sizeof(rifRem), "%d/%d RIMASTI", game.remainingCount(game.difficulty(), Category::Riflesso),
                game.totalCount(game.difficulty(), Category::Riflesso));
  drawRightText(target, fui::makeRect(static_cast<int16_t>(rifBox.x + cw - 154), rifBox.y, 140, rh), rifRem,
                toybox::kTileFont, rifFg);
  frame.hit(rifBox, ActionMenuCategory, static_cast<int>(CategoryFilter::Riflesso));

  // Divider + ARCHIVIO & PROFILO card
  y = static_cast<int16_t>(y + rh + 14);
  target.fill(fui::makeRect(contentX, y, cw, 3), kBlack, 0);
  y = static_cast<int16_t>(y + 12);

  const int16_t ah = 84;
  const fui::Rect archRect = fui::makeRect(contentX, y, cw, ah);
  target.fill(archRect, kWhite, 0);
  target.stroke(archRect, kBlack, 3, 0);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(archRect.x + 14), static_cast<int16_t>(archRect.y + 10), 300, 28),
               "ARCHIVIO & PROFILO", toybox::kUiFont, fui::Color::Black);
  drawRightText(target, fui::makeRect(static_cast<int16_t>(archRect.x + cw - 110), static_cast<int16_t>(archRect.y + 10), 96, 28),
                "APRI >", toybox::kTileFont, fui::Color::Black);

  char statLine[72];
  if (game.riflessoAvgSec() > 0) {
    std::snprintf(statLine, sizeof(statLine), "RISOLTI: %d/120 | SERIE: %u | RIFL: %ds", game.solvedTotal(),
                  static_cast<unsigned>(game.stats().bestStreak), game.riflessoAvgSec());
  } else {
    std::snprintf(statLine, sizeof(statLine), "RISOLTI: %d/120 | SERIE: %u | RIMASTI: %d", game.solvedTotal(),
                  static_cast<unsigned>(game.stats().bestStreak), game.remainingTotal());
  }
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(archRect.x + 14), static_cast<int16_t>(archRect.y + 46),
                                     static_cast<int16_t>(cw - 28), 24),
               statLine, toybox::kTileFont, fui::Color::Black);
  frame.hit(archRect, ActionMenuArchive, 0);

  // Bottom CTA [GIOCA]
  const int16_t playH = 58;
  const int16_t playY = static_cast<int16_t>(area.y + area.height - playH - 24);
  const fui::Rect playBtn = fui::makeRect(contentX, playY, cw, playH);
  target.fill(playBtn, kBlack, 0);
  drawCenteredText(target, playBtn, "GIOCA", toybox::kDisplayFont, fui::Color::White);
  frame.hit(playBtn, ActionMenuPlay, 0);

  return layout;
}

ScreenLayout buildPlaying(toybox::Screen& screen, const Game& game) {
  ScreenLayout layout;
  auto& frame = screen.frame();
  auto& target = frame.target();
  const fui::Rect area = frame.safeRect();

  const auto& r = game.currentRiddle();
  const Category cat = static_cast<Category>(r.category);
  char rightBuf[20];
  if (game.isTimedMode()) {
    const unsigned mm = game.sprintElapsedSec() / 60u;
    const unsigned ss = game.sprintElapsedSec() % 60u;
    std::snprintf(rightBuf, sizeof(rightBuf), "%02u:%02u", mm, ss);
    drawHeaderBand(frame, area, "RIFLESSO", true, rightBuf, true, ActionNone);
  } else {
    std::snprintf(rightBuf, sizeof(rightBuf), "#%02d/%02d", game.currentPoolIndex(), game.currentPoolTotal());
    drawHeaderBand(frame, area, indovinella::categoryName(cat), true, rightBuf, false, ActionNone);
  }

  const int16_t mx = 14;
  const int16_t contentX = static_cast<int16_t>(area.x + mx);
  const int16_t cw = static_cast<int16_t>(area.width - 2 * mx);

  const bool hasDiagram = (r.diagramKind != 0);
  const int16_t kbTop = static_cast<int16_t>(area.y + area.height - 236 - 16);
  const int16_t inputH = 62;
  const int16_t inputY = static_cast<int16_t>(kbTop - inputH - 26);
  const int16_t cardY = static_cast<int16_t>(area.y + 72);
  const int16_t cardH = static_cast<int16_t>(std::max<int>(210, inputY - cardY - 10));

  // Riddle Card
  const fui::Rect card = fui::makeRect(contentX, cardY, cw, cardH);
  target.fill(card, kWhite, 0);
  target.stroke(card, kBlack, 3, 0);

  // Card sub-header bar
  target.fill(fui::makeRect(card.x, card.y, card.width, 26), kBlack, 0);
  char leftTag[48];
  char rightTag[32];
  if (game.isTimedMode()) {
    std::snprintf(leftTag, sizeof(leftTag), "%s | A TEMPO (Gs)", indovinella::difficultyName(game.difficulty()));
    std::snprintf(rightTag, sizeof(rightTag), "SERIE %d/%d", game.sprintIndex() + 1, indovinella::kSprintLength);
  } else {
    std::snprintf(leftTag, sizeof(leftTag), "%s | MODALITA LIBERA", indovinella::difficultyName(game.difficulty()));
    std::snprintf(rightTag, sizeof(rightTag), "INDIZI: %d/2", game.hintsRevealed());
  }
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(card.x + 10), card.y, 290, 26), leftTag, toybox::kTileFont,
               fui::Color::White);
  drawRightText(target, fui::makeRect(static_cast<int16_t>(card.x + card.width - 140), card.y, 130, 26), rightTag,
                toybox::kTileFont, fui::Color::White);

  if (hasDiagram) {
    // 2-3 lines prompt + 1-bit diagram below
    const int16_t afterPrompt = drawWrappedText(target, static_cast<int16_t>(card.x + 14),
                                                static_cast<int16_t>(card.y + 32), static_cast<int16_t>(card.width - 28),
                                                r.question, toybox::kUiFont, fui::Color::Black, 40, 3, 0);
    const int16_t diagH = static_cast<int16_t>(std::max<int>(120, card.y + card.height - afterPrompt - 8));
    drawDiagram(target, fui::makeRect(static_cast<int16_t>(card.x + 10), afterPrompt,
                                      static_cast<int16_t>(card.width - 20), diagH),
                r);
  } else {
    // Pure text riddle + optional revealed hint box at bottom of card
    const int maxTextLines = (game.hintsRevealed() > 0) ? 5 : 7;
    drawWrappedText(target, static_cast<int16_t>(card.x + 14), static_cast<int16_t>(card.y + 36),
                    static_cast<int16_t>(card.width - 28), r.question, toybox::kUiFont, fui::Color::Black, 38,
                    maxTextLines, 2);

    if (game.hintsRevealed() > 0) {
      const int16_t hh = 64;
      const int16_t hy = static_cast<int16_t>(card.y + card.height - hh - 10);
      const fui::Rect hbox = fui::makeRect(static_cast<int16_t>(card.x + 12), hy, static_cast<int16_t>(card.width - 24), hh);
      target.fill(hbox, kWhite, 0);
      target.stroke(hbox, kBlack, 2, 0);
      const char* hlabel = (game.hintsRevealed() == 1) ? "INDIZIO 1:" : "INDIZIO 2:";
      const char* htext = (game.hintsRevealed() == 1) ? r.hint1 : r.hint2;
      drawLeftText(target, fui::makeRect(static_cast<int16_t>(hbox.x + 8), static_cast<int16_t>(hbox.y + 3), 120, 18),
                   hlabel, toybox::kTileFont, fui::Color::Black);
      drawWrappedText(target, static_cast<int16_t>(hbox.x + 8), static_cast<int16_t>(hbox.y + 21),
                      static_cast<int16_t>(hbox.width - 16), htext, toybox::kTileFont, fui::Color::Black, 48, 2, 0);
    }
  }

  // Answer Input Box
  const fui::Rect inBox = fui::makeRect(contentX, inputY, cw, inputH);
  target.fill(inBox, kWhite, 0);
  target.stroke(inBox, kBlack, 3, 0);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(inBox.x + 12), static_cast<int16_t>(inBox.y + 4), 240, 18),
               game.keyboardMode() == KeyboardMode::Numeric ? "RISPOSTA NUMERICA" : "LA TUA RISPOSTA", toybox::kTileFont,
               fui::Color::Black);
  char shownInput[indovinella::kMaxInputLen + 4];
  std::snprintf(shownInput, sizeof(shownInput), "%s_", game.input());
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(inBox.x + 12), static_cast<int16_t>(inBox.y + 24),
                                     static_cast<int16_t>(inBox.width - 24), 34),
               shownInput, toybox::kDisplayFont, fui::Color::Black);

  // Feedback / tolerance hint line
  const char* note = game.feedback() ? game.feedback() : "Articoli e sinonimi sono accettati in automatico.";
  drawLeftText(target, fui::makeRect(contentX, static_cast<int16_t>(inputY + inputH + 3), cw, 20), note,
               toybox::kTileFont, fui::Color::Black);

  drawKeyboard(frame, area, kbTop, game, layout);
  return layout;
}

ScreenLayout buildSolution(toybox::Screen& screen, const Game& game) {
  ScreenLayout layout;
  auto& frame = screen.frame();
  auto& target = frame.target();
  const fui::Rect area = frame.safeRect();

  const auto& r = game.currentRiddle();
  drawHeaderBand(frame, area, game.lastWasCorrect() ? "RISOLTO!" : "SOLUZIONE", true,
                 indovinella::difficultyName(game.difficulty()), false, ActionNone);

  const int16_t mx = 16;
  const int16_t contentX = static_cast<int16_t>(area.x + mx);
  const int16_t cw = static_cast<int16_t>(area.width - 2 * mx);

  // Banner
  const fui::Rect banner = fui::makeRect(contentX, static_cast<int16_t>(area.y + 76), cw, 74);
  target.fill(banner, kBlack, 0);
  drawCenteredText(target, fui::makeRect(banner.x, static_cast<int16_t>(banner.y + 8), cw, 32),
                   game.lastWasCorrect() ? "RISPOSTA CORRETTA!" : "SOLUZIONE MOSTRATA", toybox::kUiFont,
                   fui::Color::White);
  char sub[64];
  if (game.lastWasCorrect()) {
    std::snprintf(sub, sizeof(sub), "HAI SCRITTO: '%s'  (ACCETTATA)", game.lastSubmitted());
  } else {
    std::snprintf(sub, sizeof(sub), "NESSUN PROBLEMA - ECCO IL RAGIONAMENTO");
  }
  drawCenteredText(target, fui::makeRect(banner.x, static_cast<int16_t>(banner.y + 42), cw, 24), sub, toybox::kTileFont,
                   fui::Color::White);

  // Canonical answer box
  const fui::Rect canBox = fui::makeRect(contentX, static_cast<int16_t>(area.y + 164), cw, 80);
  target.fill(canBox, kWhite, 0);
  target.stroke(canBox, kBlack, 3, 0);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(canBox.x + 14), static_cast<int16_t>(canBox.y + 6), cw - 28, 18),
               "SOLUZIONE CANONICA", toybox::kTileFont, fui::Color::Black);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(canBox.x + 14), static_cast<int16_t>(canBox.y + 28), cw - 28, 34),
               r.canonical, toybox::kDisplayFont, fui::Color::Black);

  // Explanation box
  const int16_t ey = static_cast<int16_t>(area.y + 258);
  const int16_t eh = 292;
  const fui::Rect expBox = fui::makeRect(contentX, ey, cw, eh);
  target.fill(expBox, kWhite, 0);
  target.stroke(expBox, kBlack, 3, 0);
  target.fill(fui::makeRect(expBox.x, expBox.y, cw, 28), kBlack, 0);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(expBox.x + 12), expBox.y, cw - 24, 28),
               "SPIEGAZIONE & AREA COGNITIVA", toybox::kTileFont, fui::Color::White);

  drawWrappedText(target, static_cast<int16_t>(expBox.x + 14), static_cast<int16_t>(expBox.y + 38),
                  static_cast<int16_t>(cw - 28), r.explanation, toybox::kUiFont, fui::Color::Black, 38, 6, 2);

  target.fill(fui::makeRect(static_cast<int16_t>(expBox.x + 12), static_cast<int16_t>(expBox.y + eh - 40),
                            static_cast<int16_t>(cw - 24), 1),
              kBlack, 0);
  char meta[72];
  const Category cat = static_cast<Category>(r.category);
  std::snprintf(meta, sizeof(meta), "AREA: %s | INDIZI: %d/2 | RIMASTI: %d/%d", indovinella::categoryName(cat),
                game.hintsRevealed(), game.remainingCount(game.difficulty(), cat),
                game.totalCount(game.difficulty(), cat));
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(expBox.x + 14), static_cast<int16_t>(expBox.y + eh - 32),
                                     static_cast<int16_t>(cw - 28), 24),
               meta, toybox::kTileFont, fui::Color::Black);

  // Progress strip
  const fui::Rect strip = fui::makeRect(contentX, static_cast<int16_t>(area.y + 566), cw, 50);
  target.fill(strip, kWhite, 0);
  target.stroke(strip, kBlack, 2, 0);
  char prog[64];
  std::snprintf(prog, sizeof(prog), "%s: %d/%d RIMASTI  |  SERIE: %u",
                indovinella::difficultyName(game.difficulty()), game.remainingForDifficulty(game.difficulty()),
                game.totalForDifficulty(game.difficulty()), static_cast<unsigned>(game.stats().currentStreak));
  drawCenteredText(target, strip, prog, toybox::kTileFont, fui::Color::Black);

  // Bottom buttons: [MENU] [PROSSIMO >]
  const int16_t by = static_cast<int16_t>(area.y + area.height - 62 - 26);
  const int16_t bw1 = 150;
  const int16_t bw2 = static_cast<int16_t>(cw - bw1 - 12);
  const fui::Rect bMenu = fui::makeRect(contentX, by, bw1, 62);
  target.fill(bMenu, kWhite, 0);
  target.stroke(bMenu, kBlack, 3, 0);
  drawCenteredText(target, bMenu, "MENU", toybox::kDisplayFont, fui::Color::Black);
  frame.hit(bMenu, ActionOpenMenu, 0);

  const fui::Rect bNext = fui::makeRect(static_cast<int16_t>(contentX + bw1 + 12), by, bw2, 62);
  target.fill(bNext, kBlack, 0);
  drawCenteredText(target, bNext, "PROSSIMO >", toybox::kDisplayFont, fui::Color::White);
  frame.hit(bNext, ActionNextRiddle, 0);

  return layout;
}

ScreenLayout buildSprintSummary(toybox::Screen& screen, const Game& game) {
  ScreenLayout layout;
  auto& frame = screen.frame();
  auto& target = frame.target();
  const fui::Rect area = frame.safeRect();

  drawHeaderBand(frame, area, "RIFLESSO", true, indovinella::difficultyName(game.difficulty()), false, ActionNone);

  const int16_t mx = 16;
  const int16_t contentX = static_cast<int16_t>(area.x + mx);
  const int16_t cw = static_cast<int16_t>(area.width - 2 * mx);

  const fui::Rect banner = fui::makeRect(contentX, static_cast<int16_t>(area.y + 82), cw, 92);
  target.fill(banner, kBlack, 0);
  drawCenteredText(target, fui::makeRect(banner.x, static_cast<int16_t>(banner.y + 12), cw, 38), "SERIE COMPLETATA!",
                   toybox::kDisplayFont, fui::Color::White);
  char rankBuf[48];
  if (game.lastRankInserted() >= 0) {
    std::snprintf(rankBuf, sizeof(rankBuf), "NUOVO RECORD TOP 10: POSIZIONE #%d", game.lastRankInserted() + 1);
  } else {
    std::snprintf(rankBuf, sizeof(rankBuf), "VELOCITA DI ELABORAZIONE (Gs)");
  }
  drawCenteredText(target, fui::makeRect(banner.x, static_cast<int16_t>(banner.y + 56), cw, 24), rankBuf,
                   toybox::kTileFont, fui::Color::White);

  const fui::Rect box = fui::makeRect(contentX, static_cast<int16_t>(area.y + 194), cw, 260);
  target.fill(box, kWhite, 0);
  target.stroke(box, kBlack, 3, 0);

  char l1[48], l2[48], l3[48], l4[48];
  const unsigned mm = game.sprintElapsedSec() / 60u;
  const unsigned ss = game.sprintElapsedSec() % 60u;
  const int avg = game.sprintElapsedSec() / indovinella::kSprintLength;
  std::snprintf(l1, sizeof(l1), "RISPOSTE ESATTE:   %d / %d", game.sprintCorrect(), indovinella::kSprintLength);
  std::snprintf(l2, sizeof(l2), "TEMPO TOTALE:      %02u:%02u", mm, ss);
  std::snprintf(l3, sizeof(l3), "TEMPO MEDIO:       %d sec / enigma", avg);
  std::snprintf(l4, sizeof(l4), "PUNTEGGIO FINALE:  %u PT", static_cast<unsigned>(game.sprintLastPoints()));

  drawLeftText(target, fui::makeRect(static_cast<int16_t>(box.x + 18), static_cast<int16_t>(box.y + 24), cw - 36, 36),
               l1, toybox::kUiFont, fui::Color::Black);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(box.x + 18), static_cast<int16_t>(box.y + 80), cw - 36, 36),
               l2, toybox::kUiFont, fui::Color::Black);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(box.x + 18), static_cast<int16_t>(box.y + 136), cw - 36, 36),
               l3, toybox::kUiFont, fui::Color::Black);
  target.fill(fui::makeRect(static_cast<int16_t>(box.x + 14), static_cast<int16_t>(box.y + 188), cw - 28, 2), kBlack, 0);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(box.x + 18), static_cast<int16_t>(box.y + 202), cw - 36, 40),
               l4, toybox::kDisplayFont, fui::Color::Black);

  // Open Top 10 shortcut
  const fui::Rect topBtn = fui::makeRect(contentX, static_cast<int16_t>(area.y + 478), cw, 56);
  target.fill(topBtn, kWhite, 0);
  target.stroke(topBtn, kBlack, 3, 0);
  drawCenteredText(target, topBtn, "VEDI CLASSIFICA TOP 10", toybox::kUiFont, fui::Color::Black);
  frame.hit(topBtn, ActionMenuArchive, 2);

  // Bottom buttons: [MENU] [NUOVA SERIE]
  const int16_t by = static_cast<int16_t>(area.y + area.height - 62 - 26);
  const int16_t bw1 = 150;
  const int16_t bw2 = static_cast<int16_t>(cw - bw1 - 12);
  const fui::Rect bMenu = fui::makeRect(contentX, by, bw1, 62);
  target.fill(bMenu, kWhite, 0);
  target.stroke(bMenu, kBlack, 3, 0);
  drawCenteredText(target, bMenu, "MENU", toybox::kDisplayFont, fui::Color::Black);
  frame.hit(bMenu, ActionOpenMenu, 0);

  const fui::Rect bNext = fui::makeRect(static_cast<int16_t>(contentX + bw1 + 12), by, bw2, 62);
  target.fill(bNext, kBlack, 0);
  drawCenteredText(target, bNext, "RIPROVA", toybox::kDisplayFont, fui::Color::White);
  frame.hit(bNext, ActionNextRiddle, 0);

  return layout;
}

ScreenLayout buildArchive(toybox::Screen& screen, const Game& game) {
  ScreenLayout layout;
  auto& frame = screen.frame();
  auto& target = frame.target();
  const fui::Rect area = frame.safeRect();

  drawHeaderBand(frame, area, "ARCHIVIO", false, "X", false, ActionArchiveClose);
  drawArchiveTabs(frame, area, game.archiveTab());

  const int16_t mx = 16;
  const int16_t contentX = static_cast<int16_t>(area.x + mx);
  const int16_t cw = static_cast<int16_t>(area.width - 2 * mx);

  if (game.archiveTab() == ArchiveTab::Residui) {
    drawLeftText(target, fui::makeRect(contentX, static_cast<int16_t>(area.y + 124), cw, 22),
                 "ENIGMI RIMASTI PER DIFFICOLTA E CATEGORIA", toybox::kTileFont, fui::Color::Black);

    const int16_t ty = static_cast<int16_t>(area.y + 152);
    const int16_t hdrH = 34;
    const int16_t rowH = 54;
    const int16_t footH = 44;
    const int16_t cols[5] = {142, 74, 72, 72, static_cast<int16_t>(cw - 360)};

    target.fill(fui::makeRect(contentX, ty, cw, hdrH), kBlack, 0);
    static constexpr const char* kHdrs[5] = {"CATEGORIA", "ACU", "ENI", "SFI", "TOT"};
    int16_t cx = contentX;
    for (int i = 0; i < 5; ++i) {
      if (i == 0) {
        drawLeftText(target, fui::makeRect(static_cast<int16_t>(cx + 10), ty, static_cast<int16_t>(cols[i] - 10), hdrH),
                     kHdrs[i], toybox::kTileFont, fui::Color::White);
      } else {
        drawCenteredText(target, fui::makeRect(cx, ty, cols[i], hdrH), kHdrs[i], toybox::kTileFont, fui::Color::White);
      }
      cx = static_cast<int16_t>(cx + cols[i]);
    }

    int16_t ry = static_cast<int16_t>(ty + hdrH);
    for (int c = 0; c < indovinella::kCategoryCount; ++c) {
      const Category cat = static_cast<Category>(c);
      if (c > 0) target.fill(fui::makeRect(contentX, ry, cw, 1), kBlack, 0);
      cx = contentX;
      char cname[20];
      std::snprintf(cname, sizeof(cname), "%s%s", indovinella::categoryName(cat), (cat == Category::Riflesso) ? "*" : "");
      drawLeftText(target, fui::makeRect(static_cast<int16_t>(cx + 10), ry, static_cast<int16_t>(cols[0] - 10), rowH),
                   cname, toybox::kTileFont, fui::Color::Black);
      cx = static_cast<int16_t>(cx + cols[0]);

      int remSum = 0;
      int totSum = 0;
      for (int d = 0; d < indovinella::kDifficultyCount; ++d) {
        const Difficulty diff = static_cast<Difficulty>(d);
        const int rem = game.remainingCount(diff, cat);
        const int tot = game.totalCount(diff, cat);
        remSum += rem;
        totSum += tot;
        char cellBuf[16];
        std::snprintf(cellBuf, sizeof(cellBuf), "%d/%d", rem, tot);
        drawCenteredText(target, fui::makeRect(cx, ry, cols[d + 1], rowH), cellBuf, toybox::kTileFont, fui::Color::Black);
        cx = static_cast<int16_t>(cx + cols[d + 1]);
      }
      char totBuf[16];
      std::snprintf(totBuf, sizeof(totBuf), "%d/%d", remSum, totSum);
      drawCenteredText(target, fui::makeRect(cx, ry, cols[4], rowH), totBuf, toybox::kTileFont, fui::Color::Black);
      ry = static_cast<int16_t>(ry + rowH);
    }

    // Footer totals row (inverted black)
    target.fill(fui::makeRect(contentX, ry, cw, footH), kBlack, 0);
    cx = contentX;
    drawLeftText(target, fui::makeRect(static_cast<int16_t>(cx + 10), ry, static_cast<int16_t>(cols[0] - 10), footH),
                 "RIMASTI", toybox::kTileFont, fui::Color::White);
    cx = static_cast<int16_t>(cx + cols[0]);
    for (int d = 0; d < indovinella::kDifficultyCount; ++d) {
      const Difficulty diff = static_cast<Difficulty>(d);
      char buf[16];
      std::snprintf(buf, sizeof(buf), "%d/%d", game.remainingForDifficulty(diff), game.totalForDifficulty(diff));
      drawCenteredText(target, fui::makeRect(cx, ry, cols[d + 1], footH), buf, toybox::kTileFont, fui::Color::White);
      cx = static_cast<int16_t>(cx + cols[d + 1]);
    }
    char allBuf[16];
    std::snprintf(allBuf, sizeof(allBuf), "%d/%d", game.remainingTotal(), indovinella::kRiddleCount);
    drawCenteredText(target, fui::makeRect(cx, ry, cols[4], footH), allBuf, toybox::kTileFont, fui::Color::White);

    target.stroke(fui::makeRect(contentX, ty, cw, static_cast<int16_t>(hdrH + indovinella::kCategoryCount * rowH + footH)),
                  kBlack, 3, 0);

    const int16_t ny = static_cast<int16_t>(ry + footH + 14);
    drawLeftText(target, fui::makeRect(contentX, ny, cw, 22), "* RIFLESSO = categoria a tempo (velocita & riflessi).",
                 toybox::kTileFont, fui::Color::Black);
    drawLeftText(target, fui::makeRect(contentX, static_cast<int16_t>(ny + 22), cw, 22),
                 "Gli enigmi risolti non si ripetono finche non resetti.", toybox::kTileFont, fui::Color::Black);

    const int16_t by = static_cast<int16_t>(area.y + area.height - 56 - 26);
    const fui::Rect rBtn = fui::makeRect(contentX, by, cw, 56);
    const bool confirm = game.resetConfirmPending();
    target.fill(rBtn, confirm ? kBlack : kWhite, 0);
    target.stroke(rBtn, kBlack, 3, 0);
    drawCenteredText(target, rBtn, confirm ? "TOCCA ANCORA PER CONFERMARE RESET" : "AZZERA ENIGMI RISOLTI",
                     toybox::kTileFont, confirm ? fui::Color::White : fui::Color::Black);
    frame.hit(rBtn, ActionResetSolved, 0);
  } else if (game.archiveTab() == ArchiveTab::Profilo) {
    drawLeftText(target, fui::makeRect(contentX, static_cast<int16_t>(area.y + 124), cw, 22),
                 "PROFILO COGNITIVO (NERO=PURO | GRIGIO=INDIZI)", toybox::kTileFont, fui::Color::Black);

    int16_t y = static_cast<int16_t>(area.y + 154);
    for (int c = 0; c < indovinella::kCategoryCount; ++c) {
      const Category cat = static_cast<Category>(c);
      const int acc = game.categoryAccuracyPct(cat);
      const int pure = game.categoryPurePct(cat);

      drawLeftText(target, fui::makeRect(contentX, y, 130, 22), indovinella::categoryName(cat), toybox::kTileFont,
                   fui::Color::Black);
      char descBuf[40];
      if (cat == Category::Riflesso && game.riflessoAvgSec() > 0) {
        std::snprintf(descBuf, sizeof(descBuf), "Velocita (Gs) | %ds", game.riflessoAvgSec());
      } else {
        std::snprintf(descBuf, sizeof(descBuf), "%s", indovinella::categoryCognitiveDesc(cat));
      }
      drawLeftText(target, fui::makeRect(static_cast<int16_t>(contentX + 130), y, 230, 22), descBuf, toybox::kTileFont,
                   fui::Color::Black);

      char pctBuf[16];
      if (game.stats().catAttempted[c] == 0) {
        std::snprintf(pctBuf, sizeof(pctBuf), "--");
      } else {
        std::snprintf(pctBuf, sizeof(pctBuf), "%d%%", acc);
      }
      drawRightText(target, fui::makeRect(static_cast<int16_t>(contentX + cw - 76), y, 76, 22), pctBuf,
                    toybox::kTileFont, fui::Color::Black);

      const int16_t by = static_cast<int16_t>(y + 26);
      const int16_t bh = 24;
      target.fill(fui::makeRect(contentX, by, cw, bh), kWhite, 0);
      const int16_t innerW = static_cast<int16_t>(cw - 4);
      const int16_t totW = static_cast<int16_t>((innerW * acc) / 100);
      const int16_t pureW = static_cast<int16_t>((innerW * pure) / 100);
      if (totW > 0) target.fill(fui::makeRect(static_cast<int16_t>(contentX + 2), static_cast<int16_t>(by + 2), totW, 20), kDarkGray, 0);
      if (pureW > 0) target.fill(fui::makeRect(static_cast<int16_t>(contentX + 2), static_cast<int16_t>(by + 2), pureW, 20), kBlack, 0);
      target.stroke(fui::makeRect(contentX, by, cw, bh), kBlack, 2, 0);
      y = static_cast<int16_t>(y + 66);
    }

    const int16_t sy = static_cast<int16_t>(y + 8);
    const int16_t sh = 112;
    target.fill(fui::makeRect(contentX, sy, cw, sh), kWhite, 0);
    target.stroke(fui::makeRect(contentX, sy, cw, sh), kBlack, 3, 0);
    target.fill(fui::makeRect(contentX, sy, cw, 28), kBlack, 0);
    drawLeftText(target, fui::makeRect(static_cast<int16_t>(contentX + 12), sy, cw - 24, 28), "SINTESI ALLENAMENTO",
                 toybox::kTileFont, fui::Color::White);

    if (game.solvedTotal() == 0) {
      drawLeftText(target, fui::makeRect(static_cast<int16_t>(contentX + 14), static_cast<int16_t>(sy + 48), cw - 28, 28),
                   "Completa i primi enigmi per il tuo profilo!", toybox::kTileFont, fui::Color::Black);
    } else {
      char s1[56], s2[56];
      const Category best = game.strongestCategory();
      const Category weak = game.weakestCategory();
      std::snprintf(s1, sizeof(s1), "PUNTO DI FORZA:  %s (%d%%)", indovinella::categoryName(best),
                    game.categoryAccuracyPct(best));
      std::snprintf(s2, sizeof(s2), "DA ALLENARE:     %s (%d%%)", indovinella::categoryName(weak),
                    game.categoryAccuracyPct(weak));
      drawLeftText(target, fui::makeRect(static_cast<int16_t>(contentX + 14), static_cast<int16_t>(sy + 38), cw - 28, 24),
                   s1, toybox::kTileFont, fui::Color::Black);
      drawLeftText(target, fui::makeRect(static_cast<int16_t>(contentX + 14), static_cast<int16_t>(sy + 68), cw - 28, 24),
                   s2, toybox::kTileFont, fui::Color::Black);
    }
  } else {
    // Tab 3: TOP 10 (RIFLESSO timed sprints)
    const int16_t gap = 8;
    const int16_t tw = static_cast<int16_t>((cw - 2 * gap) / 3);
    const int16_t sy = static_cast<int16_t>(area.y + 124);
    const int16_t sh = 34;
    for (int i = 0; i < indovinella::kDifficultyCount; ++i) {
      const fui::Rect tab = fui::makeRect(static_cast<int16_t>(contentX + i * (tw + gap)), sy, tw, sh);
      const bool act = (static_cast<int>(game.top10Difficulty()) == i);
      target.fill(tab, act ? kBlack : kWhite, 0);
      target.stroke(tab, kBlack, 2, 0);
      drawCenteredText(target, tab, indovinella::difficultyName(static_cast<Difficulty>(i)), toybox::kTileFont,
                       act ? fui::Color::White : fui::Color::Black);
      frame.hit(tab, ActionTop10Diff, i);
    }

    const int16_t ty = static_cast<int16_t>(area.y + 168);
    const int16_t hdrH = 30;
    const int16_t rowH = 52;
    const int16_t cols[5] = {48, 96, 108, 92, static_cast<int16_t>(cw - 344)};

    target.fill(fui::makeRect(contentX, ty, cw, hdrH), kBlack, 0);
    static constexpr const char* kHdrs[5] = {"#", "ESATTE", "TEMPO", "MEDIA", "PUNTI"};
    int16_t cx = contentX;
    for (int i = 0; i < 5; ++i) {
      drawCenteredText(target, fui::makeRect(cx, ty, cols[i], hdrH), kHdrs[i], toybox::kTileFont, fui::Color::White);
      cx = static_cast<int16_t>(cx + cols[i]);
    }

    const int di = static_cast<int>(game.top10Difficulty());
    const int cnt = game.stats().recordCount[di];
    int16_t ry = static_cast<int16_t>(ty + hdrH);
    for (int i = 0; i < indovinella::kMaxRecords; ++i) {
      if (i > 0) target.fill(fui::makeRect(contentX, ry, cw, 1), kBlack, 0);
      cx = contentX;
      char rk[8];
      std::snprintf(rk, sizeof(rk), "#%d", i + 1);
      drawCenteredText(target, fui::makeRect(cx, ry, cols[0], rowH), rk, toybox::kTileFont, fui::Color::Black);
      cx = static_cast<int16_t>(cx + cols[0]);

      if (i < cnt) {
        const auto& rec = game.stats().records[di][i];
        char b1[12], b2[12], b3[12], b4[12];
        std::snprintf(b1, sizeof(b1), "%u/%u", static_cast<unsigned>(rec.correct), static_cast<unsigned>(rec.total));
        std::snprintf(b2, sizeof(b2), "%02u:%02u", static_cast<unsigned>(rec.elapsedSec / 60u),
                      static_cast<unsigned>(rec.elapsedSec % 60u));
        std::snprintf(b3, sizeof(b3), "%us",
                      static_cast<unsigned>(rec.total > 0 ? rec.elapsedSec / rec.total : rec.elapsedSec));
        std::snprintf(b4, sizeof(b4), "%u", static_cast<unsigned>(rec.points));
        const char* vals[4] = {b1, b2, b3, b4};
        for (int j = 0; j < 4; ++j) {
          drawCenteredText(target, fui::makeRect(cx, ry, cols[j + 1], rowH), vals[j], toybox::kTileFont,
                           fui::Color::Black);
          cx = static_cast<int16_t>(cx + cols[j + 1]);
        }
      } else {
        for (int j = 0; j < 4; ++j) {
          drawCenteredText(target, fui::makeRect(cx, ry, cols[j + 1], rowH), "--", toybox::kTileFont, fui::Color::Black);
          cx = static_cast<int16_t>(cx + cols[j + 1]);
        }
      }
      ry = static_cast<int16_t>(ry + rowH);
    }
    target.stroke(fui::makeRect(contentX, ty, cw, static_cast<int16_t>(hdrH + indovinella::kMaxRecords * rowH)), kBlack,
                  3, 0);
  }

  return layout;
}

}  // namespace indovinellaui
