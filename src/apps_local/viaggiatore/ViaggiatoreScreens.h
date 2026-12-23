#pragma once
// Pixel-exact 480x800 1-bit renderer & hit-test geometry for VIAGGIATORE.
// Matches my_mod/specs/viaggio.md §3 and my_mod/prototypes/viaggio-refs/01..11.

#include <GfxRenderer.h>

#include <cstdio>

#include "../../fontIds.h"
#include "ViaggiatoreCore.h"

namespace viaggiatore_ui {

namespace vc = viaggiatore;

struct Rect {
  int16_t x = 0;
  int16_t y = 0;
  int16_t w = 0;
  int16_t h = 0;

  constexpr bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

enum class Overlay : uint8_t {
  None = 0,
  ResetS2 = 1,  // "Reset checklist" (3 options)
  ResetS1 = 2,  // "Reset variabili?" (POWER short on S1)
};

// Shared exact coordinates (480x800 full height, no 60px bottom gap)
// Screen 1
constexpr Rect kS1Header{0, 0, 480, 58};
constexpr Rect kS1Box1{12, 70, 456, 130};
constexpr Rect kS1DaysMinus{182, 81, 58, 46};
constexpr Rect kS1DaysVal{240, 81, 74, 46};
constexpr Rect kS1DaysPlus{314, 81, 58, 46};
constexpr Rect kS1TMinMinus{82, 145, 42, 44};
constexpr Rect kS1TMinVal{124, 145, 56, 44};
constexpr Rect kS1TMinPlus{180, 145, 42, 44};
constexpr Rect kS1TMaxMinus{312, 145, 42, 44};
constexpr Rect kS1TMaxVal{354, 145, 56, 44};
constexpr Rect kS1TMaxPlus{410, 145, 42, 44};

constexpr Rect kS1BoxPlace{12, 210, 456, 91};
constexpr Rect kS1PlaceBtn[3] = {
    {24, 240, 139, 49},
    {170, 240, 139, 49},
    {316, 240, 139, 49},
};

constexpr Rect kS1BoxTransport{12, 310, 456, 90};
constexpr Rect kS1TransBtn[4] = {
    {24, 340, 103, 48},
    {134, 340, 103, 48},
    {244, 340, 103, 48},
    {354, 340, 103, 48},
};

constexpr Rect kS1BoxOptions{12, 409, 456, 203};
constexpr Rect kS1OptWasher{24, 440, 212, 49};
constexpr Rect kS1OptAbroad{244, 440, 212, 49};
constexpr Rect kS1OptWorkEvent{24, 497, 212, 49};
constexpr Rect kS1OptWorkPc{244, 497, 212, 49};
constexpr Rect kS1OptBeach{24, 554, 212, 49};
constexpr Rect kS1OptSport{244, 554, 212, 49};

constexpr Rect kS1BoxWeather{12, 622, 456, 91};
constexpr Rect kS1WeatherBtn[3] = {
    {24, 652, 139, 49},
    {170, 652, 139, 49},
    {316, 652, 139, 49},
};

constexpr Rect kS1DoorBtn{12, 722, 456, 66};

// Screen 2
constexpr Rect kS2Header{0, 0, 480, 60};
constexpr Rect kS2BackBtn{12, 12, 82, 36};
constexpr Rect kS2Toolbar{0, 60, 480, 48};
constexpr Rect kS2OnlyMissingBtn{12, 67, 186, 34};
constexpr Rect kS2ResetBtn{384, 67, 84, 34};
constexpr Rect kS2AlertBar{0, 108, 480, 28};
constexpr Rect kS2PagerBar{0, 754, 480, 46};
constexpr Rect kS2PrevBtn{12, 761, 112, 34};
constexpr Rect kS2NextBtn{356, 761, 112, 34};

// Overlays (09, 10)
constexpr Rect kOvS2Card{28, 250, 424, 290};
constexpr Rect kOvS2BtnChecks{52, 348, 376, 48};
constexpr Rect kOvS2BtnAll{52, 408, 376, 48};
constexpr Rect kOvS2BtnCancel{52, 468, 376, 48};

constexpr Rect kOvS1Card{28, 272, 424, 256};
constexpr Rect kOvS1BtnConfirm{52, 394, 376, 48};
constexpr Rect kOvS1BtnCancel{52, 454, 376, 48};

inline int16_t listTopY(const vc::Vars& v) {
  return (v.transport == vc::Transport::AereoMano) ? static_cast<int16_t>(136 + vc::kListPadTop)
                                                   : static_cast<int16_t>(108 + vc::kListPadTop);
}

inline void drawThickRect(GfxRenderer& r, const Rect& rc, int thickness, bool black = true) {
  for (int i = 0; i < thickness; ++i) {
    r.drawRect(rc.x + i, rc.y + i, rc.w - i * 2, rc.h - i * 2, black);
  }
}

inline void drawRoundedBox(GfxRenderer& r, const Rect& rc, bool filled, int borderW = 2, int radius = 6) {
  if (filled) {
    r.fillRoundedRect(rc.x, rc.y, rc.w, rc.h, radius, Color::Black);
  } else {
    r.fillRoundedRect(rc.x, rc.y, rc.w, rc.h, radius, Color::White);
    drawThickRect(r, rc, borderW, true);
  }
}

inline void drawDashedHLine(GfxRenderer& r, int x, int y, int w, int dash = 4, int gap = 4, bool black = true) {
  for (int cx = x; cx < x + w; cx += dash + gap) {
    const int seg = (cx + dash > x + w) ? (x + w - cx) : dash;
    r.fillRect(cx, y, seg, 1, black);
  }
}

inline void drawDashedBox(GfxRenderer& r, const Rect& rc, int dash = 4, int gap = 3, bool black = true) {
  for (int cx = rc.x; cx < rc.x + rc.w; cx += dash + gap) {
    const int seg = (cx + dash > rc.x + rc.w) ? (rc.x + rc.w - cx) : dash;
    r.fillRect(cx, rc.y, seg, 2, black);
    r.fillRect(cx, rc.y + rc.h - 2, seg, 2, black);
  }
  for (int cy = rc.y; cy < rc.y + rc.h; cy += dash + gap) {
    const int seg = (cy + dash > rc.y + rc.h) ? (rc.y + rc.h - cy) : dash;
    r.fillRect(rc.x, cy, 2, seg, black);
    r.fillRect(rc.x + rc.w - 2, cy, 2, seg, black);
  }
}

inline void drawCenteredTextInRect(GfxRenderer& r, const Rect& rc, int fontId, const char* text, bool black,
                                   EpdFontFamily::Style style = EpdFontFamily::REGULAR) {
  const int tw = r.getTextWidth(fontId, text, style);
  const int lh = r.getLineHeight(fontId);
  r.drawText(fontId, rc.x + (rc.w - tw) / 2, rc.y + (rc.h - lh) / 2, text, black, style);
}

inline void drawMinusGlyph(GfxRenderer& r, int cx, int cy, int halfW = 7, bool black = true) {
  r.fillRect(cx - halfW, cy - 1, halfW * 2 + 1, 3, black);
}

inline void drawPlusGlyph(GfxRenderer& r, int cx, int cy, int half = 7, bool black = true) {
  r.fillRect(cx - half, cy - 1, half * 2 + 1, 3, black);
  r.fillRect(cx - 1, cy - half, 3, half * 2 + 1, black);
}

inline void drawCheckmark(GfxRenderer& r, int x, int y, int size, bool black = false) {
  // Crisp 2px thick checkmark inside [x, y, size, size]
  const int x0 = x + 5;
  const int y0 = y + size / 2;
  const int x1 = x + size * 42 / 100;
  const int y1 = y + size - 6;
  const int x2 = x + size - 5;
  const int y2 = y + 6;
  r.drawLine(x0, y0, x1, y1, black);
  r.drawLine(x0, y0 + 1, x1, y1 + 1, black);
  r.drawLine(x0 + 1, y0, x1 + 1, y1, black);
  r.drawLine(x1, y1, x2, y2, black);
  r.drawLine(x1, y1 + 1, x2, y2 + 1, black);
  r.drawLine(x1 + 1, y1, x2 + 1, y2, black);
}

inline void drawTriRight(GfxRenderer& r, int cx, int cy, int s = 5, bool black = true) {
  for (int i = 0; i <= s; ++i) {
    r.fillRect(cx - s / 2 + i, cy - (s - i), 1, (s - i) * 2 + 1, black);
  }
}

inline void drawTriLeft(GfxRenderer& r, int cx, int cy, int s = 5, bool black = true) {
  for (int i = 0; i <= s; ++i) {
    r.fillRect(cx + s / 2 - i, cy - (s - i), 1, (s - i) * 2 + 1, black);
  }
}

inline void drawTriDown(GfxRenderer& r, int cx, int cy, int s = 5, bool black = true) {
  for (int i = 0; i <= s; ++i) {
    r.fillRect(cx - (s - i), cy - s / 2 + i, (s - i) * 2 + 1, 1, black);
  }
}

inline void drawPill(GfxRenderer& r, const Rect& rc, const char* label, bool active, int fontId = UI_10_FONT_ID) {
  if (active) {
    r.fillRect(rc.x, rc.y, rc.w, rc.h, true);
  } else {
    r.fillRect(rc.x, rc.y, rc.w, rc.h, false);
    drawThickRect(r, rc, 2, true);
  }
  drawCenteredTextInRect(r, rc, fontId, label, !active, EpdFontFamily::BOLD);
}

inline void drawPillTwoLines(GfxRenderer& r, const Rect& rc, const char* l1, const char* l2, bool active) {
  if (active) {
    r.fillRect(rc.x, rc.y, rc.w, rc.h, true);
  } else {
    r.fillRect(rc.x, rc.y, rc.w, rc.h, false);
    drawThickRect(r, rc, 2, true);
  }
  const int lh = r.getLineHeight(UI_10_FONT_ID);
  const int totalH = lh * 2 - 4;
  const int y0 = rc.y + (rc.h - totalH) / 2;
  const int w1 = r.getTextWidth(UI_10_FONT_ID, l1, EpdFontFamily::BOLD);
  const int w2 = r.getTextWidth(UI_10_FONT_ID, l2, EpdFontFamily::BOLD);
  r.drawText(UI_10_FONT_ID, rc.x + (rc.w - w1) / 2, y0, l1, !active, EpdFontFamily::BOLD);
  r.drawText(UI_10_FONT_ID, rc.x + (rc.w - w2) / 2, y0 + lh - 4, l2, !active, EpdFontFamily::BOLD);
}

inline void drawSmallBadge(GfxRenderer& r, int x, int y, const char* text, bool solidBlack) {
  const int tw = r.getTextWidth(SMALL_FONT_ID, text, EpdFontFamily::BOLD);
  const int bh = 16;
  const int bw = tw + 10;
  if (solidBlack) {
    r.fillRect(x, y, bw, bh, true);
    r.drawText(SMALL_FONT_ID, x + 5, y + (bh - r.getLineHeight(SMALL_FONT_ID)) / 2, text, false, EpdFontFamily::BOLD);
  } else {
    r.fillRect(x, y, bw, bh, false);
    r.drawRect(x, y, bw, bh, true);
    r.drawText(SMALL_FONT_ID, x + 5, y + (bh - r.getLineHeight(SMALL_FONT_ID)) / 2, text, true, EpdFontFamily::BOLD);
  }
}

inline void drawSmallBadgeInvertedOnBlack(GfxRenderer& r, int x, int y, const char* text) {
  const int tw = r.getTextWidth(SMALL_FONT_ID, text, EpdFontFamily::BOLD);
  const int bh = 16;
  const int bw = tw + 10;
  r.drawRect(x, y, bw, bh, false);
  r.drawText(SMALL_FONT_ID, x + 5, y + (bh - r.getLineHeight(SMALL_FONT_ID)) / 2, text, false, EpdFontFamily::BOLD);
}

inline void drawResetIcon(GfxRenderer& r, int cx, int cy, bool black = true) {
  // Simple circular arrow icon (crisp 1-bit)
  r.drawRect(cx - 5, cy - 5, 10, 10, black);
  r.fillRect(cx - 1, cy - 6, 6, 4, false);
  r.fillRect(cx + 2, cy - 7, 3, 5, black);
  r.fillRect(cx + 1, cy - 4, 5, 2, black);
}

// =========================================================================
// Screen 1: Variabili (01_s1_default.png, 02_s1_reggio_aereo_mano.png)
// =========================================================================
inline void renderScreen1(GfxRenderer& r, const vc::State& s, const vc::ChecklistResult& cl) {
  r.clearScreen();

  // Header scuro (0,0,480,58)
  r.fillRect(kS1Header.x, kS1Header.y, kS1Header.w, kS1Header.h, true);
  const int hdrTitleH = r.getLineHeight(NOTOSANS_16_FONT_ID);
  r.drawText(NOTOSANS_16_FONT_ID, 14, (kS1Header.h - hdrTitleH) / 2, "VIAGGIATORE", false, EpdFontFamily::BOLD);

  const char* lavRight = s.vars.washer ? (s.vars.washerOverride ? "LAV: SI (MAN)" : "LAV: SI (AUTO)")
                                       : (s.vars.washerOverride ? "LAV: NO (MAN)" : "LAV: NO (AUTO)");
  const int w1 = r.getTextWidth(SMALL_FONT_ID, "AUTO-SAVE SD", EpdFontFamily::BOLD);
  const int w2 = r.getTextWidth(SMALL_FONT_ID, lavRight, EpdFontFamily::BOLD);
  r.drawText(SMALL_FONT_ID, 466 - w1, 13, "AUTO-SAVE SD", false, EpdFontFamily::BOLD);
  r.drawText(SMALL_FONT_ID, 466 - w2, 31, lavRight, false, EpdFontFamily::BOLD);

  // Box 1: Giorni + Temp (12,70,456,130) — NO Intimo badge
  drawThickRect(r, kS1Box1, 2, true);
  const int daysLblW = r.getTextWidth(UI_10_FONT_ID, "Giorni", EpdFontFamily::BOLD);
  const int daysLblH = r.getLineHeight(UI_10_FONT_ID);
  r.drawText(UI_10_FONT_ID, kS1DaysMinus.x - daysLblW - 14, kS1DaysMinus.y + (kS1DaysMinus.h - daysLblH) / 2, "Giorni",
             true, EpdFontFamily::BOLD);

  // Giorni stepper
  drawThickRect(r, kS1DaysMinus, 2, true);
  drawMinusGlyph(r, kS1DaysMinus.x + kS1DaysMinus.w / 2, kS1DaysMinus.y + kS1DaysMinus.h / 2);
  r.drawRect(kS1DaysVal.x, kS1DaysVal.y, kS1DaysVal.w, kS1DaysVal.h, true);
  r.drawRect(kS1DaysVal.x, kS1DaysVal.y + 1, kS1DaysVal.w, kS1DaysVal.h - 2, true);
  char daysBuf[8];
  std::snprintf(daysBuf, sizeof(daysBuf), "%d", s.vars.days);
  drawCenteredTextInRect(r, kS1DaysVal, NOTOSANS_16_FONT_ID, daysBuf, true, EpdFontFamily::BOLD);
  drawThickRect(r, kS1DaysPlus, 2, true);
  drawPlusGlyph(r, kS1DaysPlus.x + kS1DaysPlus.w / 2, kS1DaysPlus.y + kS1DaysPlus.h / 2);

  drawDashedHLine(r, 24, 136, 432, 2, 2, true);

  // T MIN / T MAX steppers
  r.drawText(SMALL_FONT_ID, 24, 159, "T MIN", true, EpdFontFamily::BOLD);
  drawThickRect(r, kS1TMinMinus, 2, true);
  drawMinusGlyph(r, kS1TMinMinus.x + kS1TMinMinus.w / 2, kS1TMinMinus.y + kS1TMinMinus.h / 2, 6);
  drawThickRect(r, kS1TMinVal, 2, true);
  char tBuf[12];
  std::snprintf(tBuf, sizeof(tBuf), "%d\xC2\xB0", s.vars.tMin);
  drawCenteredTextInRect(r, kS1TMinVal, NOTOSANS_12_FONT_ID, tBuf, true, EpdFontFamily::BOLD);
  drawThickRect(r, kS1TMinPlus, 2, true);
  drawPlusGlyph(r, kS1TMinPlus.x + kS1TMinPlus.w / 2, kS1TMinPlus.y + kS1TMinPlus.h / 2, 6);

  r.drawText(SMALL_FONT_ID, 250, 159, "T MAX", true, EpdFontFamily::BOLD);
  drawThickRect(r, kS1TMaxMinus, 2, true);
  drawMinusGlyph(r, kS1TMaxMinus.x + kS1TMaxMinus.w / 2, kS1TMaxMinus.y + kS1TMaxMinus.h / 2, 6);
  drawThickRect(r, kS1TMaxVal, 2, true);
  std::snprintf(tBuf, sizeof(tBuf), "%d\xC2\xB0", s.vars.tMax);
  drawCenteredTextInRect(r, kS1TMaxVal, NOTOSANS_12_FONT_ID, tBuf, true, EpdFontFamily::BOLD);
  drawThickRect(r, kS1TMaxPlus, 2, true);
  drawPlusGlyph(r, kS1TMaxPlus.x + kS1TMaxPlus.w / 2, kS1TMaxPlus.y + kS1TMaxPlus.h / 2, 6);

  // Box 2: LUOGO (no subtitle, no note)
  drawThickRect(r, kS1BoxPlace, 2, true);
  r.drawText(SMALL_FONT_ID, 24, 219, "LUOGO", true, EpdFontFamily::BOLD);
  drawPill(r, kS1PlaceBtn[0], "Verona", s.vars.place == vc::Place::Verona);
  drawPill(r, kS1PlaceBtn[1], "Reggio Cal.", s.vars.place == vc::Place::Reggio);
  drawPill(r, kS1PlaceBtn[2], "Altro", s.vars.place == vc::Place::Altro);

  // Box 3: MEZZO DI TRASPORTO
  drawThickRect(r, kS1BoxTransport, 2, true);
  r.drawText(SMALL_FONT_ID, 24, 319, "MEZZO DI TRASPORTO", true, EpdFontFamily::BOLD);
  if (s.vars.transport == vc::Transport::AereoMano) {
    const char* warn = "Liquidi <=100 ml - [Ingombro]";
    const int ww = r.getTextWidth(SMALL_FONT_ID, warn, EpdFontFamily::BOLD);
    r.drawText(SMALL_FONT_ID, 456 - ww, 319, warn, true, EpdFontFamily::BOLD);
  }
  drawPill(r, kS1TransBtn[0], "Auto", s.vars.transport == vc::Transport::Auto);
  drawPill(r, kS1TransBtn[1], "Treno", s.vars.transport == vc::Transport::Treno);
  drawPillTwoLines(r, kS1TransBtn[2], "Aereo", "mano", s.vars.transport == vc::Transport::AereoMano);
  drawPillTwoLines(r, kS1TransBtn[3], "Aereo", "stiva", s.vars.transport == vc::Transport::AereoStiva);

  // Box 4: OPZIONI VIAGGIO (2x3 symmetric grid, no subtitle, no summary box)
  drawThickRect(r, kS1BoxOptions, 2, true);
  r.drawText(SMALL_FONT_ID, 24, 419, "OPZIONI VIAGGIO", true, EpdFontFamily::BOLD);

  // Lavatrice pill with inline AUTO/MAN chip
  {
    const bool on = s.vars.washer;
    if (on) {
      r.fillRect(kS1OptWasher.x, kS1OptWasher.y, kS1OptWasher.w, kS1OptWasher.h, true);
    } else {
      r.fillRect(kS1OptWasher.x, kS1OptWasher.y, kS1OptWasher.w, kS1OptWasher.h, false);
      drawThickRect(r, kS1OptWasher, 2, true);
    }
    const char* lbl = on ? "Lavatrice: Si" : "Lavatrice: No";
    const char* tag = s.vars.washerOverride ? "MAN" : "AUTO";
    const int lw = r.getTextWidth(UI_10_FONT_ID, lbl, EpdFontFamily::BOLD);
    const int tw = r.getTextWidth(SMALL_FONT_ID, tag, EpdFontFamily::BOLD) + 10;
    const int startX = kS1OptWasher.x + (kS1OptWasher.w - (lw + 6 + tw)) / 2;
    const int lh = r.getLineHeight(UI_10_FONT_ID);
    r.drawText(UI_10_FONT_ID, startX, kS1OptWasher.y + (kS1OptWasher.h - lh) / 2, lbl, !on, EpdFontFamily::BOLD);
    if (on) {
      drawSmallBadgeInvertedOnBlack(r, startX + lw + 6, kS1OptWasher.y + (kS1OptWasher.h - 16) / 2, tag);
    } else {
      drawSmallBadge(r, startX + lw + 6, kS1OptWasher.y + (kS1OptWasher.h - 16) / 2, tag, false);
    }
  }
  drawPill(r, kS1OptAbroad, s.vars.abroad ? "Estero: Si" : "Estero: No", s.vars.abroad);
  drawPill(r, kS1OptWorkEvent, s.vars.workEvent ? "Evento lavoro: Si" : "Evento lavoro: No", s.vars.workEvent);
  drawPill(r, kS1OptWorkPc, s.vars.workPc ? "Lavoro al PC: Si" : "Lavoro al PC: No", s.vars.workPc);
  drawPill(r, kS1OptBeach, s.vars.beach ? "Mare / Piscina: Si" : "Mare / Piscina: No", s.vars.beach);
  drawPill(r, kS1OptSport, s.vars.sport ? "Sport: Si" : "Sport: No", s.vars.sport);

  // Box 5: METEO PREVISTO
  drawThickRect(r, kS1BoxWeather, 2, true);
  r.drawText(SMALL_FONT_ID, 24, 631, "METEO PREVISTO", true, EpdFontFamily::BOLD);
  const char* multi = "scelta multipla";
  const int mw = r.getTextWidth(SMALL_FONT_ID, multi, EpdFontFamily::REGULAR);
  r.drawText(SMALL_FONT_ID, 456 - mw, 631, multi, true, EpdFontFamily::REGULAR);
  drawPill(r, kS1WeatherBtn[0], "Sole", s.vars.weather.sun);
  drawPill(r, kS1WeatherBtn[1], "Pioggia", s.vars.weather.rain);
  drawPill(r, kS1WeatherBtn[2], "Vento/Freddo", s.vars.weather.windCold);

  // Door button (12,722,456,66)
  r.fillRect(kS1DoorBtn.x, kS1DoorBtn.y, kS1DoorBtn.w, kS1DoorBtn.h, true);
  char doorBuf[64];
  if (cl.totalDone > 0) {
    std::snprintf(doorBuf, sizeof(doorBuf), "Apri Checklist (%d voci) >", cl.includedCount);
    const int mainW = r.getTextWidth(NOTOSANS_14_FONT_ID, doorBuf, EpdFontFamily::BOLD);
    char subBuf[32];
    std::snprintf(subBuf, sizeof(subBuf), "%d da fare", cl.totalMissing);
    const int subW = r.getTextWidth(SMALL_FONT_ID, subBuf, EpdFontFamily::REGULAR);
    r.drawText(NOTOSANS_14_FONT_ID, kS1DoorBtn.x + (kS1DoorBtn.w - mainW) / 2, kS1DoorBtn.y + 12, doorBuf, false,
               EpdFontFamily::BOLD);
    r.drawText(SMALL_FONT_ID, kS1DoorBtn.x + (kS1DoorBtn.w - subW) / 2, kS1DoorBtn.y + 39, subBuf, false,
               EpdFontFamily::REGULAR);
  } else {
    std::snprintf(doorBuf, sizeof(doorBuf), "Apri Checklist (%d voci) >", cl.includedCount);
    drawCenteredTextInRect(r, kS1DoorBtn, NOTOSANS_14_FONT_ID, doorBuf, false, EpdFontFamily::BOLD);
  }
}

// =========================================================================
// Screen 2: Checklist (03..08 in viaggio-refs/)
// =========================================================================
inline void drawCheckbox(GfxRenderer& r, int x, int y, bool checked) {
  const Rect box{static_cast<int16_t>(x), static_cast<int16_t>(y), 24, 24};
  if (checked) {
    r.fillRect(box.x, box.y, box.w, box.h, true);
    drawCheckmark(r, box.x, box.y, 24, false);
  } else {
    r.fillRect(box.x, box.y, box.w, box.h, false);
    drawThickRect(r, box, 2, true);
  }
}

inline void drawStrikethroughText(GfxRenderer& r, int fontId, int x, int y, const char* text, bool strike,
                                   EpdFontFamily::Style style = EpdFontFamily::BOLD) {
  r.drawText(fontId, x, y, text, true, style);
  if (strike) {
    const int tw = r.getTextWidth(fontId, text, style);
    const int lh = r.getLineHeight(fontId);
    r.fillRect(x, y + lh / 2, tw, 2, true);
  }
}

inline void renderScreen2(GfxRenderer& r, const vc::State& s, const vc::ChecklistResult& cl,
                          const vc::LayoutPlan& plan, int page) {
  r.clearScreen();

  // Header scuro (0,0,480,60)
  r.fillRect(kS2Header.x, kS2Header.y, kS2Header.w, kS2Header.h, true);
  // "< Vars" button (12,12,82,36)
  r.drawRect(kS2BackBtn.x, kS2BackBtn.y, kS2BackBtn.w, kS2BackBtn.h, false);
  r.drawRect(kS2BackBtn.x + 1, kS2BackBtn.y + 1, kS2BackBtn.w - 2, kS2BackBtn.h - 2, false);
  drawTriLeft(r, kS2BackBtn.x + 14, kS2BackBtn.y + kS2BackBtn.h / 2, 4, false);
  r.drawText(UI_10_FONT_ID, kS2BackBtn.x + 24,
             kS2BackBtn.y + (kS2BackBtn.h - r.getLineHeight(UI_10_FONT_ID)) / 2, "Vars", false,
             EpdFontFamily::BOLD);

  // Progress readout + bar
  char countBuf[40];
  std::snprintf(countBuf, sizeof(countBuf), "%d / %d spuntate", cl.totalDone, cl.includedCount);
  r.drawText(UI_10_FONT_ID, 108, 12, countBuf, false, EpdFontFamily::BOLD);

  const int pct = cl.includedCount > 0 ? (cl.totalDone * 100) / cl.includedCount : 0;
  char pctBuf[12];
  std::snprintf(pctBuf, sizeof(pctBuf), "%d%%", pct);
  const int pw = r.getTextWidth(SMALL_FONT_ID, pctBuf, EpdFontFamily::BOLD);
  r.drawText(SMALL_FONT_ID, 468 - pw, 16, pctBuf, false, EpdFontFamily::BOLD);

  const Rect bar{108, 39, 360, 8};
  r.drawRect(bar.x, bar.y, bar.w, bar.h, false);
  const int fillW = cl.includedCount > 0 ? (bar.w - 4) * cl.totalDone / cl.includedCount : 0;
  if (fillW > 0) r.fillRect(bar.x + 2, bar.y + 2, fillW, bar.h - 4, false);

  // Toolbar (0,60,480,48)
  r.fillRect(0, 106, 480, 2, true);
  // Solo mancanti (M)
  if (s.onlyMissing) {
    r.fillRect(kS2OnlyMissingBtn.x, kS2OnlyMissingBtn.y, kS2OnlyMissingBtn.w, kS2OnlyMissingBtn.h, true);
  } else {
    drawThickRect(r, kS2OnlyMissingBtn, 2, true);
  }
  // Radio indicator
  const int rx = kS2OnlyMissingBtn.x + 14;
  const int ry = kS2OnlyMissingBtn.y + kS2OnlyMissingBtn.h / 2;
  r.drawRect(rx - 5, ry - 5, 10, 10, !s.onlyMissing);
  if (s.onlyMissing) r.fillRect(rx - 2, ry - 2, 4, 4, false);
  char filterBuf[32];
  std::snprintf(filterBuf, sizeof(filterBuf), "Solo mancanti (%d)", cl.totalMissing);
  r.drawText(SMALL_FONT_ID, rx + 11,
             kS2OnlyMissingBtn.y + (kS2OnlyMissingBtn.h - r.getLineHeight(SMALL_FONT_ID)) / 2, filterBuf,
             !s.onlyMissing, EpdFontFamily::BOLD);

  // Reset button
  drawThickRect(r, kS2ResetBtn, 2, true);
  drawResetIcon(r, kS2ResetBtn.x + 16, kS2ResetBtn.y + kS2ResetBtn.h / 2, true);
  r.drawText(SMALL_FONT_ID, kS2ResetBtn.x + 28,
             kS2ResetBtn.y + (kS2ResetBtn.h - r.getLineHeight(SMALL_FONT_ID)) / 2, "Reset", true, EpdFontFamily::BOLD);

  // Conditional Aereo mano strip (0,108,480,28)
  if (s.vars.transport == vc::Transport::AereoMano) {
    r.fillRect(0, 134, 480, 2, true);
    const char* leftTxt = "Aereo mano: liquidi <= 100 ml in Beauty";
    const char* rightTxt = "Controlla [INGOMBRO]";
    const int ly = kS2AlertBar.y + (kS2AlertBar.h - r.getLineHeight(SMALL_FONT_ID)) / 2;
    r.drawText(SMALL_FONT_ID, 12, ly, leftTxt, true, EpdFontFamily::BOLD);
    const int rw = r.getTextWidth(SMALL_FONT_ID, rightTxt, EpdFontFamily::BOLD);
    r.drawText(SMALL_FONT_ID, 468 - rw, ly, rightTxt, true, EpdFontFamily::BOLD);
  }

  // Paginated list rows
  const int safePage = (page < 0) ? 0 : (page >= plan.pageCount ? plan.pageCount - 1 : page);
  const vc::PageSlice slice = plan.pages[safePage];
  int16_t curY = listTopY(s.vars);

  for (int i = 0; i < slice.count; ++i) {
    const vc::PageRow& row = plan.rows[slice.start + i];
    switch (row.kind) {
      case vc::RowKind::CatHeader: {
        const char* title = vc::categoryLabel(static_cast<vc::Category>(row.index));
        r.drawText(SMALL_FONT_ID, vc::kListPadX, curY + 5, title, true, EpdFontFamily::BOLD);
        char cBuf[8];
        std::snprintf(cBuf, sizeof(cBuf), "%d", row.count);
        const int cw = r.getTextWidth(SMALL_FONT_ID, cBuf, EpdFontFamily::BOLD);
        r.drawText(SMALL_FONT_ID, 468 - cw, curY + 5, cBuf, true, EpdFontFamily::BOLD);
        r.fillRect(vc::kListPadX, curY + row.height - 2, vc::kListAreaW, 2, true);
        break;
      }
      case vc::RowKind::ItemRow:
      case vc::RowKind::BeautyChildRow: {
        const auto& it = cl.included[row.index];
        const int indent = (row.kind == vc::RowKind::BeautyChildRow) ? 20 : 0;
        const int x = vc::kListPadX + indent;
        drawCheckbox(r, x, curY + 10, it.checked);
        const int textX = x + 34;
        const int textY = curY + (row.height - r.getLineHeight(UI_10_FONT_ID)) / 2;
        drawStrikethroughText(r, UI_10_FONT_ID, textX, textY, it.label, it.checked, EpdFontFamily::BOLD);

        // Optional inline badges ([INGOMBRO], [EXTRA])
        int bx = textX + r.getTextWidth(UI_10_FONT_ID, it.label, EpdFontFamily::BOLD) + 8;
        if (it.bulky && bx < 395) {
          drawSmallBadge(r, bx, curY + 14, "INGOMBRO", true);
          bx += r.getTextWidth(SMALL_FONT_ID, "INGOMBRO", EpdFontFamily::BOLD) + 14;
        }
        if (it.extra && bx < 395) {
          drawSmallBadge(r, bx, curY + 14, "EXTRA", false);
        }

        // Right quantity ("xN" or "MAN.")
        char qBuf[12];
        if (it.qty < 0) {
          std::snprintf(qBuf, sizeof(qBuf), "MAN.");
          const int qw = r.getTextWidth(SMALL_FONT_ID, qBuf, EpdFontFamily::BOLD);
          r.drawText(SMALL_FONT_ID, 468 - qw, curY + (row.height - r.getLineHeight(SMALL_FONT_ID)) / 2, qBuf, true,
                     EpdFontFamily::BOLD);
        } else {
          std::snprintf(qBuf, sizeof(qBuf), "x%d", it.qty);
          const int qw = r.getTextWidth(NOTOSANS_12_FONT_ID, qBuf, EpdFontFamily::BOLD);
          r.drawText(NOTOSANS_12_FONT_ID, 468 - qw, curY + (row.height - r.getLineHeight(NOTOSANS_12_FONT_ID)) / 2, qBuf,
                     true, EpdFontFamily::BOLD);
        }
        drawDashedHLine(r, x, curY + row.height - 1, 468 - x, 2, 2, true);
        break;
      }
      case vc::RowKind::BeautyToggle: {
        const Rect br{vc::kListPadX, static_cast<int16_t>(curY + 2), vc::kListAreaW,
                      static_cast<int16_t>(row.height - 4)};
        drawThickRect(r, br, 2, true);
        if (s.beautyExpanded) {
          drawTriDown(r, br.x + 18, br.y + br.h / 2, 5, true);
        } else {
          drawTriRight(r, br.x + 18, br.y + br.h / 2, 5, true);
        }
        r.drawText(UI_10_FONT_ID, br.x + 32, br.y + (br.h - r.getLineHeight(UI_10_FONT_ID)) / 2,
                   "Beauty & Salute", true, EpdFontFamily::BOLD);
        char bBuf[20];
        std::snprintf(bBuf, sizeof(bBuf), "(%d/%d)", row.count, row.total);
        const int bw = r.getTextWidth(UI_10_FONT_ID, bBuf, EpdFontFamily::BOLD);
        r.drawText(UI_10_FONT_ID, br.x + br.w - 12 - bw,
                   br.y + (br.h - r.getLineHeight(UI_10_FONT_ID)) / 2, bBuf, true, EpdFontFamily::BOLD);
        break;
      }
      case vc::RowKind::ExitHeader: {
        const Rect hr{vc::kListPadX, static_cast<int16_t>(curY + 2), vc::kListAreaW,
                      static_cast<int16_t>(row.height - 4)};
        r.fillRect(hr.x, hr.y + hr.h - 2, hr.w, 2, true);
        char eBuf[48];
        if (row.continuation) {
          std::snprintf(eBuf, sizeof(eBuf), "PRIMA DI USCIRE DI CASA (CONTINUA)");
        } else {
          std::snprintf(eBuf, sizeof(eBuf), "PRIMA DI USCIRE DI CASA (%d/%d)", row.count, row.total);
        }
        r.drawText(SMALL_FONT_ID, hr.x, hr.y + (hr.h - r.getLineHeight(SMALL_FONT_ID)) / 2, eBuf, true,
                   EpdFontFamily::BOLD);
        const char* tag = "CHECK";
        const int tw = r.getTextWidth(SMALL_FONT_ID, tag, EpdFontFamily::BOLD);
        r.drawText(SMALL_FONT_ID, hr.x + hr.w - tw, hr.y + (hr.h - r.getLineHeight(SMALL_FONT_ID)) / 2, tag, true,
                   EpdFontFamily::BOLD);
        break;
      }
      case vc::RowKind::ExitRow: {
        const bool done = (s.exitChecked & (1U << row.index)) != 0;
        drawCheckbox(r, vc::kListPadX, curY + 10, done);
        const int textY = curY + (row.height - r.getLineHeight(UI_10_FONT_ID)) / 2;
        drawStrikethroughText(r, UI_10_FONT_ID, vc::kListPadX + 34, textY,
                              vc::kDefaultExitItems[row.index].label, done, EpdFontFamily::BOLD);
        drawDashedHLine(r, vc::kListPadX, curY + row.height - 1, vc::kListAreaW, 2, 2, true);
        break;
      }
      case vc::RowKind::ExcludedHeader: {
        char exBuf[56];
        if (row.continuation) {
          std::snprintf(exBuf, sizeof(exBuf), "ESCLUSI DALLA FORMULA (CONTINUA) - TAP = EXTRA");
        } else {
          std::snprintf(exBuf, sizeof(exBuf), "ESCLUSI DALLA FORMULA (%d) - TAP = EXTRA", row.count);
        }
        r.drawText(SMALL_FONT_ID, vc::kListPadX, curY + 8, exBuf, true, EpdFontFamily::BOLD);
        drawDashedHLine(r, vc::kListPadX, curY + row.height - 2, vc::kListAreaW, 5, 4, true);
        break;
      }
      case vc::RowKind::ExcludedRow: {
        // STRICTLY SINGLE LINE (no reason subtitle under item name)
        const auto& it = cl.excluded[row.index];
        const Rect plusBox{vc::kListPadX, static_cast<int16_t>(curY + 9), 24, 24};
        drawDashedBox(r, plusBox, 4, 3, true);
        drawPlusGlyph(r, plusBox.x + 12, plusBox.y + 12, 5, true);

        const int textX = vc::kListPadX + 34;
        const int textY = curY + (row.height - r.getLineHeight(UI_10_FONT_ID)) / 2;
        r.drawText(UI_10_FONT_ID, textX, textY, it.label, true, EpdFontFamily::REGULAR);
        if (it.manualRemoved) {
          const int bx = textX + r.getTextWidth(UI_10_FONT_ID, it.label, EpdFontFamily::REGULAR) + 8;
          if (bx < 395) {
            drawSmallBadge(r, bx, curY + 13, "RIMOSSO", false);
          }
        }
        drawDashedHLine(r, vc::kListPadX, curY + row.height - 1, vc::kListAreaW, 2, 2, true);
        break;
      }
    }
    curY += row.height;
  }

  // Bottom pagination bar (0,754,480,46)
  r.fillRect(0, kS2PagerBar.y, 480, 2, true);
  const bool hasPrev = safePage > 0;
  const bool hasNext = safePage + 1 < plan.pageCount;

  drawThickRect(r, kS2PrevBtn, hasPrev ? 2 : 1, true);
  drawTriLeft(r, kS2PrevBtn.x + 22, kS2PrevBtn.y + kS2PrevBtn.h / 2, 4, true);
  r.drawText(UI_10_FONT_ID, kS2PrevBtn.x + 36,
             kS2PrevBtn.y + (kS2PrevBtn.h - r.getLineHeight(UI_10_FONT_ID)) / 2, "Prec.", true,
             hasPrev ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);

  char pgBuf[16];
  std::snprintf(pgBuf, sizeof(pgBuf), "%d / %d", safePage + 1, plan.pageCount);
  drawCenteredTextInRect(r, Rect{140, kS2PagerBar.y, 200, kS2PagerBar.h}, UI_10_FONT_ID, pgBuf, true,
                         EpdFontFamily::BOLD);

  drawThickRect(r, kS2NextBtn, hasNext ? 2 : 1, true);
  r.drawText(UI_10_FONT_ID, kS2NextBtn.x + 20,
             kS2NextBtn.y + (kS2NextBtn.h - r.getLineHeight(UI_10_FONT_ID)) / 2, "Succ.", true,
             hasNext ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);
  drawTriRight(r, kS2NextBtn.x + kS2NextBtn.w - 22, kS2NextBtn.y + kS2NextBtn.h / 2, 4, true);
}

// =========================================================================
// Overlays (09_overlay_reset_s2.png, 10_overlay_reset_s1.png)
// =========================================================================
inline void renderOverlayResetS2(GfxRenderer& r) {
  r.fillRect(kOvS2Card.x, kOvS2Card.y, kOvS2Card.w, kOvS2Card.h, false);
  drawThickRect(r, kOvS2Card, 3, true);
  drawCenteredTextInRect(r, Rect{kOvS2Card.x, kOvS2Card.y + 18, kOvS2Card.w, 30}, NOTOSANS_18_FONT_ID,
                         "Reset checklist", true, EpdFontFamily::BOLD);
  drawCenteredTextInRect(r, Rect{kOvS2Card.x, kOvS2Card.y + 56, kOvS2Card.w, 24}, SMALL_FONT_ID,
                         "Scegli cosa azzerare per il prossimo viaggio:", true, EpdFontFamily::REGULAR);
  drawPill(r, kOvS2BtnChecks, "Solo spunte (mantieni variabili)", true);
  drawPill(r, kOvS2BtnAll, "Nuovo viaggio (azzera tutto)", false);
  drawPill(r, kOvS2BtnCancel, "Annulla", false);
}

inline void renderOverlayResetS1(GfxRenderer& r) {
  r.fillRect(kOvS1Card.x, kOvS1Card.y, kOvS1Card.w, kOvS1Card.h, false);
  drawThickRect(r, kOvS1Card, 3, true);
  drawCenteredTextInRect(r, Rect{kOvS1Card.x, kOvS1Card.y + 20, kOvS1Card.w, 30}, NOTOSANS_18_FONT_ID,
                         "Reset variabili?", true, EpdFontFamily::BOLD);
  drawCenteredTextInRect(r, Rect{kOvS1Card.x + 16, kOvS1Card.y + 62, kOvS1Card.w - 32, 22}, SMALL_FONT_ID,
                         "Azzera giorni, temperature, luogo, mezzo,", true, EpdFontFamily::REGULAR);
  drawCenteredTextInRect(r, Rect{kOvS1Card.x + 16, kOvS1Card.y + 82, kOvS1Card.w - 32, 22}, SMALL_FONT_ID,
                         "opzioni e override manuali ai valori predefiniti.", true, EpdFontFamily::REGULAR);
  drawPill(r, kOvS1BtnConfirm, "Conferma reset variabili", true);
  drawPill(r, kOvS1BtnCancel, "Annulla", false);
}

// Hit-test helper for Screen 2 paginated list rows
inline int hitTestS2Row(const vc::Vars& v, const vc::LayoutPlan& plan, int page, int px, int py) {
  if (px < vc::kListPadX || px >= vc::kListPadX + vc::kListAreaW) return -1;
  const int safePage = (page < 0) ? 0 : (page >= plan.pageCount ? plan.pageCount - 1 : page);
  const vc::PageSlice slice = plan.pages[safePage];
  int16_t curY = listTopY(v);
  for (int i = 0; i < slice.count; ++i) {
    const vc::PageRow& row = plan.rows[slice.start + i];
    if (py >= curY && py < curY + row.height) {
      return slice.start + i;
    }
    curY += row.height;
  }
  return -1;
}

}  // namespace viaggiatore_ui
