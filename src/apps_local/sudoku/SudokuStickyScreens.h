#pragma once

// Schermate minimaliste Toybox 1-bit (480x800) per Sudoku su reTerminal Sticky.
// Freestanding: usa solo FreeInkUI e ToyboxTokens/ToyboxScreen, senza dipendenze
// da Arduino o GfxRenderer, cosi geometria e hit-test restano verificabili su PC.
//
// Regole rispettate:
//   - Tutti i testi in ASCII puro (subset nativo del font Jersey 25, zero buchi).
//   - Icone menu (=), orologino, gomma e radio dot disegnate in 1-bit procedurale.
//   - Selezione cella disegnata in un passaggio separato DOPO celle e linee.
//   - Indizi fissi con dither 25% LightGray (non cambiano mai -> zero ghosting).
//   - Menu e Result stanno 100% dentro 480x800 fissi senza scroll.

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "../ui/ToyboxScreen.h"
#include "SudokuStickyMod.h"

namespace sudoku_sticky_ui {

namespace fui = freeink::ui;
namespace sk = sudoku;
namespace ss = sudoku_sticky;

inline constexpr int16_t kCell = 50;
inline constexpr int16_t kGridSide = kCell * sk::kSize;  // 450
inline constexpr int16_t kBoardTop = 60;
inline constexpr int16_t kBoxRule = 3;

inline constexpr int16_t kPadCols = 5;
inline constexpr int16_t kPadRows = 2;
inline constexpr int16_t kPadKeyW = 84;
inline constexpr int16_t kPadKeyH = 66;
inline constexpr int16_t kPadGapX = 7;
inline constexpr int16_t kPadGapY = 8;
inline constexpr int16_t kPadWidth = kPadCols * kPadKeyW + (kPadCols - 1) * kPadGapX;  // 448
inline constexpr int16_t kPencilY = 528;
inline constexpr int16_t kPencilH = 46;
inline constexpr int16_t kPadTop = 588;

inline int16_t gridLeft(const fui::DeviceContext& device) {
  return static_cast<int16_t>((device.width - kGridSide) / 2);
}

inline int16_t padLeft(const fui::DeviceContext& device) {
  return static_cast<int16_t>((device.width - kPadWidth) / 2);
}

inline fui::Rect menuBtnRect(const fui::DeviceContext& device) {
  return fui::makeRect(gridLeft(device), 10, 152, 42);
}

inline fui::Rect clockBtnRect(const fui::DeviceContext& device) {
  const int16_t w = 104;
  return fui::makeRect(static_cast<int16_t>(gridLeft(device) + kGridSide - w), 10, w, 42);
}

inline fui::Rect pencilBtnRect(const fui::DeviceContext& device) {
  return fui::makeRect(gridLeft(device), kPencilY, kGridSide, kPencilH);
}

inline fui::Rect cellRect(const fui::DeviceContext& device, const int cell) {
  return fui::makeRect(static_cast<int16_t>(gridLeft(device) + (cell % sk::kSize) * kCell),
                       static_cast<int16_t>(kBoardTop + (cell / sk::kSize) * kCell), kCell, kCell);
}

inline bool cellAt(const fui::DeviceContext& device, const int x, const int y, int& outCell) {
  const int16_t left = gridLeft(device);
  if (x < left || y < kBoardTop) return false;
  const int col = (x - left) / kCell;
  const int row = (y - kBoardTop) / kCell;
  if (col < 0 || col >= sk::kSize || row < 0 || row >= sk::kSize) return false;
  outCell = row * sk::kSize + col;
  return true;
}

// Indici tasto: 0..4 => 1,2,3,4,5 ; 5..9 => 6,7,8,9,0 (0 = cancella).
inline int padKeyValue(const int index) { return index == 9 ? 0 : (index + 1); }

inline fui::Rect padKeyRect(const fui::DeviceContext& device, const int index) {
  const int col = index % kPadCols;
  const int row = index / kPadCols;
  return fui::makeRect(static_cast<int16_t>(padLeft(device) + col * (kPadKeyW + kPadGapX)),
                       static_cast<int16_t>(kPadTop + row * (kPadKeyH + kPadGapY)), kPadKeyW, kPadKeyH);
}

inline bool padKeyAt(const fui::DeviceContext& device, const int x, const int y, int& outDigit) {
  for (int i = 0; i < 10; ++i) {
    const fui::Rect r = padKeyRect(device, i);
    if (x >= r.x && x < r.right() && y >= r.y && y < r.bottom()) {
      outDigit = padKeyValue(i);
      return true;
    }
  }
  return false;
}

inline bool hitRect(const fui::Rect& r, const int x, const int y) {
  return x >= r.x && x < r.right() && y >= r.y && y < r.bottom();
}

// Geometria schermata Menu/Record (fissa in 480x800, zero scroll).
inline fui::Rect menuCloseRect(const fui::DeviceContext& device) {
  return fui::makeRect(static_cast<int16_t>(device.width - 56), 10, 44, 40);
}

inline fui::Rect menuDiffRect(const fui::DeviceContext& device, const int idx) {
  const int16_t x = toybox::kMargin;
  const int16_t w = static_cast<int16_t>(device.width - 2 * toybox::kMargin);
  return fui::makeRect(x, static_cast<int16_t>(94 + idx * 72), w, 64);
}

inline fui::Rect menuRecordsRect(const fui::DeviceContext& device) {
  const int16_t x = toybox::kMargin;
  const int16_t w = static_cast<int16_t>(device.width - 2 * toybox::kMargin);
  return fui::makeRect(x, 320, w, 156);
}

inline fui::Rect menuFontRect(const fui::DeviceContext& device) {
  const int16_t x = toybox::kMargin;
  const int16_t totalW = static_cast<int16_t>(device.width - 2 * toybox::kMargin);
  const int16_t syncW = 128;
  const int16_t gap = 10;
  return fui::makeRect(x, 488, static_cast<int16_t>(totalW - syncW - gap), 48);
}

inline fui::Rect menuSyncRect(const fui::DeviceContext& device) {
  const int16_t syncW = 128;
  return fui::makeRect(static_cast<int16_t>(device.width - toybox::kMargin - syncW), 488, syncW, 48);
}

// Geometria schermata Storico Record Top 10 (fissa in 480x800, sopra fascia Home y <= 688).
inline fui::Rect recordsCloseRect(const fui::DeviceContext& device) {
  return menuCloseRect(device);
}

inline fui::Rect recordsTabRect(const fui::DeviceContext& device, const int idx) {
  const int16_t gap = 8;
  const int16_t totalW = static_cast<int16_t>(device.width - 2 * toybox::kMargin);
  const int16_t tabW = static_cast<int16_t>((totalW - 2 * gap) / 3);
  return fui::makeRect(static_cast<int16_t>(toybox::kMargin + idx * (tabW + gap)), 72, tabW, 42);
}

inline fui::Rect recordsPrevRect(const fui::DeviceContext& device) {
  return fui::makeRect(toybox::kMargin, 634, 140, 48);
}

inline fui::Rect recordsNextRect(const fui::DeviceContext& device) {
  return fui::makeRect(static_cast<int16_t>(device.width - toybox::kMargin - 140), 634, 140, 48);
}

inline fui::Rect menuResumeRect(const fui::DeviceContext& device) {
  const int16_t x = toybox::kMargin;
  const int16_t w = static_cast<int16_t>(device.width - 2 * toybox::kMargin);
  return fui::makeRect(x, 558, w, 52);
}

inline fui::Rect menuNewRect(const fui::DeviceContext& device) {
  const int16_t x = toybox::kMargin;
  const int16_t w = static_cast<int16_t>(device.width - 2 * toybox::kMargin);
  return fui::makeRect(x, 622, w, 52);
}

// Geometria schermata Result/Completamento.
inline fui::Rect resultMenuRect(const fui::DeviceContext& device) {
  const int16_t x = toybox::kMargin;
  const int16_t w = static_cast<int16_t>((device.width - 2 * toybox::kMargin - 16) / 2);
  return fui::makeRect(x, 608, w, 58);
}

inline fui::Rect resultNewRect(const fui::DeviceContext& device) {
  const int16_t w = static_cast<int16_t>((device.width - 2 * toybox::kMargin - 16) / 2);
  return fui::makeRect(static_cast<int16_t>(device.width - toybox::kMargin - w), 608, w, 58);
}

// Helper grafici 1-bit locali.
inline void fillOutline(toybox::Screen& screen, const fui::Rect& box, const int16_t weight,
                        const bool whiteInk = false) {
  const fui::Paint p = fui::Paint::solid(whiteInk ? fui::Color::White : fui::Color::Black);
  screen.target().fill(fui::makeRect(box.x, box.y, box.width, weight), p);
  screen.target().fill(fui::makeRect(box.x, static_cast<int16_t>(box.bottom() - weight), box.width, weight), p);
  screen.target().fill(fui::makeRect(box.x, box.y, weight, box.height), p);
  screen.target().fill(fui::makeRect(static_cast<int16_t>(box.right() - weight), box.y, weight, box.height), p);
}

inline void drawMenuIcon(toybox::Screen& screen, const int16_t x, const int16_t y) {
  const fui::Paint black = fui::Paint::solid(fui::Color::Black);
  screen.target().fill(fui::makeRect(x, y, 20, 3), black);
  screen.target().fill(fui::makeRect(x, static_cast<int16_t>(y + 7), 20, 3), black);
  screen.target().fill(fui::makeRect(x, static_cast<int16_t>(y + 14), 20, 3), black);
}

// Iconcina orologino 1-bit (quadrante ottagonale nitido + 2 lancette).
inline void drawClockIcon(toybox::Screen& screen, const int16_t cx, const int16_t cy) {
  const fui::Paint black = fui::Paint::solid(fui::Color::Black);
  const fui::Paint white = fui::Paint::solid(fui::Color::White);
  const int16_t r = 11;
  // Cerchio stilizzato pixel-perfect con angoli tagliati.
  screen.target().fill(fui::makeRect(static_cast<int16_t>(cx - r + 3), static_cast<int16_t>(cy - r),
                                     static_cast<int16_t>(2 * r - 6), static_cast<int16_t>(2 * r)),
                       black);
  screen.target().fill(fui::makeRect(static_cast<int16_t>(cx - r), static_cast<int16_t>(cy - r + 3),
                                     static_cast<int16_t>(2 * r), static_cast<int16_t>(2 * r - 6)),
                       black);
  const int16_t ri = r - 2;
  screen.target().fill(fui::makeRect(static_cast<int16_t>(cx - ri + 2), static_cast<int16_t>(cy - ri),
                                     static_cast<int16_t>(2 * ri - 4), static_cast<int16_t>(2 * ri)),
                       white);
  screen.target().fill(fui::makeRect(static_cast<int16_t>(cx - ri), static_cast<int16_t>(cy - ri + 2),
                                     static_cast<int16_t>(2 * ri), static_cast<int16_t>(2 * ri - 4)),
                       white);
  // Lancetta verticale (ore) e orizzontale (minuti).
  screen.target().fill(fui::makeRect(static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy - 6), 2, 7), black);
  screen.target().fill(fui::makeRect(cx, static_cast<int16_t>(cy - 1), 6, 2), black);
}

// Icona cancella/gomma (etichetta con X interna) in 1-bit procedurale.
inline void drawEraseIcon(toybox::Screen& screen, const fui::Rect& key, const bool inverted) {
  const fui::Paint fg = fui::Paint::solid(inverted ? fui::Color::White : fui::Color::Black);
  const int16_t cx = static_cast<int16_t>(key.x + key.width / 2);
  const int16_t cy = static_cast<int16_t>(key.y + key.height / 2);
  // Contorno tasto cancella.
  const int16_t bodyX = static_cast<int16_t>(cx - 8);
  const int16_t bodyW = 24;
  const int16_t bodyY = static_cast<int16_t>(cy - 10);
  const int16_t bodyH = 20;
  screen.target().fill(fui::makeRect(bodyX, bodyY, bodyW, 3), fg);
  screen.target().fill(fui::makeRect(bodyX, static_cast<int16_t>(bodyY + bodyH - 3), bodyW, 3), fg);
  screen.target().fill(fui::makeRect(static_cast<int16_t>(bodyX + bodyW - 3), bodyY, 3, bodyH), fg);
  // Punta sinistra.
  for (int16_t i = 0; i < 10; ++i) {
    const int16_t px = static_cast<int16_t>(bodyX - i);
    screen.target().fill(fui::makeRect(px, static_cast<int16_t>(bodyY + i), 3, 2), fg);
    screen.target().fill(fui::makeRect(px, static_cast<int16_t>(bodyY + bodyH - 2 - i), 3, 2), fg);
  }
  // Piccola X al centro.
  for (int16_t i = -4; i <= 4; ++i) {
    screen.target().fill(fui::makeRect(static_cast<int16_t>(cx + 3 + i), static_cast<int16_t>(cy + i), 3, 2), fg);
    screen.target().fill(fui::makeRect(static_cast<int16_t>(cx + 3 + i), static_cast<int16_t>(cy - i - 1), 3, 2), fg);
  }
}

// Disegna una cifra geometrica leggera 1-bit (stesso stile per indizi, inseriti e matita).
// - Cifre grandi: w=18, h=28, stroke=2 (leggere e nitide; 1 con bandierina+base, 7 con sbarretta).
// - Cifre a matita: w=7, h=10, stroke=1 (5 aperto in basso a sx, 6 chiuso con asta sx intera).
inline void fillStrokeH(toybox::Screen& screen, const int16_t x, const int16_t y, const int16_t w, const int16_t s,
                        const fui::Paint fg) {
  if (w > 0 && s > 0) screen.target().fill(fui::makeRect(x, y, w, s), fg);
}

inline void fillStrokeV(toybox::Screen& screen, const int16_t x, const int16_t y, const int16_t h, const int16_t s,
                        const fui::Paint fg) {
  if (h > 0 && s > 0) screen.target().fill(fui::makeRect(x, y, s, h), fg);
}

inline void fillStrokeDiag(toybox::Screen& screen, const int16_t x0, const int16_t y0, const int16_t x1,
                           const int16_t y1, const int16_t s, const fui::Paint fg) {
  const int steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
  if (steps == 0) {
    screen.target().fill(fui::makeRect(x0, y0, s, s), fg);
    return;
  }
  for (int i = 0; i <= steps; ++i) {
    const int16_t px = static_cast<int16_t>(x0 + ((x1 - x0) * i) / steps);
    const int16_t py = static_cast<int16_t>(y0 + ((y1 - y0) * i) / steps);
    screen.target().fill(fui::makeRect(px, py, s, s), fg);
  }
}

inline void drawLightDigit(toybox::Screen& screen, const fui::Rect& box, const int digit, const int16_t w,
                           const int16_t h, const int16_t s, const fui::Color color = fui::Color::Black) {
  if (digit < 1 || digit > 9) return;
  const fui::Paint fg = fui::Paint::solid(color);
  const int16_t x0 = static_cast<int16_t>(box.x + (box.width - w) / 2);
  const int16_t y0 = static_cast<int16_t>(box.y + (box.height - h) / 2);
  const int16_t xR = static_cast<int16_t>(x0 + w - s);
  const int16_t yB = static_cast<int16_t>(y0 + h - s);
  const int16_t yM = static_cast<int16_t>(y0 + (h - s) / 2);
  const int16_t xC = static_cast<int16_t>(x0 + (w - s) / 2);
  const int16_t hTop = static_cast<int16_t>(yM - y0 + s);
  const int16_t hBot = static_cast<int16_t>(yB - yM + s);
  const int16_t wShort = static_cast<int16_t>(w - s);

  switch (digit) {
    case 1: {
      // 1 ben distinto dal 7: bandierina inclinata corta in alto a sx + asta centrale + piedino di base.
      const int16_t stemX = static_cast<int16_t>(xC + (w >= 12 ? 1 : 0));
      const int16_t flagLen = static_cast<int16_t>(w / 3 + 1);
      fillStrokeDiag(screen, static_cast<int16_t>(stemX - flagLen), static_cast<int16_t>(y0 + flagLen - 1), stemX, y0,
                     s, fg);
      fillStrokeV(screen, stemX, y0, h, s, fg);
      const int16_t baseW = static_cast<int16_t>(w >= 12 ? w - 4 : w);
      const int16_t baseX = static_cast<int16_t>(x0 + (w - baseW) / 2);
      fillStrokeH(screen, baseX, yB, baseW, s, fg);
      break;
    }
    case 2:
      fillStrokeH(screen, x0, y0, w, s, fg);
      fillStrokeV(screen, xR, y0, hTop, s, fg);
      fillStrokeH(screen, x0, yM, w, s, fg);
      fillStrokeV(screen, x0, yM, hBot, s, fg);
      fillStrokeH(screen, x0, yB, w, s, fg);
      break;
    case 3:
      fillStrokeH(screen, x0, y0, w, s, fg);
      fillStrokeV(screen, xR, y0, h, s, fg);
      fillStrokeH(screen, static_cast<int16_t>(x0 + (w >= 12 ? 3 : 1)), yM,
                  static_cast<int16_t>(w - (w >= 12 ? 3 : 1)), s, fg);
      fillStrokeH(screen, x0, yB, w, s, fg);
      break;
    case 4:
      fillStrokeV(screen, x0, y0, hTop, s, fg);
      fillStrokeH(screen, x0, yM, w, s, fg);
      fillStrokeV(screen, static_cast<int16_t>(xR - (w >= 12 ? 2 : 0)), y0, h, s, fg);
      break;
    case 5:
      // 5 ben distinto dal 6: barra alta piena, asta sx SOLO in alto, mezzo pieno, asta dx SOLO in basso (sx aperta).
      fillStrokeH(screen, x0, y0, w, s, fg);
      fillStrokeV(screen, x0, y0, hTop, s, fg);
      fillStrokeH(screen, x0, yM, wShort, s, fg);
      fillStrokeV(screen, xR, yM, hBot, s, fg);
      fillStrokeH(screen, x0, yB, wShort, s, fg);
      break;
    case 6:
      // 6 ben distinto dal 5: lato alto aperto a dx (niente barra alta larga), asta sx INTERA, anello basso chiuso.
      fillStrokeH(screen, x0, y0, static_cast<int16_t>(w >= 12 ? w - 3 : w / 2 + 1), s, fg);
      fillStrokeV(screen, x0, y0, h, s, fg);
      fillStrokeH(screen, x0, yM, w, s, fg);
      fillStrokeV(screen, xR, yM, hBot, s, fg);
      fillStrokeH(screen, x0, yB, w, s, fg);
      break;
    case 7: {
      // 7 ben distinto dall'1: barra superiore piena + diagonale netta verso il basso + taglietto centrale.
      fillStrokeH(screen, x0, y0, w, s, fg);
      const int16_t endX = static_cast<int16_t>(x0 + (w >= 12 ? 3 : 2));
      fillStrokeDiag(screen, xR, y0, endX, yB, s, fg);
      if (w >= 12) {
        const int16_t midX = static_cast<int16_t>(x0 + w / 2 - 2);
        fillStrokeH(screen, static_cast<int16_t>(midX - 4), yM, 10, s, fg);
      } else {
        fillStrokeH(screen, static_cast<int16_t>(x0 + 2), yM, static_cast<int16_t>(w - 2), s, fg);
      }
      break;
    }
    case 8:
      fillStrokeH(screen, x0, y0, w, s, fg);
      fillStrokeH(screen, x0, yM, w, s, fg);
      fillStrokeH(screen, x0, yB, w, s, fg);
      fillStrokeV(screen, x0, y0, h, s, fg);
      fillStrokeV(screen, xR, y0, h, s, fg);
      break;
    case 9:
      fillStrokeH(screen, x0, y0, w, s, fg);
      fillStrokeV(screen, x0, y0, hTop, s, fg);
      fillStrokeH(screen, x0, yM, w, s, fg);
      fillStrokeV(screen, xR, y0, h, s, fg);
      fillStrokeH(screen, x0, yB, w, s, fg);
      break;
    default:
      break;
  }
}

inline void drawNotes(toybox::Screen& screen, const fui::Rect& cell, const sk::Mask notes) {
  if (notes == 0) return;
  const int16_t inset = 4;
  const int16_t side = static_cast<int16_t>((cell.width - 2 * inset) / 3);
  for (int digit = 1; digit <= sk::kSize; ++digit) {
    if (!(notes & sk::bitFor(digit))) continue;
    const int16_t col = static_cast<int16_t>((digit - 1) % 3);
    const int16_t row = static_cast<int16_t>((digit - 1) / 3);
    const fui::Rect mini = fui::makeRect(static_cast<int16_t>(cell.x + inset + col * side),
                                         static_cast<int16_t>(cell.y + inset + row * side), side, side);
    drawLightDigit(screen, mini, digit, 7, 10, 1, fui::Color::Black);
  }
}

struct BoardModel {
  const sk::Game* game = nullptr;
  ss::Diff diff = ss::Diff::Hard;
  ss::InputState input{};
  ss::DigitFont digitFont = ss::DigitFont::Sans;
  bool generating = false;
  bool drawExternalDigits = false;
};

inline void buildBoard(toybox::Screen& screen, const BoardModel& model) {
  if (!model.game) return;
  const sk::Game& game = *model.game;
  const fui::DeviceContext& device = screen.device();
  const fui::Paint black = fui::Paint::solid(fui::Color::Black);
  const fui::Paint white = fui::Paint::solid(fui::Color::White);

  // 1. Micro-barra superiore: Menu (= DIFF.) a sx, Orologino / tempo live a dx.
  const fui::Rect menuBtn = menuBtnRect(device);
  drawMenuIcon(screen, static_cast<int16_t>(menuBtn.x + 2), static_cast<int16_t>(menuBtn.y + 12));
  fui::TextStyle menuTxt;
  menuTxt.font = toybox::kTileFont;
  menuTxt.align = fui::TextAlign::Left;
  menuTxt.color = fui::Color::Black;
  screen.target().text(
      toybox::inkCentred(fui::makeRect(static_cast<int16_t>(menuBtn.x + 30), menuBtn.y,
                                       static_cast<int16_t>(menuBtn.width - 30), menuBtn.height),
                         toybox::kTileCut),
      ss::diffShort(model.diff), menuTxt);

  const fui::Rect clockBtn = clockBtnRect(device);
  if (model.input.showClock) {
    fillOutline(screen, clockBtn, toybox::kHairline);
    char clockText[16];
    ss::formatTime(game.elapsedMs, clockText, sizeof(clockText));
    fui::TextStyle clkTxt;
    clkTxt.font = toybox::kBodyFont;
    clkTxt.align = fui::TextAlign::Center;
    clkTxt.color = fui::Color::Black;
    screen.target().text(toybox::inkCentred(clockBtn, toybox::kUiCut), clockText, clkTxt);
  } else {
    drawClockIcon(screen, static_cast<int16_t>(clockBtn.right() - 18),
                  static_cast<int16_t>(clockBtn.y + clockBtn.height / 2));
  }

  // 2. Griglia 9x9 pulita (ZERO evidenziazioni automatiche, ZERO conflitti).
  const int16_t left = gridLeft(device);
  screen.target().fill(fui::makeRect(static_cast<int16_t>(left - toybox::kFrame),
                                     static_cast<int16_t>(kBoardTop - toybox::kFrame),
                                     static_cast<int16_t>(kGridSide + 2 * toybox::kFrame),
                                     static_cast<int16_t>(kGridSide + 2 * toybox::kFrame)),
                       black);
  screen.target().fill(fui::makeRect(left, kBoardTop, kGridSide, kGridSide), white);

  if (model.generating) {
    fui::TextStyle waitTxt;
    waitTxt.font = toybox::kBodyFont;
    waitTxt.align = fui::TextAlign::Center;
    waitTxt.color = fui::Color::Black;
    screen.target().text(toybox::inkCentred(fui::makeRect(left, kBoardTop, kGridSide, kGridSide), toybox::kUiCut),
                         "PREPARAZIONE...", waitTxt);
  } else {
    for (int cell = 0; cell < sk::kCells; ++cell) {
      const fui::Rect box = cellRect(device, cell);
      const bool clue = sk::isGiven(game, cell);
      const uint8_t value = sk::valueAt(game, cell);

      // Toybox One Rule: indizi fissi con dither 25% (mai ridipinti -> zero ghosting).
      if (clue) {
        screen.target().fill(box, fui::Paint::dither(fui::Color::LightGray));
      }

      if (value != 0) {
        // Piccola tessera bianca sotto gli indizi fissi per massima leggibilita.
        if (clue) {
          screen.target().fill(fui::makeRect(static_cast<int16_t>(box.x + 8), static_cast<int16_t>(box.y + 5),
                                             static_cast<int16_t>(box.width - 16),
                                             static_cast<int16_t>(box.height - 10)),
                               white);
        }
        // Stessa identica dimensione leggera per indizi fissi e numeri inseriti dall'utente.
        if (!model.drawExternalDigits) {
          drawLightDigit(screen, box, value, 18, 28, 2, fui::Color::Black);
        }
      } else {
        // Nota: disegniamo ESATTAMENTE le note dell'utente (mai auto-cancellate).
        if (!model.drawExternalDigits) {
          drawNotes(screen, box, game.note[cell]);
        }
      }
    }

    // Linee interne in passaggio dedicato.
    for (int index = 1; index < sk::kSize; ++index) {
      const bool boxEdge = index % sk::kBoxSize == 0;
      const int16_t weight = boxEdge ? kBoxRule : toybox::kHairline;
      const int16_t offset = static_cast<int16_t>(index * kCell - weight / 2);
      screen.target().fill(fui::makeRect(static_cast<int16_t>(left + offset), kBoardTop, weight, kGridSide), black);
      screen.target().fill(fui::makeRect(left, static_cast<int16_t>(kBoardTop + offset), kGridSide, weight), black);
    }

    // Cornice doppia sulla cella selezionata (passaggio finale sopra tutte le linee).
    if (model.input.selectedCell >= 0 && model.input.selectedCell < sk::kCells) {
      const fui::Rect sel = cellRect(device, model.input.selectedCell);
      fillOutline(screen, sel, 3, false);
      fillOutline(screen,
                  fui::makeRect(static_cast<int16_t>(sel.x + 3), static_cast<int16_t>(sel.y + 3),
                                static_cast<int16_t>(sel.width - 6), static_cast<int16_t>(sel.height - 6)),
                  2, true);
      fillOutline(screen,
                  fui::makeRect(static_cast<int16_t>(sel.x + 5), static_cast<int16_t>(sel.y + 5),
                                static_cast<int16_t>(sel.width - 10), static_cast<int16_t>(sel.height - 10)),
                  2, false);
    }
  }

  // 3. Unico tasto MATITA.
  const fui::Rect pencil = pencilBtnRect(device);
  screen.target().fill(pencil, model.input.pencilMode ? black : white);
  fillOutline(screen, pencil, toybox::kRule, false);
  fui::TextStyle pStyle;
  pStyle.font = toybox::kBodyFont;
  pStyle.align = fui::TextAlign::Center;
  pStyle.color = model.input.pencilMode ? fui::Color::White : fui::Color::Black;
  screen.target().text(toybox::inkCentred(pencil, toybox::kUiCut),
                       model.input.pencilMode ? "MATITA ATTIVA" : "MATITA", pStyle);

  // 4. Tastierino 2x5 (1..9 + cancella).
  for (int i = 0; i < 10; ++i) {
    const int digit = padKeyValue(i);
    const fui::Rect key = padKeyRect(device, i);
    const bool active = model.input.activeNum == digit;
    screen.target().fill(key, active ? black : white);
    fillOutline(screen, key, toybox::kRule, false);
    if (digit == 0) {
      drawEraseIcon(screen, key, active);
    } else {
      if (!model.drawExternalDigits) {
        char text[2] = {static_cast<char>('0' + digit), '\0'};
        fui::TextStyle kStyle;
        kStyle.font = toybox::kDisplayFont;
        kStyle.align = fui::TextAlign::Center;
        kStyle.color = active ? fui::Color::White : fui::Color::Black;
        screen.target().text(toybox::inkCentred(key, toybox::kDisplayCut), text, kStyle);
      }
    }
  }
}

struct MenuModel {
  ss::Diff menuDiff = ss::Diff::Hard;
  ss::Diff activeDiff = ss::Diff::Hard;
  ss::DigitFont digitFont = ss::DigitFont::Sans;
  bool hasSlot[ss::kDiffCount] = {};
  const sk::Game* slots[ss::kDiffCount] = {};
  const ss::Records* records = nullptr;
};

inline void buildMenu(toybox::Screen& screen, const MenuModel& model) {
  if (!model.records) return;
  const ss::Records& records = *model.records;
  const fui::DeviceContext& device = screen.device();
  const fui::Paint black = fui::Paint::solid(fui::Color::Black);
  const fui::Paint white = fui::Paint::solid(fui::Color::White);

  const int activeIdx = ss::diffIndex(model.activeDiff);
  const bool activeResumable = model.hasSlot[activeIdx] && model.slots[activeIdx] && model.slots[activeIdx]->solvedFlag == 0;

  // Header fisso nero Toybox (zero ghosting).
  screen.target().fill(fui::makeRect(0, 0, device.width, 60), black);
  fui::TextStyle hTitle;
  hTitle.font = toybox::kDisplayFont;
  hTitle.align = fui::TextAlign::Left;
  hTitle.color = fui::Color::White;
  screen.target().text(toybox::inkCentred(fui::makeRect(toybox::kMargin, 0, 260, 60), toybox::kDisplayCut), "SUDOKU",
                       hTitle);

  if (activeResumable) {
    const fui::Rect close = menuCloseRect(device);
    fillOutline(screen, close, toybox::kHairline, true);
    fui::TextStyle xStyle;
    xStyle.font = toybox::kBodyFont;
    xStyle.align = fui::TextAlign::Center;
    xStyle.color = fui::Color::White;
    screen.target().text(toybox::inkCentred(close, toybox::kUiCut), "X", xStyle);
  }

  // Titolo sezione Difficolta.
  fui::TextStyle secStyle;
  secStyle.font = toybox::kTileFont;
  secStyle.align = fui::TextAlign::Left;
  secStyle.color = fui::Color::Black;
  screen.target().text(toybox::inkCentred(fui::makeRect(toybox::kMargin, 68, 260, 26), toybox::kTileCut),
                       "DIFFICOLTA", secStyle);

  // 3 selettori difficolta (ciascuno con slot partita indipendente).
  for (int i = 0; i < ss::kDiffCount; ++i) {
    const ss::Diff d = static_cast<ss::Diff>(i);
    const bool selected = d == model.menuDiff;
    const bool inProgress = model.hasSlot[i] && model.slots[i] && model.slots[i]->solvedFlag == 0;
    const fui::Rect box = menuDiffRect(device, i);
    screen.target().fill(box, selected ? black : white);
    fillOutline(screen, box, toybox::kRule, false);

    fui::TextStyle nameStyle;
    nameStyle.font = toybox::kBodyFont;
    nameStyle.align = fui::TextAlign::Left;
    nameStyle.color = selected ? fui::Color::White : fui::Color::Black;
    screen.target().text(
        toybox::inkCentred(fui::makeRect(static_cast<int16_t>(box.x + 14), static_cast<int16_t>(box.y + 6),
                                         static_cast<int16_t>(box.width - 150), 32),
                           toybox::kUiCut),
        ss::diffLabel(d), nameStyle);

    if (inProgress) {
      const fui::Rect tagRect = fui::makeRect(static_cast<int16_t>(box.right() - 134), static_cast<int16_t>(box.y + 10),
                                              86, 22);
      fillOutline(screen, tagRect, 1, selected);
      fui::TextStyle tagStyle;
      tagStyle.font = toybox::kTileFont;
      tagStyle.align = fui::TextAlign::Center;
      tagStyle.color = selected ? fui::Color::White : fui::Color::Black;
      screen.target().text(toybox::inkCentred(tagRect, toybox::kTileCut), "IN CORSO", tagStyle);
    }

    fui::TextStyle subStyle;
    subStyle.font = toybox::kTileFont;
    subStyle.align = fui::TextAlign::Left;
    subStyle.color = selected ? fui::Color::White : fui::Color::Black;
    screen.target().text(
        toybox::inkCentred(fui::makeRect(static_cast<int16_t>(box.x + 14), static_cast<int16_t>(box.y + 38),
                                         static_cast<int16_t>(box.width - 64), 24),
                           toybox::kTileCut),
        ss::diffSubtitle(d), subStyle);

    // Indicatore radio 1-bit.
    const int16_t rx = static_cast<int16_t>(box.right() - 36);
    const int16_t ry = static_cast<int16_t>(box.y + (box.height - 20) / 2);
    const fui::Rect radio = fui::makeRect(rx, ry, 20, 20);
    if (selected) {
      fillOutline(screen, radio, 2, true);
      screen.target().fill(fui::makeRect(static_cast<int16_t>(rx + 5), static_cast<int16_t>(ry + 5), 10, 10), white);
    } else {
      fillOutline(screen, radio, 2, false);
    }
  }

  // Sezione Record (toccabile per aprire la Top 10 per difficolta).
  screen.target().fill(fui::makeRect(toybox::kMargin, 314, static_cast<int16_t>(device.width - 2 * toybox::kMargin),
                                     toybox::kRule),
                       black);

  screen.target().text(toybox::inkCentred(fui::makeRect(toybox::kMargin, 322, 220, 24), toybox::kTileCut),
                       "RECORD  TOP 10 >", secStyle);
  char totBuf[24];
  std::snprintf(totBuf, sizeof(totBuf), "TOTALE: %d", ss::totalSolved(records));
  fui::TextStyle totStyle = secStyle;
  totStyle.align = fui::TextAlign::Right;
  screen.target().text(
      toybox::inkCentred(fui::makeRect(static_cast<int16_t>(device.width - toybox::kMargin - 160), 322, 160, 24),
                         toybox::kTileCut),
      totBuf, totStyle);

  const int16_t tblX = toybox::kMargin;
  const int16_t tblW = static_cast<int16_t>(device.width - 2 * toybox::kMargin);
  const int16_t tblY = 350;
  const int16_t hdrH = 26;
  const int16_t rowH = 32;
  screen.target().fill(fui::makeRect(tblX, tblY, tblW, hdrH), black);

  fui::TextStyle thStyle;
  thStyle.font = toybox::kTileFont;
  thStyle.color = fui::Color::White;
  thStyle.align = fui::TextAlign::Left;
  screen.target().text(toybox::inkCentred(fui::makeRect(static_cast<int16_t>(tblX + 10), tblY, 210, hdrH),
                                          toybox::kTileCut),
                       "LIVELLO", thStyle);
  thStyle.align = fui::TextAlign::Center;
  screen.target().text(toybox::inkCentred(fui::makeRect(static_cast<int16_t>(tblX + 230), tblY, 76, hdrH),
                                          toybox::kTileCut),
                       "VINTI", thStyle);
  thStyle.align = fui::TextAlign::Right;
  screen.target().text(toybox::inkCentred(fui::makeRect(static_cast<int16_t>(tblX + 314), tblY,
                                                        static_cast<int16_t>(tblW - 324), hdrH),
                                          toybox::kTileCut),
                       "BEST", thStyle);

  for (int i = 0; i < ss::kDiffCount; ++i) {
    const int16_t ry = static_cast<int16_t>(tblY + hdrH + i * rowH);
    const ss::Diff d = static_cast<ss::Diff>(i);
    if (i > 0) screen.target().fill(fui::makeRect(tblX, ry, tblW, toybox::kHairline), black);

    fui::TextStyle tdStyle;
    tdStyle.font = toybox::kTileFont;
    tdStyle.color = fui::Color::Black;
    tdStyle.align = fui::TextAlign::Left;
    screen.target().text(toybox::inkCentred(fui::makeRect(static_cast<int16_t>(tblX + 10), ry, 210, rowH),
                                            toybox::kTileCut),
                         ss::diffLabel(d), tdStyle);

    char solvedBuf[12];
    std::snprintf(solvedBuf, sizeof(solvedBuf), "%u", records.solved[i]);
    tdStyle.align = fui::TextAlign::Center;
    screen.target().text(toybox::inkCentred(fui::makeRect(static_cast<int16_t>(tblX + 230), ry, 76, rowH),
                                            toybox::kTileCut),
                         solvedBuf, tdStyle);

    char bestBuf[16];
    ss::formatTime(records.bestMs[i], bestBuf, sizeof(bestBuf), true);
    tdStyle.align = fui::TextAlign::Right;
    screen.target().text(toybox::inkCentred(fui::makeRect(static_cast<int16_t>(tblX + 314), ry,
                                                          static_cast<int16_t>(tblW - 324), rowH),
                                            toybox::kTileCut),
                         bestBuf, tdStyle);
  }
  fillOutline(screen, fui::makeRect(tblX, tblY, tblW, static_cast<int16_t>(hdrH + ss::kDiffCount * rowH)),
              toybox::kRule, false);

  // Riga Font numeri (sx) + SYNC cloud Sticky<->Tolino (dx).
  const fui::Rect fBtn = menuFontRect(device);
  screen.target().fill(fBtn, white);
  fillOutline(screen, fBtn, toybox::kRule, false);
  fui::TextStyle flStyle;
  flStyle.font = toybox::kBodyFont;
  flStyle.align = fui::TextAlign::Left;
  flStyle.color = fui::Color::Black;
  screen.target().text(
      toybox::inkCentred(fui::makeRect(static_cast<int16_t>(fBtn.x + 12), fBtn.y, 92, fBtn.height), toybox::kUiCut),
      "FONT", flStyle);
  fui::TextStyle fvStyle = flStyle;
  fvStyle.align = fui::TextAlign::Right;
  char fontVal[24];
  std::snprintf(fontVal, sizeof(fontVal), "%s >", ss::digitFontLabel(model.digitFont));
  screen.target().text(
      toybox::inkCentred(fui::makeRect(static_cast<int16_t>(fBtn.x + 96), fBtn.y,
                                       static_cast<int16_t>(fBtn.width - 108), fBtn.height),
                         toybox::kUiCut),
      fontVal, fvStyle);

  const fui::Rect sBtn = menuSyncRect(device);
  screen.target().fill(sBtn, white);
  fillOutline(screen, sBtn, toybox::kRule, false);
  fui::TextStyle syncStyle;
  syncStyle.font = toybox::kBodyFont;
  syncStyle.align = fui::TextAlign::Center;
  syncStyle.color = fui::Color::Black;
  screen.target().text(toybox::inkCentred(sBtn, toybox::kUiCut), "SYNC", syncStyle);

  // Pulsanti inferiori (sempre sopra la fascia Home 14% = y <= 688).
  const int menuIdx = ss::diffIndex(model.menuDiff);
  const bool resumable = model.hasSlot[menuIdx] && model.slots[menuIdx] && model.slots[menuIdx]->solvedFlag == 0;
  if (resumable) {
    const fui::Rect rBtn = menuResumeRect(device);
    screen.target().fill(rBtn, black);
    fui::TextStyle rStyle;
    rStyle.font = toybox::kBodyFont;
    rStyle.align = fui::TextAlign::Center;
    rStyle.color = fui::Color::White;
    screen.target().text(toybox::inkCentred(rBtn, toybox::kUiCut), "RIPRENDI PARTITA", rStyle);
  }

  const fui::Rect nBtn = menuNewRect(device);
  const bool primaryNew = !resumable;
  screen.target().fill(nBtn, primaryNew ? black : white);
  fillOutline(screen, nBtn, toybox::kRule, false);
  char newLabel[40];
  if (resumable) {
    std::snprintf(newLabel, sizeof(newLabel), "NUOVA PARTITA");
  } else {
    std::snprintf(newLabel, sizeof(newLabel), "AVVIA %s", ss::diffLabel(model.menuDiff));
  }
  fui::TextStyle nStyle;
  nStyle.font = toybox::kBodyFont;
  nStyle.align = fui::TextAlign::Center;
  nStyle.color = primaryNew ? fui::Color::White : fui::Color::Black;
  screen.target().text(toybox::inkCentred(nBtn, toybox::kUiCut), newLabel, nStyle);
}

struct RecordsModel {
  ss::Diff pageDiff = ss::Diff::Hard;
  const ss::Records* records = nullptr;
};

inline void buildRecords(toybox::Screen& screen, const RecordsModel& model) {
  if (!model.records) return;
  const ss::Records& records = *model.records;
  const fui::DeviceContext& device = screen.device();
  const fui::Paint black = fui::Paint::solid(fui::Color::Black);
  const fui::Paint white = fui::Paint::solid(fui::Color::White);
  const int pageIdx = ss::diffIndex(model.pageDiff);

  // Header fisso nero Toybox.
  screen.target().fill(fui::makeRect(0, 0, device.width, 60), black);
  fui::TextStyle hTitle;
  hTitle.font = toybox::kDisplayFont;
  hTitle.align = fui::TextAlign::Left;
  hTitle.color = fui::Color::White;
  screen.target().text(toybox::inkCentred(fui::makeRect(toybox::kMargin, 0, 340, 60), toybox::kDisplayCut),
                       "TOP 10 TEMPI", hTitle);

  const fui::Rect close = recordsCloseRect(device);
  fillOutline(screen, close, toybox::kHairline, true);
  fui::TextStyle xStyle;
  xStyle.font = toybox::kBodyFont;
  xStyle.align = fui::TextAlign::Center;
  xStyle.color = fui::Color::White;
  screen.target().text(toybox::inkCentred(close, toybox::kUiCut), "X", xStyle);

  // 3 tab difficolta (DIFFICILE / MOLTO DIFFICILE / ESTREMO).
  for (int i = 0; i < ss::kDiffCount; ++i) {
    const ss::Diff d = static_cast<ss::Diff>(i);
    const bool active = (i == pageIdx);
    const fui::Rect tab = recordsTabRect(device, i);
    screen.target().fill(tab, active ? black : white);
    fillOutline(screen, tab, toybox::kRule, false);
    fui::TextStyle tStyle;
    tStyle.font = toybox::kTileFont;
    tStyle.align = fui::TextAlign::Center;
    tStyle.color = active ? fui::Color::White : fui::Color::Black;
    screen.target().text(toybox::inkCentred(tab, toybox::kTileCut), ss::diffShort(d), tStyle);
  }

  // Box elenco 10 migliori tempi.
  const int16_t boxX = toybox::kMargin;
  const int16_t boxW = static_cast<int16_t>(device.width - 2 * toybox::kMargin);
  const int16_t boxY = 124;
  const int16_t hdrH = 30;
  const int16_t rowH = 43;
  const int16_t boxH = static_cast<int16_t>(hdrH + ss::kTopTimesCount * rowH);  // 460 -> bottom 584

  screen.target().fill(fui::makeRect(boxX, boxY, boxW, hdrH), black);
  fui::TextStyle subHdr;
  subHdr.font = toybox::kTileFont;
  subHdr.color = fui::Color::White;
  subHdr.align = fui::TextAlign::Left;
  screen.target().text(toybox::inkCentred(fui::makeRect(static_cast<int16_t>(boxX + 12), boxY, 260, hdrH),
                                          toybox::kTileCut),
                       ss::diffLabel(model.pageDiff), subHdr);
  subHdr.align = fui::TextAlign::Right;
  screen.target().text(toybox::inkCentred(fui::makeRect(static_cast<int16_t>(boxX + boxW - 140), boxY, 128, hdrH),
                                          toybox::kTileCut),
                       "TEMPO", subHdr);

  uint32_t topSec[ss::kTopTimesCount] = {};
  const int topCount = ss::getTopTimes(records, model.pageDiff, topSec);

  if (topCount == 0) {
    fui::TextStyle emptyStyle;
    emptyStyle.font = toybox::kBodyFont;
    emptyStyle.align = fui::TextAlign::Center;
    emptyStyle.color = fui::Color::Black;
    screen.target().text(
        toybox::inkCentred(fui::makeRect(boxX, static_cast<int16_t>(boxY + hdrH), boxW,
                                         static_cast<int16_t>(boxH - hdrH)),
                           toybox::kUiCut),
        "NESSUNA PARTITA VINTA", emptyStyle);
  } else {
    for (int i = 0; i < ss::kTopTimesCount; ++i) {
      const int16_t ry = static_cast<int16_t>(boxY + hdrH + i * rowH);
      if (i > 0) screen.target().fill(fui::makeRect(boxX, ry, boxW, toybox::kHairline), black);

      char rankBuf[8];
      std::snprintf(rankBuf, sizeof(rankBuf), "#%d", i + 1);
      fui::TextStyle rkStyle;
      rkStyle.font = toybox::kBodyFont;
      rkStyle.align = fui::TextAlign::Left;
      rkStyle.color = fui::Color::Black;
      screen.target().text(toybox::inkCentred(fui::makeRect(static_cast<int16_t>(boxX + 14), ry, 72, rowH),
                                              toybox::kUiCut),
                           rankBuf, rkStyle);

      if (i == 0 && i < topCount) {
        const fui::Rect bRect = fui::makeRect(static_cast<int16_t>(boxX + 92), static_cast<int16_t>(ry + 10), 66, 22);
        screen.target().fill(bRect, black);
        fui::TextStyle bTxt;
        bTxt.font = toybox::kTileFont;
        bTxt.align = fui::TextAlign::Center;
        bTxt.color = fui::Color::White;
        screen.target().text(toybox::inkCentred(bRect, toybox::kTileCut), "BEST", bTxt);
      }

      char timeBuf[16];
      if (i < topCount) {
        ss::formatTime(topSec[i] * 1000u, timeBuf, sizeof(timeBuf), false);
      } else {
        std::snprintf(timeBuf, sizeof(timeBuf), "--:--");
      }
      fui::TextStyle tmStyle;
      tmStyle.font = toybox::kBodyFont;
      tmStyle.align = fui::TextAlign::Right;
      tmStyle.color = fui::Color::Black;
      screen.target().text(
          toybox::inkCentred(fui::makeRect(static_cast<int16_t>(boxX + boxW - 180), ry, 166, rowH), toybox::kUiCut),
          timeBuf, tmStyle);
    }
  }
  fillOutline(screen, fui::makeRect(boxX, boxY, boxW, boxH), toybox::kRule, false);

  // Riepilogo vinti + media.
  char vintiBuf[28];
  std::snprintf(vintiBuf, sizeof(vintiBuf), "VINTI: %u", records.solved[pageIdx]);
  fui::TextStyle sumStyle;
  sumStyle.font = toybox::kTileFont;
  sumStyle.align = fui::TextAlign::Left;
  sumStyle.color = fui::Color::Black;
  screen.target().text(toybox::inkCentred(fui::makeRect(boxX, 594, 200, 28), toybox::kTileCut), vintiBuf, sumStyle);

  char avgTime[16];
  const uint32_t avgSec = ss::averageTimeSec(records, model.pageDiff);
  ss::formatTime(avgSec * 1000u, avgTime, sizeof(avgTime), true);
  char avgBuf[32];
  std::snprintf(avgBuf, sizeof(avgBuf), "MEDIA: %s", avgTime);
  sumStyle.align = fui::TextAlign::Right;
  screen.target().text(toybox::inkCentred(fui::makeRect(static_cast<int16_t>(boxX + boxW - 220), 594, 220, 28),
                                          toybox::kTileCut),
                       avgBuf, sumStyle);

  // Paginazione in basso (< PREC.  1 / 3  SUCC. >), sopra la fascia Home.
  const fui::Rect prevBtn = recordsPrevRect(device);
  const fui::Rect nextBtn = recordsNextRect(device);
  const bool hasPrev = pageIdx > 0;
  const bool hasNext = pageIdx + 1 < ss::kDiffCount;

  screen.target().fill(prevBtn, white);
  fillOutline(screen, prevBtn, hasPrev ? toybox::kRule : toybox::kHairline, false);
  fui::TextStyle navStyle;
  navStyle.font = toybox::kBodyFont;
  navStyle.align = fui::TextAlign::Center;
  navStyle.color = fui::Color::Black;
  screen.target().text(toybox::inkCentred(prevBtn, toybox::kUiCut), hasPrev ? "< PREC." : "-", navStyle);

  char pageBuf[16];
  std::snprintf(pageBuf, sizeof(pageBuf), "%d / %d", pageIdx + 1, ss::kDiffCount);
  screen.target().text(
      toybox::inkCentred(fui::makeRect(static_cast<int16_t>(prevBtn.right()), 634,
                                       static_cast<int16_t>(nextBtn.x - prevBtn.right()), 48),
                         toybox::kUiCut),
      pageBuf, navStyle);

  screen.target().fill(nextBtn, white);
  fillOutline(screen, nextBtn, hasNext ? toybox::kRule : toybox::kHairline, false);
  screen.target().text(toybox::inkCentred(nextBtn, toybox::kUiCut), hasNext ? "SUCC. >" : "-", navStyle);
}

struct ResultModel {
  ss::Diff diff = ss::Diff::Hard;
  uint32_t elapsedMs = 0;
  bool newBest = false;
  ss::PercentileResult pct{};
};

inline void buildResult(toybox::Screen& screen, const ResultModel& model) {
  const fui::DeviceContext& device = screen.device();
  const fui::Paint black = fui::Paint::solid(fui::Color::Black);
  const fui::Paint white = fui::Paint::solid(fui::Color::White);

  // Header nero Toybox.
  screen.target().fill(fui::makeRect(0, 0, device.width, 60), black);
  fui::TextStyle hTitle;
  hTitle.font = toybox::kDisplayFont;
  hTitle.align = fui::TextAlign::Left;
  hTitle.color = fui::Color::White;
  screen.target().text(toybox::inkCentred(fui::makeRect(toybox::kMargin, 0, 290, 60), toybox::kDisplayCut),
                       "COMPLETATO", hTitle);

  fui::TextStyle diffRight;
  diffRight.font = toybox::kTileFont;
  diffRight.align = fui::TextAlign::Right;
  diffRight.color = fui::Color::White;
  screen.target().text(
      toybox::inkCentred(fui::makeRect(static_cast<int16_t>(device.width - toybox::kMargin - 160), 0, 160, 60),
                         toybox::kTileCut),
      ss::diffShort(model.diff), diffRight);

  // Nome livello completo.
  fui::TextStyle lbl;
  lbl.font = toybox::kBodyFont;
  lbl.align = fui::TextAlign::Center;
  lbl.color = fui::Color::Black;
  screen.target().text(toybox::inkCentred(fui::makeRect(0, 118, device.width, 40), toybox::kUiCut),
                       ss::diffLabel(model.diff), lbl);

  // Tempo finale grande.
  char timeBuf[20];
  ss::formatTime(model.elapsedMs, timeBuf, sizeof(timeBuf));
  fui::TextStyle bigTime;
  bigTime.font = toybox::kDisplayFont;
  bigTime.align = fui::TextAlign::Center;
  bigTime.color = fui::Color::Black;
  screen.target().text(toybox::inkCentred(fui::makeRect(0, 178, device.width, 96), toybox::kDisplayCut), timeBuf,
                       bigTime);

  // Box Percentile con barra 1-bit.
  const int16_t bx = 36;
  const int16_t bw = static_cast<int16_t>(device.width - 2 * bx);
  const int16_t by = 304;
  const int16_t bh = 128;
  fillOutline(screen, fui::makeRect(bx, by, bw, bh), toybox::kFrame, false);

  fui::TextStyle leftLabel;
  leftLabel.font = toybox::kTileFont;
  leftLabel.align = fui::TextAlign::Left;
  leftLabel.color = fui::Color::Black;
  screen.target().text(toybox::inkCentred(fui::makeRect(static_cast<int16_t>(bx + 18), static_cast<int16_t>(by + 16),
                                                        150, 30),
                                          toybox::kTileCut),
                       "PERCENTILE", leftLabel);

  char pctText[32];
  std::snprintf(pctText, sizeof(pctText), "P%d  TOP %d%%", model.pct.percentile, model.pct.topPercent);
  fui::TextStyle rightVal;
  rightVal.font = toybox::kBodyFont;
  rightVal.align = fui::TextAlign::Right;
  rightVal.color = fui::Color::Black;
  screen.target().text(
      toybox::inkCentred(fui::makeRect(static_cast<int16_t>(bx + 150), static_cast<int16_t>(by + 12),
                                       static_cast<int16_t>(bw - 168), 36),
                         toybox::kUiCut),
      pctText, rightVal);

  // Barra 1-bit.
  const int16_t barX = static_cast<int16_t>(bx + 18);
  const int16_t barY = static_cast<int16_t>(by + 58);
  const int16_t barW = static_cast<int16_t>(bw - 36);
  const int16_t barH = 22;
  fillOutline(screen, fui::makeRect(barX, barY, barW, barH), 2, false);
  const int16_t fillW = static_cast<int16_t>(((barW - 4) * model.pct.percentile) / 100);
  if (fillW > 0) {
    screen.target().fill(fui::makeRect(static_cast<int16_t>(barX + 2), static_cast<int16_t>(barY + 2), fillW,
                                       static_cast<int16_t>(barH - 4)),
                         black);
  }

  // Fonte trasparente del percentile.
  char srcBuf[48];
  if (model.pct.personal) {
    std::snprintf(srcBuf, sizeof(srcBuf), "SU %d TUE PARTITE", model.pct.sampleCount);
  } else {
    std::snprintf(srcBuf, sizeof(srcBuf), "STIMA CURVA GLOBALE");
  }
  fui::TextStyle srcStyle;
  srcStyle.font = toybox::kTileFont;
  srcStyle.align = fui::TextAlign::Center;
  srcStyle.color = fui::Color::Black;
  screen.target().text(
      toybox::inkCentred(fui::makeRect(bx, static_cast<int16_t>(by + 92), bw, 24), toybox::kTileCut), srcBuf,
      srcStyle);

  // Badge Nuovo Record se battuto.
  if (model.newBest) {
    const fui::Rect badge = fui::makeRect(110, 464, static_cast<int16_t>(device.width - 220), 44);
    screen.target().fill(badge, black);
    fui::TextStyle bStyle;
    bStyle.font = toybox::kBodyFont;
    bStyle.align = fui::TextAlign::Center;
    bStyle.color = fui::Color::White;
    screen.target().text(toybox::inkCentred(badge, toybox::kUiCut), "NUOVO RECORD", bStyle);
  }

  // Pulsanti inferiori: RECORD e NUOVA.
  const fui::Rect mBtn = resultMenuRect(device);
  screen.target().fill(mBtn, white);
  fillOutline(screen, mBtn, toybox::kRule, false);
  fui::TextStyle mStyle;
  mStyle.font = toybox::kBodyFont;
  mStyle.align = fui::TextAlign::Center;
  mStyle.color = fui::Color::Black;
  screen.target().text(toybox::inkCentred(mBtn, toybox::kUiCut), "RECORD", mStyle);

  const fui::Rect nBtn = resultNewRect(device);
  screen.target().fill(nBtn, black);
  fui::TextStyle nStyle = mStyle;
  nStyle.color = fui::Color::White;
  screen.target().text(toybox::inkCentred(nBtn, toybox::kUiCut), "NUOVA", nStyle);
}

}  // namespace sudoku_sticky_ui
