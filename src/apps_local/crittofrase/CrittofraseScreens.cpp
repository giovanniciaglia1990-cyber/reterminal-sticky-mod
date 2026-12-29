#include "CrittofraseScreens.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "../ui/ToyboxTokens.h"

namespace crittofraseui {
namespace {

using crittofrase::Difficulty;
using crittofrase::DifficultyConfig;
using crittofrase::Game;
using crittofrase::KeyVisualState;
using crittofrase::Phase;
using crittofrase::WrappedLine;

const fui::Paint kBlack = fui::Paint::solid(fui::Color::Black);
const fui::Paint kWhite = fui::Paint::solid(fui::Color::White);
const fui::Paint kLightGray = fui::Paint::dither(fui::Color::LightGray);

bool pointInRect(const fui::Rect& r, int x, int y) {
  return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height;
}

void drawCenteredText(fui::DrawTarget& target, const fui::Rect& box, const char* text, const fui::FontId font,
                      const fui::Color color) {
  if (!text || text[0] == '\0') return;
  fui::TextStyle style;
  style.font = font;
  style.align = fui::TextAlign::Center;
  style.color = color;
  const int16_t lineH = target.lineHeight(font);
  const int16_t ty = static_cast<int16_t>(box.y + (box.height - lineH) / 2);
  target.text(fui::makeRect(box.x, ty, box.width, lineH), text, style);
}

void drawLeftText(fui::DrawTarget& target, const fui::Rect& box, const char* text, const fui::FontId font,
                  const fui::Color color) {
  if (!text || text[0] == '\0') return;
  fui::TextStyle style;
  style.font = font;
  style.align = fui::TextAlign::Left;
  style.color = color;
  const int16_t lineH = target.lineHeight(font);
  const int16_t ty = static_cast<int16_t>(box.y + (box.height - lineH) / 2);
  target.text(fui::makeRect(box.x, ty, box.width, lineH), text, style);
}

void drawRightText(fui::DrawTarget& target, const fui::Rect& box, const char* text, const fui::FontId font,
                   const fui::Color color) {
  if (!text || text[0] == '\0') return;
  fui::TextStyle style;
  style.font = font;
  style.align = fui::TextAlign::Right;
  style.color = color;
  const int16_t lineH = target.lineHeight(font);
  const int16_t ty = static_cast<int16_t>(box.y + (box.height - lineH) / 2);
  target.text(fui::makeRect(box.x, ty, box.width, lineH), text, style);
}

// Crisp geometric 1-bit heart built only from filled rects so it renders identically on device and host fakes.
void drawHeart(fui::DrawTarget& target, int16_t x, int16_t y, int16_t size, bool filled) {
  const int16_t w = size;
  const int16_t h = size;
  if (filled) {
    // Two upper lobes
    const int16_t lw = static_cast<int16_t>((w * 42) / 100);
    const int16_t lh = static_cast<int16_t>((h * 38) / 100);
    target.fill(fui::makeRect(x, static_cast<int16_t>(y + 2), lw, lh), kWhite, 2);
    target.fill(fui::makeRect(static_cast<int16_t>(x + w - lw), static_cast<int16_t>(y + 2), lw, lh), kWhite, 2);
    // Tapering body rows
    target.fill(fui::makeRect(x, static_cast<int16_t>(y + lh - 1), w, static_cast<int16_t>(h / 4)), kWhite);
    const int16_t midY = static_cast<int16_t>(y + lh + h / 4 - 1);
    const int16_t steps = static_cast<int16_t>(std::max<int>(3, (y + h - 1 - midY) / 2));
    for (int16_t i = 0; i < steps; ++i) {
      const int16_t inset = static_cast<int16_t>((i + 1) * (w / 2 - 1) / steps);
      const int16_t rw = static_cast<int16_t>(std::max<int>(2, w - 2 * inset));
      target.fill(fui::makeRect(static_cast<int16_t>(x + inset), static_cast<int16_t>(midY + i * 2), rw, 2), kWhite);
    }
  } else {
    // Hollow outline for lost life
    const int16_t lw = static_cast<int16_t>((w * 42) / 100);
    const int16_t lh = static_cast<int16_t>((h * 38) / 100);
    target.stroke(fui::makeRect(x, static_cast<int16_t>(y + 2), lw, lh), kWhite, 1, 2);
    target.stroke(fui::makeRect(static_cast<int16_t>(x + w - lw), static_cast<int16_t>(y + 2), lw, lh), kWhite, 1, 2);
    target.stroke(fui::makeRect(static_cast<int16_t>(x + 2), static_cast<int16_t>(y + lh + 1),
                                static_cast<int16_t>(w - 4), static_cast<int16_t>(h - lh - 3)),
                  kWhite, 1, 2);
  }
}

void drawCursorRing(fui::DrawTarget& target, const fui::Rect& r, bool overFilled) {
  const fui::Rect outer = fui::makeRect(static_cast<int16_t>(r.x - 3), static_cast<int16_t>(r.y - 3),
                                        static_cast<int16_t>(r.width + 6), static_cast<int16_t>(r.height + 6));
  if (overFilled) {
    target.stroke(fui::makeRect(static_cast<int16_t>(r.x - 1), static_cast<int16_t>(r.y - 1),
                                static_cast<int16_t>(r.width + 2), static_cast<int16_t>(r.height + 2)),
                  kWhite, 2, 0);
  }
  target.stroke(outer, kBlack, 3, 0);
}

void drawBandCursorRing(fui::DrawTarget& target, const fui::Rect& r) {
  const fui::Rect outer = fui::makeRect(static_cast<int16_t>(r.x - 3), static_cast<int16_t>(r.y - 3),
                                        static_cast<int16_t>(r.width + 6), static_cast<int16_t>(r.height + 6));
  target.stroke(outer, kWhite, 2, 0);
}

void uppercaseAscii(const char* src, char* dst, size_t cap) {
  if (!dst || cap == 0) return;
  size_t i = 0;
  while (src && src[i] != '\0' && i + 1 < cap) {
    const unsigned char c = static_cast<unsigned char>(src[i]);
    if (c >= 'a' && c <= 'z') {
      dst[i] = static_cast<char>(c - ('a' - 'A'));
    } else {
      dst[i] = static_cast<char>(c);
    }
    ++i;
  }
  dst[i] = '\0';
}

void drawActionButton(fui::DrawTarget& target, const fui::Rect& box, const char* label, bool primary, bool enabled,
                      bool focused) {
  if (!enabled) {
    target.fill(box, kLightGray, 0);
    target.stroke(box, kBlack, 2, 0);
    drawCenteredText(target, box, label, toybox::kUiFont, fui::Color::Black);
  } else if (primary) {
    target.fill(box, kBlack, 0);
    drawCenteredText(target, box, label, toybox::kUiFont, fui::Color::White);
  } else {
    target.fill(box, kWhite, 0);
    target.stroke(box, kBlack, 3, 0);
    drawCenteredText(target, box, label, toybox::kUiFont, fui::Color::Black);
  }
  if (focused) {
    drawCursorRing(target, box, primary && enabled);
  }
}

void drawHeaderBand(auto& frame, const fui::Rect& area, const Game& game, ScreenLayout& layout) {
  auto& target = frame.target();
  const int16_t bandH = 60;
  const fui::Rect band = fui::makeRect(area.x, area.y, area.width, bandH);
  target.fill(band, kBlack);

  // Left: Category or Shannon unlock chip (square Sudoku style)
  const int16_t pad = 16;
  if (!game.categoryUnlocked()) {
    const int16_t chipW = std::min<int16_t>(196, static_cast<int16_t>(area.width / 2 - 12));
    const fui::Rect chip = fui::makeRect(static_cast<int16_t>(band.x + pad), static_cast<int16_t>(band.y + 10), chipW, 40);
    layout.headerUnlockRect = chip;
    layout.hasHeaderUnlock = true;

    const bool canBuy = game.canUnlockCategory();
    if (canBuy) {
      target.fill(chip, kWhite, 0);
      drawCenteredText(target, chip, "CATEGORIA: $2", toybox::kUiFont, fui::Color::Black);
    } else {
      target.fill(chip, kBlack, 0);
      target.stroke(chip, kWhite, 2, 0);
      drawCenteredText(target, chip, "CAT: $2", toybox::kUiFont, fui::Color::White);
    }
    if (game.phase() == Phase::Exploration && game.cursorRow() == -1) {
      drawBandCursorRing(target, chip);
    }
    frame.hit(chip, ActionHeaderUnlock, 0);
  } else {
    char catUpper[32];
    uppercaseAscii(game.phrase().category, catUpper, sizeof(catUpper));
    const fui::Rect catRect = fui::makeRect(static_cast<int16_t>(band.x + pad), band.y,
                                            static_cast<int16_t>(area.width / 2 + 10), bandH);
    drawLeftText(target, catRect, catUpper, toybox::kUiFont, fui::Color::White);
  }

  // Right: Bit counter + Hearts
  char bitBuf[16];
  std::snprintf(bitBuf, sizeof(bitBuf), "BIT:%d", game.bitCount());
  const int16_t bitW = 76;
  const fui::Rect bitRect = fui::makeRect(static_cast<int16_t>(band.x + band.width - pad - bitW), band.y, bitW, bandH);
  drawRightText(target, bitRect, bitBuf, toybox::kUiFont, fui::Color::White);

  const int maxLives = game.maxLives();
  const int curLives = game.lives();
  const int16_t heartSize = (maxLives >= 6) ? 14 : 16;
  const int16_t heartGap = 4;
  const int16_t totalHeartsW = static_cast<int16_t>(maxLives * heartSize + (maxLives - 1) * heartGap);
  const int16_t heartsStartX = static_cast<int16_t>(bitRect.x - 10 - totalHeartsW);
  const int16_t heartsY = static_cast<int16_t>(band.y + (bandH - heartSize) / 2);
  for (int i = 0; i < maxLives; ++i) {
    drawHeart(target, static_cast<int16_t>(heartsStartX + i * (heartSize + heartGap)), heartsY, heartSize,
              i < curLives);
  }
}

void drawPhraseBoard(auto& frame, const fui::Rect& boardRect, const Game& game, ScreenLayout& layout) {
  auto& target = frame.target();
  // Crisp square 4px frame matching Sudoku 9x9 grid border
  target.fill(boardRect, kWhite, 0);
  target.stroke(boardRect, kBlack, (game.phase() == Phase::AllIn) ? 4 : 3, 0);

  const int maxCols = 14;
  WrappedLine lines[crittofrase::kMaxWrappedLines];
  const int cellCount = game.cellCount();
  crittofrase::PhraseCell cellsCopy[crittofrase::kMaxPhraseLen];
  for (int i = 0; i < cellCount; ++i) cellsCopy[i] = game.cell(i);
  const int lineCount = crittofrase::wrapCells(cellsCopy, cellCount, maxCols, lines, crittofrase::kMaxWrappedLines);

  const int16_t cellGap = 3;
  const int16_t innerPadX = 10;
  const int16_t availW = static_cast<int16_t>(boardRect.width - 2 * innerPadX);
  const int16_t cellW = static_cast<int16_t>(std::clamp<int>((availW - (maxCols - 1) * cellGap) / maxCols, 20, 32));
  const int16_t rowH = static_cast<int16_t>(std::clamp<int>((boardRect.height - 56) / 4, 42, 60));
  const int16_t rowGap = static_cast<int16_t>(lineCount >= 4 ? 10 : 16);

  const int16_t totalH = static_cast<int16_t>(lineCount * rowH + std::max(0, lineCount - 1) * rowGap);
  const int16_t startY = static_cast<int16_t>(boardRect.y + (boardRect.height - totalH) / 2);

  for (int r = 0; r < lineCount; ++r) {
    const int n = lines[r].count;
    const int16_t lineW = static_cast<int16_t>(n * cellW + std::max(0, n - 1) * cellGap);
    const int16_t startX = static_cast<int16_t>(boardRect.x + (boardRect.width - lineW) / 2);
    const int16_t y = static_cast<int16_t>(startY + r * (rowH + rowGap));

    for (int c = 0; c < n; ++c) {
      const int idx = lines[r].start + c;
      const auto& cell = game.cell(idx);
      const int16_t x = static_cast<int16_t>(startX + c * (cellW + cellGap));
      const fui::Rect tile = fui::makeRect(x, y, cellW, rowH);

      if (cell.codepoint == ' ') {
        continue;
      }

      if (cell.baseLetter == 0) {
        // Punctuation / apostrophe: always visible, no underline
        drawCenteredText(target, tile, cell.utf8, toybox::kUiFont, fui::Color::Black);
        continue;
      }

      const bool isAllIn = (game.phase() == Phase::AllIn);
      const bool isActiveAllIn = isAllIn && (idx == game.allInCursor());

      if (cell.revealed) {
        target.fill(tile, kWhite, 0);
        drawCenteredText(target, fui::makeRect(x, y, cellW, static_cast<int16_t>(rowH - 8)), cell.utf8,
                         toybox::kUiFont, fui::Color::Black);
        target.fill(fui::makeRect(static_cast<int16_t>(x + 2), static_cast<int16_t>(y + rowH - 7),
                                  static_cast<int16_t>(cellW - 4), 3),
                    kBlack);
      } else if (isAllIn) {
        // Unrevealed editable slot in ALL_IN
        char draftBuf[2] = {cell.draftLetter, '\0'};
        if (isActiveAllIn) {
          target.fill(tile, kBlack, 0);
          if (cell.draftLetter != 0) {
            drawCenteredText(target, fui::makeRect(x, y, cellW, static_cast<int16_t>(rowH - 8)), draftBuf,
                             toybox::kUiFont, fui::Color::White);
          } else {
            target.fill(fui::makeRect(static_cast<int16_t>(x + 5), static_cast<int16_t>(y + rowH - 8),
                                      static_cast<int16_t>(cellW - 10), 4),
                        kWhite);
          }
        } else {
          // Minimal ALL_IN slot: no redundant outer box, just a crisp underline (and drafted letter if typed).
          if (cell.draftLetter != 0) {
            drawCenteredText(target, fui::makeRect(x, y, cellW, static_cast<int16_t>(rowH - 8)), draftBuf,
                             toybox::kUiFont, fui::Color::Black);
          }
          target.fill(fui::makeRect(static_cast<int16_t>(x + 2), static_cast<int16_t>(y + rowH - 7),
                                    static_cast<int16_t>(cellW - 4), 4),
                      kBlack);
        }
        if (layout.boardCellCount < crittofrase::kMaxPhraseLen) {
          layout.boardCells[layout.boardCellCount++] = {idx, tile};
        }
      } else {
        // Hidden slot in EXPLORATION: crisp underline aligned with revealed baseline
        target.fill(fui::makeRect(static_cast<int16_t>(x + 2), static_cast<int16_t>(y + rowH - 7),
                                  static_cast<int16_t>(cellW - 4), 4),
                    kBlack);
      }
    }
  }
  if (game.phase() == Phase::AllIn) {
    frame.hit(boardRect, ActionBoardCell, 0);
  }
}

// Crisp 1-bit micro glyphs (5x7) for "$1" / "$2" (~25% smaller than 11pt text, identical across all difficulties).
void drawMicroBitmap(fui::DrawTarget& target, int16_t ox, int16_t oy, const uint8_t rows[7], int16_t width,
                     const fui::Paint& paint) {
  for (int16_t r = 0; r < 7; ++r) {
    for (int16_t c = 0; c < width; ++c) {
      if (rows[r] & (1u << (width - 1 - c))) {
        target.fill(fui::makeRect(static_cast<int16_t>(ox + c), static_cast<int16_t>(oy + r), 1, 1), paint);
      }
    }
  }
}

void drawMicroCost(fui::DrawTarget& target, const fui::Rect& band, int cost, const fui::Paint& paint) {
  static constexpr uint8_t kDollar[7] = {0b00100, 0b01111, 0b10100, 0b01110, 0b00101, 0b11110, 0b00100};
  static constexpr uint8_t kOne[7] = {0b0010, 0b0110, 0b0010, 0b0010, 0b0010, 0b0010, 0b1111};
  static constexpr uint8_t kTwo[7] = {0b01110, 0b10001, 0b00001, 0b00110, 0b01000, 0b10000, 0b11111};
  const int16_t digitW = (cost == 1) ? 4 : 5;
  const int16_t totalW = static_cast<int16_t>(5 + 2 + digitW);
  const int16_t ox = static_cast<int16_t>(band.x + (band.width - totalW) / 2);
  const int16_t oy = static_cast<int16_t>(band.y + (band.height - 7) / 2);
  drawMicroBitmap(target, ox, oy, kDollar, 5, paint);
  drawMicroBitmap(target, static_cast<int16_t>(ox + 7), oy, (cost == 1) ? kOne : kTwo, digitW, paint);
}

void drawKeyboardKey(fui::DrawTarget& target, const fui::Rect& box, char letter, KeyVisualState state, bool isVowelKey,
                     int vowelCost, bool showCost) {
  char buf[2] = {letter, '\0'};
  const int16_t footerH = 11;
  const fui::Rect letterArea = (isVowelKey && showCost)
                                   ? fui::makeRect(box.x, static_cast<int16_t>(box.y + 1), box.width,
                                                   static_cast<int16_t>(box.height - footerH - 1))
                                   : box;
  const fui::Rect footerBand = fui::makeRect(static_cast<int16_t>(box.x + 1),
                                             static_cast<int16_t>(box.y + box.height - footerH),
                                             static_cast<int16_t>(box.width - 2), static_cast<int16_t>(footerH - 1));

  switch (state) {
    case KeyVisualState::Available:
      target.fill(box, kWhite, 0);
      target.stroke(box, kBlack, 3, 0);
      drawCenteredText(target, letterArea, buf, toybox::kUiFont, fui::Color::Black);
      if (isVowelKey && showCost) {
        target.fill(footerBand, kBlack, 0);
        drawMicroCost(target, footerBand, vowelCost, kWhite);
      }
      break;
    case KeyVisualState::Present:
      target.fill(box, kBlack, 0);
      drawCenteredText(target, box, buf, toybox::kUiFont, fui::Color::White);
      if (isVowelKey) {
        target.fill(fui::makeRect(static_cast<int16_t>(box.x + 14), static_cast<int16_t>(box.y + box.height - 8),
                                  static_cast<int16_t>(box.width - 28), 2),
                    kWhite);
      }
      break;
    case KeyVisualState::Absent:
      target.fill(box, kLightGray, 0);
      target.stroke(box, kBlack, 2, 0);
      drawCenteredText(target, box, buf, toybox::kUiFont, fui::Color::Black);
      {
        const int steps = 12;
        const int16_t x0 = static_cast<int16_t>(box.x + 10);
        const int16_t y0 = static_cast<int16_t>(box.y + box.height - 10);
        const int16_t x1 = static_cast<int16_t>(box.x + box.width - 10);
        const int16_t y1 = static_cast<int16_t>(box.y + 10);
        for (int s = 0; s <= steps; ++s) {
          const int16_t sx = static_cast<int16_t>(x0 + (x1 - x0) * s / steps);
          const int16_t sy = static_cast<int16_t>(y0 + (y1 - y0) * s / steps);
          target.fill(fui::makeRect(sx, sy, 2, 2), kBlack);
        }
      }
      break;
    case KeyVisualState::Locked: {
      // Unified vowel cost graphic identical across all difficulties; light dither signals insufficient bits.
      target.fill(box, kLightGray, 0);
      target.stroke(box, kBlack, 2, 0);
      drawCenteredText(target, letterArea, buf, toybox::kUiFont, fui::Color::Black);
      if (isVowelKey && showCost) {
        target.fill(footerBand, kBlack, 0);
        drawMicroCost(target, footerBand, vowelCost, kWhite);
      }
      break;
    }
  }
}

void drawKeyboardBand(auto& frame, const fui::Rect& kbArea, const Game& game, ScreenLayout& layout) {
  auto& target = frame.target();
  const int16_t gap = 6;
  const int16_t rowGap = 8;
  const int16_t keyH = static_cast<int16_t>(std::clamp<int>((kbArea.height - 4 * rowGap - 66) / 4, 42, 56));
  const int16_t actionH = static_cast<int16_t>(std::clamp<int>(kbArea.height - 4 * (keyH + rowGap) - 8, 44, 58));

  bool focusedFound = false;
  fui::Rect focusedRect{};
  bool focusedFilled = false;

  const bool showCost = (game.phase() == Phase::Exploration);
  const int16_t keyW = static_cast<int16_t>((kbArea.width - 6 * gap) / 7);

  for (int r = 0; r < crittofrase::kKeyboardRows; ++r) {
    const int cols = crittofrase::kRowLengths[r];
    const int16_t rowW = static_cast<int16_t>(cols * keyW + (cols - 1) * gap);
    const int16_t startX = static_cast<int16_t>(kbArea.x + (kbArea.width - rowW) / 2);
    const int16_t y = static_cast<int16_t>(kbArea.y + r * (keyH + rowGap));

    for (int c = 0; c < cols; ++c) {
      const char ch = crittofrase::kRowLetters[r][c];
      const fui::Rect rect = fui::makeRect(static_cast<int16_t>(startX + c * (keyW + gap)), y, keyW, keyH);
      const KeyVisualState state = game.keyState(ch);

      drawKeyboardKey(target, rect, ch, state, crittofrase::isVowel(ch), game.vowelCost(), showCost);

      if (layout.keyCount < crittofrase::kAlphabetSize) {
        layout.keys[layout.keyCount++] = {ch, r, c, rect};
      }

      if (game.cursorRow() == r && game.cursorCol() == c) {
        focusedFound = true;
        focusedRect = rect;
        focusedFilled = (state == KeyVisualState::Present);
      }
    }
  }
  const int16_t keysTotalH = static_cast<int16_t>(crittofrase::kKeyboardRows * keyH +
                                                  (crittofrase::kKeyboardRows - 1) * rowGap);
  frame.hit(fui::makeRect(kbArea.x, kbArea.y, kbArea.width, keysTotalH), ActionKey, 0);

  // Touch-first UI: omit persistent D-Pad focus ring on keyboard keys (no clutter on 'H').
  (void)focusedFound;
  (void)focusedRect;
  (void)focusedFilled;

  // Action bar (row 4)
  const int16_t ay = static_cast<int16_t>(kbArea.y + crittofrase::kKeyboardRows * (keyH + rowGap));
  if (game.phase() == Phase::Exploration) {
    const fui::Rect btn = fui::makeRect(kbArea.x, ay, kbArea.width, actionH);
    layout.actionRects[0] = btn;
    layout.actionCount = 1;
    drawActionButton(target, btn, "[RISOLVI]", true, true, game.cursorRow() == 4);
    frame.hit(btn, ActionEnterAllIn, 0);
  } else if (game.phase() == Phase::AllIn) {
    const int16_t gapA = 8;
    const int16_t cancW = static_cast<int16_t>((kbArea.width - 2 * gapA) * 25 / 100);
    const int16_t confW = static_cast<int16_t>((kbArea.width - 2 * gapA) * 41 / 100);
    const int16_t annW = static_cast<int16_t>(kbArea.width - 2 * gapA - cancW - confW);

    const fui::Rect rCanc = fui::makeRect(kbArea.x, ay, cancW, actionH);
    const fui::Rect rConf = fui::makeRect(static_cast<int16_t>(rCanc.x + cancW + gapA), ay, confW, actionH);
    const fui::Rect rAnn = fui::makeRect(static_cast<int16_t>(rConf.x + confW + gapA), ay, annW, actionH);

    layout.actionRects[0] = rCanc;
    layout.actionRects[1] = rConf;
    layout.actionRects[2] = rAnn;
    layout.actionCount = 3;

    const bool ready = game.isDraftComplete();
    drawActionButton(target, rCanc, "CANC", false, true, game.cursorRow() == 4 && game.cursorCol() == 0);
    drawActionButton(target, rConf, "CONFERMA", true, ready, game.cursorRow() == 4 && game.cursorCol() == 1);
    drawActionButton(target, rAnn, "ANNULLA", false, true, game.cursorRow() == 4 && game.cursorCol() == 2);

    frame.hit(rCanc, ActionAllInBackspace, 0);
    frame.hit(rConf, ActionAllInSubmit, 0);
    frame.hit(rAnn, ActionAllInCancel, 0);
  }
}

}  // namespace

char keyAt(const ScreenLayout& layout, int x, int y) {
  for (int i = 0; i < layout.keyCount; ++i) {
    if (pointInRect(layout.keys[i].rect, x, y)) return layout.keys[i].letter;
  }
  return 0;
}

int boardCellAt(const ScreenLayout& layout, int x, int y) {
  for (int i = 0; i < layout.boardCellCount; ++i) {
    if (pointInRect(layout.boardCells[i].rect, x, y)) return layout.boardCells[i].cellIndex;
  }
  return -1;
}

int rectListHit(const fui::Rect* rects, int count, int x, int y) {
  for (int i = 0; i < count; ++i) {
    if (pointInRect(rects[i], x, y)) return i;
  }
  return -1;
}

ScreenLayout buildMenu(toybox::Screen& screen, const Game& game) {
  ScreenLayout layout;
  auto& frame = screen.frame();
  auto& target = frame.target();
  const fui::Rect area = screen.frame().safeRect();

  // Header fisso nero Toybox (identico a Sudoku)
  const int16_t bandH = 60;
  const fui::Rect band = fui::makeRect(area.x, area.y, area.width, bandH);
  target.fill(band, kBlack);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(area.x + 16), area.y, 320, bandH), "RUOTATORE",
               toybox::kDisplayFont, fui::Color::White);

  const int16_t margin = 16;
  const int16_t contentW = static_cast<int16_t>(area.width - 2 * margin);
  const int16_t contentX = static_cast<int16_t>(area.x + margin);

  // Titolo sezione Difficolta
  const fui::Rect subRect = fui::makeRect(contentX, static_cast<int16_t>(band.y + bandH + 12), contentW, 24);
  drawLeftText(target, subRect, "DIFFICOLTA", toybox::kTileFont, fui::Color::Black);

  // 3 selettori difficolta squadrati (con radio 20x20 stile Sudoku)
  const Difficulty diffs[3] = {Difficulty::Relax, Difficulty::Standard, Difficulty::Shannon};
  const int16_t cardH = 72;
  const int16_t cardGap = 10;
  const int16_t cardsTop = static_cast<int16_t>(subRect.y + 28);

  for (int i = 0; i < 3; ++i) {
    const DifficultyConfig cfg = crittofrase::configFor(diffs[i]);
    const bool sel = (game.menuSelection() == i);
    const bool focused = (game.menuFocus() == i);
    const fui::Rect card = fui::makeRect(contentX, static_cast<int16_t>(cardsTop + i * (cardH + cardGap)), contentW, cardH);
    layout.menuRows[i] = card;

    target.fill(card, sel ? kBlack : kWhite, 0);
    target.stroke(card, kBlack, 3, 0);

    const fui::Color fg = sel ? fui::Color::White : fui::Color::Black;
    drawLeftText(target, fui::makeRect(static_cast<int16_t>(card.x + 14), static_cast<int16_t>(card.y + 8),
                                       static_cast<int16_t>(card.width - 64), 28),
                 cfg.name, toybox::kUiFont, fg);
    const char* const menuSummaries[3] = {
        "6 Vite · 2 Bit · Voc. $1 · +2 Lett.",
        "5 Vite · 0 Bit · Voc. $2",
        "4 Vite · 0 Bit · Voc. $2 · Cat. nasc.",
    };
    drawLeftText(target, fui::makeRect(static_cast<int16_t>(card.x + 14), static_cast<int16_t>(card.y + 39),
                                       static_cast<int16_t>(card.width - 52), 24),
                 menuSummaries[i], toybox::kTileFont, fg);

    // Indicatore radio quadrato 1-bit (identico al Sudoku)
    const int16_t rx = static_cast<int16_t>(card.x + card.width - 36);
    const int16_t ry = static_cast<int16_t>(card.y + (card.height - 20) / 2);
    const fui::Rect radio = fui::makeRect(rx, ry, 20, 20);
    target.stroke(radio, sel ? kWhite : kBlack, 2, 0);
    if (sel) {
      target.fill(fui::makeRect(static_cast<int16_t>(rx + 5), static_cast<int16_t>(ry + 5), 10, 10), kWhite, 0);
    }

    if (focused && !sel) {
      drawCursorRing(target, card, false);
    }
    frame.hit(card, ActionMenuDifficulty, i);
  }

  // Linea divisoria Toybox + card RECORD TOP 10 squadrata
  const auto& st = game.stats();
  const int16_t ruleY = static_cast<int16_t>(cardsTop + 3 * (cardH + cardGap) + 4);
  target.fill(fui::makeRect(contentX, ruleY, contentW, 3), kBlack, 0);

  const int16_t recTop = static_cast<int16_t>(ruleY + 12);
  const int16_t recH = 82;
  const fui::Rect recRect = fui::makeRect(contentX, recTop, contentW, recH);
  layout.menuRecordsRect = recRect;
  const bool recFocused = (game.menuFocus() == 3);
  target.fill(recRect, recFocused ? kBlack : kWhite, 0);
  target.stroke(recRect, kBlack, 3, 0);
  const fui::Color recFg = recFocused ? fui::Color::White : fui::Color::Black;
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(recRect.x + 14), static_cast<int16_t>(recRect.y + 10),
                                     static_cast<int16_t>(recRect.width - 110), 28),
               "RECORD TOP 10", toybox::kUiFont, recFg);
  drawRightText(target, fui::makeRect(static_cast<int16_t>(recRect.x + 14), static_cast<int16_t>(recRect.y + 10),
                                      static_cast<int16_t>(recRect.width - 28), 28),
                "APRI >", toybox::kTileFont, recFg);

  char statsBuf[72];
  std::snprintf(statsBuf, sizeof(statsBuf), "PARTITE: %lu  |  VINTE: %lu  |  SERIE: %lu",
                static_cast<unsigned long>(st.played), static_cast<unsigned long>(st.won),
                static_cast<unsigned long>(st.bestStreak));
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(recRect.x + 14), static_cast<int16_t>(recRect.y + 44),
                                     static_cast<int16_t>(recRect.width - 28), 26),
               statsBuf, toybox::kTileFont, recFg);
  frame.hit(recRect, ActionOpenRecords, 0);

  // Card informativa ARCHIVIO FRASI (usate / disponibili su 120)
  const int16_t archTop = static_cast<int16_t>(recTop + recH + 12);
  const int16_t archH = 78;
  const fui::Rect archRect = fui::makeRect(contentX, archTop, contentW, archH);
  target.fill(archRect, kWhite, 0);
  target.stroke(archRect, kBlack, 3, 0);
  const unsigned long totalPhrases = static_cast<unsigned long>(crittofrase::kPhraseCount);
  const unsigned long usedUnique = std::min<unsigned long>(static_cast<unsigned long>(st.played), totalPhrases);
  const unsigned long availPhrases = totalPhrases - usedUnique;
  char ratioBuf[24];
  std::snprintf(ratioBuf, sizeof(ratioBuf), "%lu / %lu", usedUnique, totalPhrases);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(archRect.x + 14), static_cast<int16_t>(archRect.y + 10),
                                     static_cast<int16_t>(archRect.width - 120), 28),
               "ARCHIVIO FRASI", toybox::kUiFont, fui::Color::Black);
  drawRightText(target, fui::makeRect(static_cast<int16_t>(archRect.x + 14), static_cast<int16_t>(archRect.y + 10),
                                      static_cast<int16_t>(archRect.width - 28), 28),
                ratioBuf, toybox::kTileFont, fui::Color::Black);
  char archBuf[64];
  std::snprintf(archBuf, sizeof(archBuf), "USATE: %lu   |   DISPONIBILI: %lu", usedUnique, availPhrases);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(archRect.x + 14), static_cast<int16_t>(archRect.y + 42),
                                     static_cast<int16_t>(archRect.width - 28), 26),
               archBuf, toybox::kTileFont, fui::Color::Black);

  // [GIOCA] CTA squadrato (sopra fascia swipe Home)
  const int16_t playH = 58;
  const int16_t playY = static_cast<int16_t>(area.y + area.height - playH - 28);
  const fui::Rect playBtn = fui::makeRect(contentX, playY, contentW, playH);
  layout.menuPlayRect = playBtn;
  target.fill(playBtn, kBlack, 0);
  drawCenteredText(target, playBtn, "GIOCA", toybox::kDisplayFont, fui::Color::White);
  if (game.menuFocus() == 4) {
    drawCursorRing(target, playBtn, true);
  }
  frame.hit(playBtn, ActionMenuStart, 0);

  return layout;
}

ScreenLayout buildRecords(toybox::Screen& screen, const Game& game) {
  ScreenLayout layout;
  auto& frame = screen.frame();
  auto& target = frame.target();
  const fui::Rect area = screen.frame().safeRect();

  // Header band nero 60px con [X] quadrato (identico a Sudoku)
  const int16_t bandH = 60;
  const fui::Rect band = fui::makeRect(area.x, area.y, area.width, bandH);
  target.fill(band, kBlack);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(band.x + 16), band.y,
                                     static_cast<int16_t>(band.width - 80), bandH),
               "RECORD TOP 10", toybox::kDisplayFont, fui::Color::White);

  const fui::Rect closeRect = fui::makeRect(static_cast<int16_t>(band.x + band.width - 56),
                                            static_cast<int16_t>(band.y + 10), 44, 40);
  layout.recordsCloseRect = closeRect;
  target.stroke(closeRect, kWhite, 1, 0);
  drawCenteredText(target, closeRect, "X", toybox::kUiFont, fui::Color::White);
  frame.hit(closeRect, ActionRecordsClose, 0);

  const int16_t margin = 16;
  const int16_t contentX = static_cast<int16_t>(area.x + margin);
  const int16_t contentW = static_cast<int16_t>(area.width - 2 * margin);

  // 3 tab squadrati (RELAX | STANDARD | SHANNON)
  const int16_t tabGap = 8;
  const int16_t tabW = static_cast<int16_t>((contentW - 2 * tabGap) / 3);
  const int16_t tabY = static_cast<int16_t>(band.y + bandH + 12);
  const int16_t tabH = 42;
  const char* const tabNames[3] = {"RELAX", "STANDARD", "SHANNON"};
  const int activeTab = game.recordsTab();

  for (int i = 0; i < 3; ++i) {
    const fui::Rect tab = fui::makeRect(static_cast<int16_t>(contentX + i * (tabW + tabGap)), tabY, tabW, tabH);
    layout.recordsTabs[i] = tab;
    const bool active = (i == activeTab);
    target.fill(tab, active ? kBlack : kWhite, 0);
    target.stroke(tab, kBlack, 3, 0);
    drawCenteredText(target, tab, tabNames[i], toybox::kTileFont, active ? fui::Color::White : fui::Color::Black);
    frame.hit(tab, ActionRecordsTab, i);
  }

  // Tabella unificata squadrata con header nero e righe da 1px (identica a Sudoku Top 10)
  const int16_t tableY = static_cast<int16_t>(tabY + tabH + 12);
  const int16_t hdrH = 30;
  const int16_t rowH = 54;
  const int16_t boxH = static_cast<int16_t>(hdrH + crittofrase::kMaxRecords * rowH);
  const fui::Rect headerRow = fui::makeRect(contentX, tableY, contentW, hdrH);
  target.fill(headerRow, kBlack, 0);
  drawCenteredText(target, fui::makeRect(contentX, tableY, 48, hdrH), "#", toybox::kTileFont, fui::Color::White);
  drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 48), tableY, 118, hdrH), "SCOP.",
                   toybox::kTileFont, fui::Color::White);
  drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 166), tableY, 102, hdrH), "MOSSE",
                   toybox::kTileFont, fui::Color::White);
  drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 268), tableY, 90, hdrH), "VITE",
                   toybox::kTileFont, fui::Color::White);
  drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 358), tableY, 90, hdrH), "BIT",
                   toybox::kTileFont, fui::Color::White);

  const auto& st = game.stats();
  const int count = (activeTab >= 0 && activeTab < crittofrase::kDifficultyCount) ? st.recordCount[activeTab] : 0;
  const int16_t rowsTop = static_cast<int16_t>(tableY + hdrH);

  for (int i = 0; i < crittofrase::kMaxRecords; ++i) {
    const int16_t ry = static_cast<int16_t>(rowsTop + i * rowH);
    const bool has = i < count;
    if (i > 0) target.fill(fui::makeRect(contentX, ry, contentW, 1), kBlack, 0);

    char rankBuf[8];
    std::snprintf(rankBuf, sizeof(rankBuf), "#%d", i + 1);
    drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 4), ry, 48, rowH), rankBuf,
                     toybox::kUiFont, fui::Color::Black);

    if (has) {
      const auto& r = st.records[activeTab][i];
      char bPct[12], bMov[12], bLiv[12], bBit[12];
      std::snprintf(bPct, sizeof(bPct), "%u%%", static_cast<unsigned>(r.discoveredPct));
      std::snprintf(bMov, sizeof(bMov), "%u", static_cast<unsigned>(r.moves));
      std::snprintf(bLiv, sizeof(bLiv), "%u", static_cast<unsigned>(r.livesLeft));
      std::snprintf(bBit, sizeof(bBit), "%u", static_cast<unsigned>(r.bitsLeft));
      drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 48), ry, 118, rowH), bPct,
                       toybox::kUiFont, fui::Color::Black);
      drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 166), ry, 102, rowH), bMov,
                       toybox::kUiFont, fui::Color::Black);
      drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 268), ry, 90, rowH), bLiv,
                       toybox::kUiFont, fui::Color::Black);
      drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 358), ry, 90, rowH), bBit,
                       toybox::kUiFont, fui::Color::Black);
    } else {
      drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 48), ry, 118, rowH), "--",
                       toybox::kTileFont, fui::Color::Black);
      drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 166), ry, 102, rowH), "--",
                       toybox::kTileFont, fui::Color::Black);
      drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 268), ry, 90, rowH), "--",
                       toybox::kTileFont, fui::Color::Black);
      drawCenteredText(target, fui::makeRect(static_cast<int16_t>(contentX + 358), ry, 90, rowH), "--",
                       toybox::kTileFont, fui::Color::Black);
    }
  }
  target.stroke(fui::makeRect(contentX, tableY, contentW, boxH), kBlack, 3, 0);

  return layout;
}

ScreenLayout buildGame(toybox::Screen& screen, const Game& game) {
  ScreenLayout layout;
  auto& frame = screen.frame();
  auto& target = frame.target();
  const fui::Rect area = screen.frame().safeRect();

  // Band 1: Header (Top Bar)
  drawHeaderBand(frame, area, game, layout);

  const int16_t margin = 14;
  const int16_t contentX = static_cast<int16_t>(area.x + margin);
  const int16_t contentW = static_cast<int16_t>(area.width - 2 * margin);

  // Status strip directly below header
  const int16_t stripY = static_cast<int16_t>(area.y + 72);
  const int16_t stripH = 26;
  char leftInfo[48];
  if (game.phase() == Phase::AllIn) {
    std::snprintf(leftInfo, sizeof(leftInfo), "ALL-IN | %d%%", game.discoveredPercentBeforeAllIn());
  } else {
    std::snprintf(leftInfo, sizeof(leftInfo), "%s | %d%%", game.config().name, game.discoveredPercent());
  }
  const int16_t leftW =
      static_cast<int16_t>(contentW * ((game.phase() == Phase::AllIn) ? 38 : 44) / 100);
  drawLeftText(target, fui::makeRect(contentX, stripY, leftW, stripH), leftInfo, toybox::kTileFont, fui::Color::Black);
  if (game.statusMessage() != nullptr) {
    drawRightText(target, fui::makeRect(static_cast<int16_t>(contentX + leftW), stripY,
                                        static_cast<int16_t>(contentW - leftW), stripH),
                  game.statusMessage(), toybox::kTileFont, fui::Color::Black);
  }

  // Band 2: Board (Center) — redistributed to use full vertical height (no key-hint footer)
  const int16_t boardY = static_cast<int16_t>(stripY + stripH + 8);
  const int16_t kbH = 334;
  const int16_t bottomPad = 10;
  const int16_t boardH = static_cast<int16_t>(std::max<int>(210, area.height - (boardY - area.y) - kbH - bottomPad - 10));
  const fui::Rect boardRect = fui::makeRect(contentX, boardY, contentW, boardH);
  drawPhraseBoard(frame, boardRect, game, layout);

  // Band 3: Keyboard & Actions (Bottom)
  const int16_t kbY = static_cast<int16_t>(boardY + boardH + 10);
  const fui::Rect kbArea = fui::makeRect(contentX, kbY, contentW, kbH);
  drawKeyboardBand(frame, kbArea, game, layout);

  return layout;
}

ScreenLayout buildEnd(toybox::Screen& screen, const Game& game) {
  ScreenLayout layout;
  auto& frame = screen.frame();
  auto& target = frame.target();
  const fui::Rect area = screen.frame().safeRect();

  const bool won = (game.phase() == Phase::Victory);
  const int16_t bandH = 60;
  const fui::Rect band = fui::makeRect(area.x, area.y, area.width, bandH);
  target.fill(band, kBlack);
  drawLeftText(target, fui::makeRect(static_cast<int16_t>(area.x + 16), area.y, 340, bandH),
               won ? "VITTORIA!" : "GAME OVER", toybox::kDisplayFont, fui::Color::White);

  const int16_t margin = 16;
  const int16_t contentX = static_cast<int16_t>(area.x + margin);
  const int16_t contentW = static_cast<int16_t>(area.width - 2 * margin);

  // Complete phrase box (square 4px frame)
  const fui::Rect phraseBox = fui::makeRect(contentX, static_cast<int16_t>(band.y + bandH + 20), contentW, 180);
  target.fill(phraseBox, kWhite, 0);
  target.stroke(phraseBox, kBlack, 4, 0);

  char catBuf[36];
  uppercaseAscii(game.phrase().category, catBuf, sizeof(catBuf));
  drawCenteredText(target, fui::makeRect(phraseBox.x, static_cast<int16_t>(phraseBox.y + 12), phraseBox.width, 24),
                   catBuf, toybox::kTileFont, fui::Color::Black);

  // Render full phrase cleanly wrapped (with accented letters via kTileFont = kReadingBoldFontId)
  crittofrase::PhraseCell fullCells[crittofrase::kMaxPhraseLen];
  const int fullCount = crittofrase::decodeUtf8Phrase(game.phrase().text, fullCells, crittofrase::kMaxPhraseLen);
  WrappedLine lines[crittofrase::kMaxWrappedLines];
  const int lineCount = crittofrase::wrapCells(fullCells, fullCount, 24, lines, crittofrase::kMaxWrappedLines);
  const int16_t lineH = 28;
  const int16_t blockH = static_cast<int16_t>(lineCount * lineH);
  const int16_t textTop = static_cast<int16_t>(phraseBox.y + 42 + (phraseBox.height - 54 - blockH) / 2);
  for (int r = 0; r < lineCount; ++r) {
    char lineBuf[128] = {};
    size_t pos = 0;
    for (int c = 0; c < lines[r].count; ++c) {
      const char* u = fullCells[lines[r].start + c].utf8;
      for (size_t k = 0; u[k] != '\0' && pos + 1 < sizeof(lineBuf); ++k) {
        lineBuf[pos++] = u[k];
      }
    }
    lineBuf[pos] = '\0';
    drawCenteredText(target, fui::makeRect(static_cast<int16_t>(phraseBox.x + 12),
                                           static_cast<int16_t>(textTop + r * lineH),
                                           static_cast<int16_t>(phraseBox.width - 24), lineH),
                     lineBuf, toybox::kTileFont, fui::Color::Black);
  }

  // Stats card (square 3px frame)
  const fui::Rect statsBox = fui::makeRect(contentX, static_cast<int16_t>(phraseBox.y + phraseBox.height + 18),
                                           contentW, 146);
  target.fill(statsBox, kWhite, 0);
  target.stroke(statsBox, kBlack, 3, 0);

  char line1[48];
  char line2[48];
  char line3[48];
  std::snprintf(line1, sizeof(line1), "MOSSE TOTALI: %d  (PAR: %u)", game.moves(),
                static_cast<unsigned>(game.phrase().par));
  std::snprintf(line2, sizeof(line2), "RISOLTA CON IL %d%% SCOPERTO", game.discoveredPercentBeforeAllIn());
  std::snprintf(line3, sizeof(line3), "VITE: %d/%d   |   BIT RESIDUI: %d", game.lives(), game.maxLives(),
                game.bitCount());

  drawCenteredText(target, fui::makeRect(statsBox.x, static_cast<int16_t>(statsBox.y + 18), statsBox.width, 32), line1,
                   toybox::kUiFont, fui::Color::Black);
  drawCenteredText(target, fui::makeRect(statsBox.x, static_cast<int16_t>(statsBox.y + 58), statsBox.width, 30),
                   won ? line2 : "RITENTA LA PROSSIMA FRASE", toybox::kTileFont, fui::Color::Black);
  drawCenteredText(target, fui::makeRect(statsBox.x, static_cast<int16_t>(statsBox.y + 98), statsBox.width, 32), line3,
                   toybox::kUiFont, fui::Color::Black);

  // 3 action buttons: Nuova Partita / Cambia Difficolta / Esci
  const char* const labels[3] = {"NUOVA PARTITA", "CAMBIA DIFFICOLTA", "ESCI"};
  const int16_t btnH = 54;
  const int16_t btnGap = 12;
  const int16_t btnsTop = static_cast<int16_t>(area.y + area.height - (3 * btnH + 2 * btnGap) - 24);
  for (int i = 0; i < 3; ++i) {
    const fui::Rect btn = fui::makeRect(contentX, static_cast<int16_t>(btnsTop + i * (btnH + btnGap)), contentW, btnH);
    layout.endRows[i] = btn;
    const bool sel = (game.endMenuSelection() == i);
    drawActionButton(target, btn, labels[i], sel, true, sel);
    frame.hit(btn, ActionEndMenu, i);
  }

  return layout;
}

}  // namespace crittofraseui
