#pragma once
// Pixel-exact 480x800 1-bit renderer & hit-test geometry for IL CANTATORE.
// Matches my_mod/specs/chitarra.md (§3) and my_mod/prototypes/chitarra-refs/01..09.

#include <GfxRenderer.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "../../fontIds.h"
#include "../ui/ToyboxFonts.h"
#include "ChitarraCore.h"

namespace chitarra_ui {

namespace cc = chitarra;

struct Rect {
  int16_t x = 0;
  int16_t y = 0;
  int16_t w = 0;
  int16_t h = 0;

  constexpr bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

enum class Screen : uint8_t { Home = 0, Song = 1, Settings = 2, Sync = 3 };

// =========================================================================
// Geometry constants (Opzione B · Full 800 px)
// =========================================================================
// HOME
constexpr Rect kHomeHeader{0, 0, 480, 76};
constexpr Rect kHomeGuitarIcon{412, 14, 52, 48};
constexpr Rect kHomePrevBtn{154, 682, 44, 32};
constexpr Rect kHomeNextBtn{282, 682, 44, 32};
constexpr Rect kHomeSyncBtn{14, 730, 452, 58};  // 12px from bottom edge

// SONG
constexpr Rect kRightInstBtn{402, 8, 74, 42};     // GUI / UKE
constexpr Rect kRightUpBtn{402, 56, 74, 24};      // ▲ (only when 7+ chords)
constexpr Rect kRightDownBtn{402, 712, 74, 24};   // ▼ (only when 7+ chords)
constexpr Rect kRightGearBtn{402, 742, 74, 46};   // ⚙ (12px from bottom)

// SETTINGS
constexpr Rect kSetSizeMinus{312, 86, 46, 44};
constexpr Rect kSetSizeVal{358, 86, 62, 44};
constexpr Rect kSetSizePlus{420, 86, 46, 44};
constexpr Rect kSetFontBtn[4] = {
    {14, 162, 106, 52},
    {129, 162, 106, 52},
    {244, 162, 106, 52},
    {359, 162, 107, 52},
};
// Exact 376px usable width: 400px box - 2*2px border - 2*10px pad = 376px!
constexpr Rect kSetPreviewBox{40, 244, 400, 164};
constexpr Rect kSetKeyMinus{312, 426, 46, 44};
constexpr Rect kSetKeyVal{358, 426, 62, 44};
constexpr Rect kSetKeyPlus{420, 426, 46, 44};
constexpr Rect kSetChordPreviewBox{40, 522, 400, 174};
constexpr Rect kSetDoneBtn{14, 728, 452, 58};  // 14px from bottom

// SYNC overlay
constexpr Rect kSyncCloseBtn{28, 520, 424, 58};

// Map (FontChoice, size 9..18) to firmware font IDs verified for Italian accents
inline int fontIdFor(cc::FontChoice choice, int size) {
  switch (choice) {
    case cc::FontChoice::Serif:
      return (size <= 11) ? toybox::kReadingSmallFontId : toybox::kReadingFontId;
    case cc::FontChoice::Sans:
      if (size <= 12) return UI_10_FONT_ID;
      if (size <= 15) return NOTOSANS_12_FONT_ID;
      return NOTOSANS_14_FONT_ID;
    case cc::FontChoice::Thin:
      return (size <= 13) ? toybox::kSerifSmallFontId : toybox::kSerifTileFontId;
    case cc::FontChoice::Simple:
      if (size <= 11) return SMALL_FONT_ID;
      if (size <= 15) return UI_10_FONT_ID;
      return UI_12_FONT_ID;
  }
  return UI_10_FONT_ID;
}

inline int lineHeightFor(const GfxRenderer& r, int fontId, int size, bool tight = false) {
  const int base = r.getLineHeight(fontId);
  if (tight) return std::max(base, base + (size >= 16 ? 2 : 0));
  return base + (size >= 15 ? 4 : 2);
}

inline void drawThickRect(const GfxRenderer& r, const Rect& rc, int t, bool black = true) {
  for (int i = 0; i < t; ++i) {
    r.drawRect(rc.x + i, rc.y + i, rc.w - i * 2, rc.h - i * 2, black);
  }
}

inline void drawDashedHLine(const GfxRenderer& r, int x, int y, int w, int h = 1, int dash = 5, int gap = 4) {
  for (int cx = x; cx < x + w; cx += dash + gap) {
    const int seg = (cx + dash > x + w) ? (x + w - cx) : dash;
    r.fillRect(cx, y, seg, h, true);
  }
}

inline void drawDashedBox(const GfxRenderer& r, const Rect& rc, int dash = 5, int gap = 4) {
  drawDashedHLine(r, rc.x, rc.y, rc.w, 2, dash, gap);
  drawDashedHLine(r, rc.x, rc.y + rc.h - 2, rc.w, 2, dash, gap);
  for (int cy = rc.y; cy < rc.y + rc.h; cy += dash + gap) {
    const int seg = (cy + dash > rc.y + rc.h) ? (rc.y + rc.h - cy) : dash;
    r.fillRect(rc.x, cy, 2, seg, true);
    r.fillRect(rc.x + rc.w - 2, cy, 2, seg, true);
  }
}

inline void drawCenteredText(const GfxRenderer& r, const Rect& rc, int fontId, const char* txt, bool black,
                             EpdFontFamily::Style style = EpdFontFamily::REGULAR) {
  const int tw = r.getTextWidth(fontId, txt, style);
  const int lh = r.getLineHeight(fontId);
  r.drawText(fontId, rc.x + (rc.w - tw) / 2, rc.y + (rc.h - lh) / 2, txt, black, style);
}

inline void drawTriUp(const GfxRenderer& r, int cx, int cy, int s = 5, bool black = true) {
  for (int i = 0; i <= s; ++i) r.fillRect(cx - i, cy - s / 2 + i, i * 2 + 1, 1, black);
}

inline void drawTriDown(const GfxRenderer& r, int cx, int cy, int s = 5, bool black = true) {
  for (int i = 0; i <= s; ++i) r.fillRect(cx - (s - i), cy - s / 2 + i, (s - i) * 2 + 1, 1, black);
}

inline void drawTriLeft(const GfxRenderer& r, int cx, int cy, int s = 5, bool black = true) {
  for (int i = 0; i <= s; ++i) r.fillRect(cx + s / 2 - i, cy - (s - i), 1, (s - i) * 2 + 1, black);
}

inline void drawTriRight(const GfxRenderer& r, int cx, int cy, int s = 5, bool black = true) {
  for (int i = 0; i <= s; ++i) r.fillRect(cx - s / 2 + i, cy - (s - i), 1, (s - i) * 2 + 1, black);
}

inline void fillCircle(const GfxRenderer& r, int cx, int cy, int rad, Color color) {
  r.fillRoundedRect(cx - rad, cy - rad, rad * 2 + 1, rad * 2 + 1, rad, color);
}

inline void drawGuitarIcon(const GfxRenderer& r, const Rect& rc) {
  r.drawRect(rc.x, rc.y, rc.w, rc.h, false);
  r.drawRect(rc.x + 1, rc.y + 1, rc.w - 2, rc.h - 2, false);
  const int cx = rc.x + rc.w / 2;
  const int cy = rc.y + rc.h / 2;
  // Simple tilted guitar silhouette in white
  fillCircle(r, cx - 7, cy + 7, 8, Color::White);
  fillCircle(r, cx - 7, cy + 7, 3, Color::Black);
  fillCircle(r, cx, cy, 5, Color::White);
  r.drawLine(cx + 2, cy - 2, cx + 14, cy - 14, false);
  r.drawLine(cx + 3, cy - 1, cx + 15, cy - 13, false);
  r.fillRect(cx + 12, cy - 16, 5, 5, false);
}

inline void drawGearIcon(const GfxRenderer& r, int cx, int cy) {
  fillCircle(r, cx, cy, 10, Color::Black);
  fillCircle(r, cx, cy, 5, Color::White);
  // 8 teeth
  r.fillRect(cx - 2, cy - 13, 4, 4, true);
  r.fillRect(cx - 2, cy + 9, 4, 4, true);
  r.fillRect(cx - 13, cy - 2, 4, 4, true);
  r.fillRect(cx + 9, cy - 2, 4, 4, true);
  r.fillRect(cx - 10, cy - 10, 4, 4, true);
  r.fillRect(cx + 6, cy - 10, 4, 4, true);
  r.fillRect(cx - 10, cy + 6, 4, 4, true);
  r.fillRect(cx + 6, cy + 6, 4, 4, true);
}

inline void drawSyncArrows(const GfxRenderer& r, int cx, int cy) {
  r.drawRect(cx - 7, cy - 7, 14, 14, true);
  r.fillRect(cx - 1, cy - 8, 7, 4, false);
  r.fillRect(cx + 4, cy - 9, 3, 6, true);
  r.fillRect(cx + 2, cy - 5, 6, 2, true);
}

// Crisp thick 1-bit X and O markers (≥1.4px stroke for SSD2677 without frontlight)
inline void drawThickX(const GfxRenderer& r, int cx, int cy, int half = 3) {
  r.drawLine(cx - half, cy - half, cx + half, cy + half, true);
  r.drawLine(cx - half + 1, cy - half, cx + half, cy + half - 1, true);
  r.drawLine(cx - half, cy - half + 1, cx + half - 1, cy + half, true);
  r.drawLine(cx + half, cy - half, cx - half, cy + half, true);
  r.drawLine(cx + half - 1, cy - half, cx - half, cy + half - 1, true);
  r.drawLine(cx + half, cy - half + 1, cx - half + 1, cy + half, true);
}

inline void drawThickO(const GfxRenderer& r, int cx, int cy, int rad = 3) {
  r.drawRect(cx - rad, cy - rad, rad * 2 + 1, rad * 2 + 1, true);
  r.fillRect(cx - rad + 2, cy - rad + 2, rad * 2 - 3, rad * 2 - 3, false);
}

// =========================================================================
// Vector Chord Diagram (74x76 px, NO dots underneath, inline fret label!)
// =========================================================================
inline void drawChordDiagram(const GfxRenderer& r, const Rect& box, const char* label, const cc::ParsedChord& pc,
                             cc::Instrument inst, int semitones, int variant) {
  const int strings = (inst == cc::Instrument::Guitar) ? 6 : 4;
  uint8_t baseFret = 1;
  int8_t frets[6]{};
  uint8_t barre = 0;

  if (inst == cc::Instrument::Guitar) {
    const auto gv = cc::guitarVoicingFor(pc, semitones, variant);
    baseFret = gv.baseFret;
    for (int i = 0; i < 6; ++i) frets[i] = gv.frets[i];
    barre = gv.barre;
  } else {
    const auto uv = cc::ukeVoicingFor(pc, semitones, variant);
    baseFret = uv.baseFret;
    for (int i = 0; i < 4; ++i) frets[i] = uv.frets[i];
    barre = uv.barre;
  }

  // Name + inline high fret indicator (e.g. "Bm 2f") — saves 19px on left!
  char title[24]{};
  if (baseFret > 1) {
    std::snprintf(title, sizeof(title), "%s %df", label, static_cast<int>(baseFret));
  } else {
    std::snprintf(title, sizeof(title), "%s", label);
  }
  const int tw = r.getTextWidth(SMALL_FONT_ID, title, EpdFontFamily::BOLD);
  r.drawText(SMALL_FONT_ID, box.x + (box.w - tw) / 2, box.y + 1, title, true, EpdFontFamily::BOLD);

  // Fretboard centered inside 74px box
  const int gridW = (inst == cc::Instrument::Guitar) ? 56 : 44;
  const int gridH = 44;
  const int gx = box.x + (box.w - gridW) / 2;
  const int gy = box.y + 27;
  const int numFrets = 4;

  // Nut (thick if baseFret == 1)
  r.fillRect(gx, gy, gridW + 1, (baseFret == 1) ? 3 : 1, true);
  // Horizontal fret lines
  for (int f = 1; f <= numFrets; ++f) {
    r.fillRect(gx, gy + (f * gridH) / numFrets, gridW + 1, 1, true);
  }
  // Vertical strings
  for (int s = 0; s < strings; ++s) {
    const int sx = gx + (s * gridW) / (strings - 1);
    r.fillRect(sx, gy, 1, gridH + 1, true);
  }

  // Barre bar if present
  if (barre != 0) {
    const int bFret = (barre >> 4) & 0x0F;
    const int bStart = barre & 0x0F;
    if (bFret >= 1 && bFret <= numFrets && bStart < strings) {
      const int bx = gx + (bStart * gridW) / (strings - 1);
      const int by = gy + ((bFret - 1) * gridH) / numFrets + (gridH / numFrets) / 2 - 2;
      r.fillRect(bx - 2, by, (gx + gridW) - bx + 4, 5, true);
    }
  }

  // X / O markers + finger dots
  const int dotR = (inst == cc::Instrument::Guitar) ? 3 : 4;
  for (int s = 0; s < strings; ++s) {
    const int sx = gx + (s * gridW) / (strings - 1);
    const int8_t fv = frets[s];
    if (fv < 0) {
      drawThickX(r, sx, gy - 6, 2);
    } else if (fv == 0) {
      drawThickO(r, sx, gy - 6, 2);
    } else if (fv >= 1 && fv <= numFrets) {
      const int fy = gy + ((fv - 1) * gridH) / numFrets + (gridH / numFrets) / 2;
      fillCircle(r, sx, fy, dotR, Color::Black);
    }
  }
}

// =========================================================================
// HOME Pagination helpers
// =========================================================================
struct HomeRow {
  bool isArtist = false;
  int songIdx = -1;
  const char* text = "";
  int8_t capo = 0;
  int16_t h = 0;
};

struct HomeListPlan {
  HomeRow rows[128]{};
  int count = 0;
  int pageStart[16]{};
  int pageLen[16]{};
  int pageCount = 1;
};

inline void buildHomePlan(const cc::SongSummary* songs, int songCount, HomeListPlan& out) {
  out.count = 0;
  out.pageCount = 0;
  if (songCount <= 0) {
    out.pageStart[0] = 0;
    out.pageLen[0] = 0;
    out.pageCount = 1;
    return;
  }

  const char* lastArtist = "";
  for (int i = 0; i < songCount && out.count < 126; ++i) {
    if (std::strcmp(songs[i].artist, lastArtist) != 0) {
      out.rows[out.count++] = {true, -1, songs[i].artist, 0, 34};
      lastArtist = songs[i].artist;
    }
    out.rows[out.count++] = {false, i, songs[i].title, songs[i].capo, 46};
  }

  constexpr int kMaxH = 584;  // y: 84..668
  int curH = 0;
  int pStart = 0;
  for (int i = 0; i < out.count; ++i) {
    const int needed = out.rows[i].isArtist && i + 1 < out.count ? (out.rows[i].h + out.rows[i + 1].h) : out.rows[i].h;
    if (curH > 0 && curH + needed > kMaxH && out.pageCount < 15) {
      out.pageStart[out.pageCount] = pStart;
      out.pageLen[out.pageCount] = i - pStart;
      ++out.pageCount;
      pStart = i;
      curH = 0;
    }
    curH += out.rows[i].h;
  }
  out.pageStart[out.pageCount] = pStart;
  out.pageLen[out.pageCount] = out.count - pStart;
  ++out.pageCount;
}

// =========================================================================
// Screen 1: HOME (01_home.png)
// =========================================================================
inline void renderHome(const GfxRenderer& r, const HomeListPlan& plan, int page, int songCount) {
  r.clearScreen();

  // Header scuro (0,0,480,76) + decorative guitar icon (Home only)
  r.fillRect(kHomeHeader.x, kHomeHeader.y, kHomeHeader.w, kHomeHeader.h, true);
  r.drawText(NOTOSANS_16_FONT_ID, 16, (kHomeHeader.h - r.getLineHeight(NOTOSANS_16_FONT_ID)) / 2, "IL CANTATORE", false,
             EpdFontFamily::BOLD);
  drawGuitarIcon(r, kHomeGuitarIcon);

  if (songCount <= 0) {
    drawCenteredText(r, Rect{24, 240, 432, 34}, NOTOSANS_14_FONT_ID, "Nessun brano trovato", true, EpdFontFamily::BOLD);
    drawCenteredText(r, Rect{24, 282, 432, 26}, UI_10_FONT_ID, "Copia file .cho in /chitarra/", true);
    drawCenteredText(r, Rect{24, 310, 432, 26}, UI_10_FONT_ID, "oppure premi SINCRONIZZA qui sotto.", true);
  } else {
    const int safeP = std::clamp(page, 0, plan.pageCount - 1);
    const int start = plan.pageStart[safeP];
    const int len = plan.pageLen[safeP];
    int curY = 86;
    for (int i = 0; i < len; ++i) {
      const auto& row = plan.rows[start + i];
      if (row.isArtist) {
        r.drawText(NOTOSANS_12_FONT_ID, 14, curY + 8, row.text, true, EpdFontFamily::BOLD);
        r.fillRect(14, curY + row.h - 2, 452, 2, true);
      } else {
        r.drawText(UI_10_FONT_ID, 20, curY + (row.h - r.getLineHeight(UI_10_FONT_ID)) / 2, row.text, true,
                   EpdFontFamily::REGULAR);
        if (row.capo > 0) {
          char cBuf[16];
          std::snprintf(cBuf, sizeof(cBuf), "CAPO %d", static_cast<int>(row.capo));
          const int cw = r.getTextWidth(SMALL_FONT_ID, cBuf, EpdFontFamily::BOLD) + 12;
          const Rect cb{static_cast<int16_t>(464 - cw), static_cast<int16_t>(curY + 13), static_cast<int16_t>(cw), 20};
          r.drawRect(cb.x, cb.y, cb.w, cb.h, true);
          drawCenteredText(r, cb, SMALL_FONT_ID, cBuf, true, EpdFontFamily::BOLD);
        }
        drawDashedHLine(r, 14, curY + row.h - 1, 452, 1, 3, 3);
      }
      curY += row.h;
    }

    if (plan.pageCount > 1) {
      drawThickRect(r, kHomePrevBtn, safeP > 0 ? 2 : 1, true);
      drawTriLeft(r, kHomePrevBtn.x + kHomePrevBtn.w / 2, kHomePrevBtn.y + kHomePrevBtn.h / 2, 4, true);
      char pBuf[16];
      std::snprintf(pBuf, sizeof(pBuf), "%d / %d", safeP + 1, plan.pageCount);
      drawCenteredText(r, Rect{200, 682, 80, 32}, UI_10_FONT_ID, pBuf, true, EpdFontFamily::BOLD);
      drawThickRect(r, kHomeNextBtn, safeP + 1 < plan.pageCount ? 2 : 1, true);
      drawTriRight(r, kHomeNextBtn.x + kHomeNextBtn.w / 2, kHomeNextBtn.y + kHomeNextBtn.h / 2, 4, true);
    }
  }

  // Footer Sync button (12px from bottom)
  drawThickRect(r, kHomeSyncBtn, 2, true);
  const int tw = r.getTextWidth(UI_10_FONT_ID, "SINCRONIZZA", EpdFontFamily::BOLD);
  const int startX = kHomeSyncBtn.x + (kHomeSyncBtn.w - (24 + tw)) / 2;
  drawSyncArrows(r, startX + 7, kHomeSyncBtn.y + kHomeSyncBtn.h / 2);
  r.drawText(UI_10_FONT_ID, startX + 24,
             kHomeSyncBtn.y + (kHomeSyncBtn.h - r.getLineHeight(UI_10_FONT_ID)) / 2, "SINCRONIZZA", true,
             EpdFontFamily::BOLD);
}

// =========================================================================
// Screen 2: SONG Layout computation & render (02..05)
// =========================================================================
struct SongLayout {
  int fontId = UI_10_FONT_ID;
  int lineH = 18;
  int chordsBottomY = 96;
  int textTopY = 108;
  int textAreaH = 668;
  int linesPerPage = 24;
  int textPageCount = 1;
  int chordPageCount = 1;
  bool showChordArrows = false;
};

inline SongLayout computeSongLayout(const GfxRenderer& r, const cc::SongData& song, const cc::SongPrefs& prefs,
                                    int wrappedLineCount) {
  SongLayout L{};
  L.fontId = fontIdFor(prefs.font, prefs.size);
  L.lineH = lineHeightFor(r, L.fontId, prefs.size, false);
  const int tightH = lineHeightFor(r, L.fontId, prefs.size, true) - 2;
  const int titleH = r.getLineHeight(NOTOSANS_12_FONT_ID);

  const int rawHeaderH = 10 + titleH + 4 + song.sectionCount * std::max(14, tightH) + 8;
  L.chordsBottomY = std::min<int>(rawHeaderH, cc::kMaxChordsHeaderH);
  L.textTopY = L.chordsBottomY + 10;
  L.textAreaH = (cc::kScreenH - cc::kBottomSafePad - 22) - L.textTopY;  // reserve room for discrete 1/2 badge
  L.linesPerPage = std::max(1, L.textAreaH / L.lineH);
  L.textPageCount = std::max(1, (wrappedLineCount + L.linesPerPage - 1) / L.linesPerPage);

  L.showChordArrows = song.uniqueChordCount > cc::kChordsPerPage;
  L.chordPageCount = std::max(1, (song.uniqueChordCount + cc::kChordsPerPage - 1) / cc::kChordsPerPage);
  return L;
}

inline void renderSongTextAreaOnly(const GfxRenderer& r, const cc::WrappedLyrics& wrapped, const SongLayout& L,
                                   int textPage) {
  const int safeP = std::clamp(textPage, 0, L.textPageCount - 1);
  // Clear only left text area (never touches top chords or right diagrams)
  r.fillRect(0, L.chordsBottomY + 3, cc::kLeftColW - 2, cc::kScreenH - (L.chordsBottomY + 3), false);

  const int start = safeP * L.linesPerPage;
  const int end = std::min(wrapped.count, start + L.linesPerPage);
  int curY = L.textTopY;
  for (int i = start; i < end; ++i) {
    const auto& wl = wrapped.lines[i];
    if (!wl.isBlank) {
      const int x = cc::kLeftPad + (wl.isContinuation ? cc::kHangingIndentPx : 0);
      r.drawText(L.fontId, x, curY, wl.text, true, EpdFontFamily::REGULAR);
    }
    curY += L.lineH;
  }

  // Discrete page counter bottom-right of text column (e.g. "1/2")
  char pBuf[12];
  std::snprintf(pBuf, sizeof(pBuf), "%d/%d", safeP + 1, L.textPageCount);
  const int pw = r.getTextWidth(SMALL_FONT_ID, pBuf, EpdFontFamily::BOLD) + 10;
  const Rect pb{static_cast<int16_t>(cc::kLeftColW - 10 - pw), static_cast<int16_t>(cc::kScreenH - 12 - 18),
                static_cast<int16_t>(pw), 18};
  r.drawRect(pb.x, pb.y, pb.w, pb.h, true);
  drawCenteredText(r, pb, SMALL_FONT_ID, pBuf, true, EpdFontFamily::BOLD);
}

inline void renderRightChordColumn(const GfxRenderer& r, const cc::SongData& song, const cc::SongPrefs& prefs,
                                   const SongLayout& L, int chordPage) {
  r.fillRect(cc::kRightColX + 2, 0, cc::kRightColW - 2, cc::kScreenH, false);

  // Top GUI / UKE toggle (74x42)
  r.fillRect(kRightInstBtn.x, kRightInstBtn.y, kRightInstBtn.w, kRightInstBtn.h, true);
  drawCenteredText(r, kRightInstBtn, UI_10_FONT_ID,
                   (prefs.instrument == cc::Instrument::Ukulele) ? "UKE" : "GUI", false, EpdFontFamily::BOLD);

  const int safeCp = std::clamp(chordPage, 0, L.chordPageCount - 1);
  if (L.showChordArrows) {
    drawThickRect(r, kRightUpBtn, safeCp > 0 ? 2 : 1, true);
    drawTriUp(r, kRightUpBtn.x + kRightUpBtn.w / 2, kRightUpBtn.y + kRightUpBtn.h / 2, 4, true);
    drawThickRect(r, kRightDownBtn, safeCp + 1 < L.chordPageCount ? 2 : 1, true);
    drawTriDown(r, kRightDownBtn.x + kRightDownBtn.w / 2, kRightDownBtn.y + kRightDownBtn.h / 2, 4, true);
  }

  const int startIdx = safeCp * cc::kChordsPerPage;
  const int endIdx = std::min(song.uniqueChordCount, startIdx + cc::kChordsPerPage);
  const int slotStartY = L.showChordArrows ? 92 : 62;
  const int slotStep = L.showChordArrows ? 101 : 108;

  for (int i = startIdx; i < endIdx; ++i) {
    const char* rawChord = song.uniqueChords[i];
    const cc::ParsedChord pc = cc::parseChord(rawChord);
    if (!pc.valid) continue;
    char disp[24]{};
    cc::formatTransposedChord(pc, prefs.transpose, disp, sizeof(disp));
    const int variant = prefs.getVoicing(rawChord);
    const Rect box{402, static_cast<int16_t>(slotStartY + (i - startIdx) * slotStep), 74, 76};
    drawChordDiagram(r, box, disp, pc, prefs.instrument, prefs.transpose, variant);
  }

  // Bottom gear button (74x46, 12px from bottom)
  drawThickRect(r, kRightGearBtn, 2, true);
  drawGearIcon(r, kRightGearBtn.x + kRightGearBtn.w / 2, kRightGearBtn.y + kRightGearBtn.h / 2);
}

inline void renderSongFull(const GfxRenderer& r, const cc::SongData& song, const cc::SongPrefs& prefs,
                           const cc::WrappedLyrics& wrapped, const SongLayout& L, int textPage, int chordPage) {
  r.clearScreen();
  // Vertical divider 2px at x=398
  r.fillRect(cc::kLeftColW - 2, 0, 2, cc::kScreenH, true);

  // Top chords section (left column)
  r.drawText(NOTOSANS_12_FONT_ID, cc::kLeftPad, 8, song.title, true, EpdFontFamily::BOLD);
  const int tightH = lineHeightFor(r, L.fontId, prefs.size, true) - 2;
  int cy = 8 + r.getLineHeight(NOTOSANS_12_FONT_ID) + 4;
  for (int i = 0; i < song.sectionCount && cy + tightH <= L.chordsBottomY; ++i) {
    char trChords[112]{};
    cc::transposeChordLine(song.sections[i].chords, prefs.transpose, trChords, sizeof(trChords));
    char line[144]{};
    std::snprintf(line, sizeof(line), "%s: %s", song.sections[i].name, trChords);
    r.drawText(SMALL_FONT_ID, cc::kLeftPad, cy, line, true, EpdFontFamily::BOLD);
    cy += std::max(14, tightH);
  }

  // Dashed separator
  drawDashedHLine(r, cc::kLeftPad, L.chordsBottomY, cc::kTextContentW, 2, 5, 4);

  renderSongTextAreaOnly(r, wrapped, L, textPage);
  renderRightChordColumn(r, song, prefs, L, chordPage);
}

// Hit-test a chord diagram in the right column; returns index into song.uniqueChords or -1
inline int hitTestChordDiagram(const cc::SongData& song, const SongLayout& L, int chordPage, int px, int py) {
  if (px < 400) return -1;
  const int safeCp = std::clamp(chordPage, 0, L.chordPageCount - 1);
  const int startIdx = safeCp * cc::kChordsPerPage;
  const int endIdx = std::min(song.uniqueChordCount, startIdx + cc::kChordsPerPage);
  const int slotStartY = L.showChordArrows ? 92 : 62;
  const int slotStep = L.showChordArrows ? 101 : 108;
  for (int i = startIdx; i < endIdx; ++i) {
    const Rect box{402, static_cast<int16_t>(slotStartY + (i - startIdx) * slotStep), 74, 82};
    if (box.contains(px, py)) return i;
  }
  return -1;
}

// =========================================================================
// Screen 3: IMPOSTAZIONI (06..07)
// =========================================================================
inline void renderSettings(const GfxRenderer& r, const cc::SongData& song, const cc::SongPrefs& prefs) {
  r.clearScreen();

  // Header + 1-line subtitle
  r.drawText(NOTOSANS_16_FONT_ID, 14, 12, "IMPOSTAZIONI", true, EpdFontFamily::BOLD);
  const int pxApprox = cc::sizeToApproxPx(prefs.size);
  const int mm10 = (pxApprox * 108 + 50) / 100;  // tenths of mm
  char sub[128];
  std::snprintf(sub, sizeof(sub), "%s - %d px (~%d,%d mm @ 235 PPI)", song.title, pxApprox, mm10 / 10, mm10 % 10);
  r.drawText(SMALL_FONT_ID, 14, 46, sub, true, EpdFontFamily::REGULAR);
  r.fillRect(14, 68, 452, 2, true);

  // Dimensione testo
  r.drawText(UI_10_FONT_ID, 14, 98, "Dimensione testo", true, EpdFontFamily::BOLD);
  drawThickRect(r, kSetSizeMinus, 2, true);
  drawCenteredText(r, kSetSizeMinus, NOTOSANS_14_FONT_ID, "-", true, EpdFontFamily::BOLD);
  drawThickRect(r, kSetSizeVal, 2, true);
  char sBuf[12];
  std::snprintf(sBuf, sizeof(sBuf), "%d", static_cast<int>(prefs.size));
  drawCenteredText(r, kSetSizeVal, NOTOSANS_14_FONT_ID, sBuf, true, EpdFontFamily::BOLD);
  drawThickRect(r, kSetSizePlus, 2, true);
  drawCenteredText(r, kSetSizePlus, NOTOSANS_14_FONT_ID, "+", true, EpdFontFamily::BOLD);

  // Font 4 buttons
  r.drawText(UI_10_FONT_ID, 14, 138, "Font", true, EpdFontFamily::BOLD);
  static constexpr const char* kFontLabels[4] = {"SERIF", "SANS", "THIN", "SEMPL."};
  for (int i = 0; i < 4; ++i) {
    const bool active = (static_cast<int>(prefs.font) == i);
    if (active) {
      r.fillRect(kSetFontBtn[i].x, kSetFontBtn[i].y, kSetFontBtn[i].w, kSetFontBtn[i].h, true);
      drawThickRect(r, kSetFontBtn[i], 3, true);
    } else {
      drawThickRect(r, kSetFontBtn[i], 2, true);
    }
    drawCenteredText(r, Rect{kSetFontBtn[i].x, kSetFontBtn[i].y, kSetFontBtn[i].w, 28}, UI_10_FONT_ID, "Aa", !active,
                     EpdFontFamily::BOLD);
    drawCenteredText(r, Rect{kSetFontBtn[i].x, static_cast<int16_t>(kSetFontBtn[i].y + 26), kSetFontBtn[i].w, 22},
                     SMALL_FONT_ID, kFontLabels[i], !active, EpdFontFamily::BOLD);
  }

  // Preview testo (376px exact usable width, whole lines only)
  r.drawText(SMALL_FONT_ID, 40, 224, "PREVIEW TESTO (LARGHEZZA REALE 376 PX - RIENTRO 2 SPAZI)", true,
             EpdFontFamily::BOLD);
  drawThickRect(r, kSetPreviewBox, 2, true);
  const int pFontId = fontIdFor(prefs.font, prefs.size);
  const int pLineH = lineHeightFor(r, pFontId, prefs.size, false);
  const int maxWholeLines = std::max(1, 144 / pLineH);
  static constexpr const char* kPreviewLines[] = {
      "Questa riga di esempio mostra la larghezza",
      "effettiva di 376 px e il rientro automatico di",
      "due spazi quando va a capo.",
      "Riga nuova: perch\xC3\xA9 cos\xC3\xAC \xC3\xA8 pi\xC3\xB9 chiaro.",
      "Accenti: \xC3\xA0 \xC3\xA8 \xC3\xA9 \xC3\xAC \xC3\xB2 \xC3\xB9.",
  };
  int py = kSetPreviewBox.y + 10;
  for (int i = 0; i < maxWholeLines && i < 5; ++i) {
    const int x = kSetPreviewBox.x + 12 + ((i == 1 || i == 2) ? cc::kHangingIndentPx : 0);
    r.drawText(pFontId, x, py, kPreviewLines[i], true, EpdFontFamily::REGULAR);
    py += pLineH;
  }

  // Tonalita (-6..+6, tap number to reset 0)
  r.drawText(UI_10_FONT_ID, 14, 438, "Tonalit\xC3\xA0 (semitoni)", true, EpdFontFamily::BOLD);
  drawThickRect(r, kSetKeyMinus, 2, true);
  drawCenteredText(r, kSetKeyMinus, NOTOSANS_14_FONT_ID, "-", true, EpdFontFamily::BOLD);
  drawThickRect(r, kSetKeyVal, 2, true);
  char kBuf[12];
  std::snprintf(kBuf, sizeof(kBuf), "%+d", static_cast<int>(prefs.transpose));
  if (prefs.transpose == 0) std::snprintf(kBuf, sizeof(kBuf), "0");
  drawCenteredText(r, kSetKeyVal, NOTOSANS_14_FONT_ID, kBuf, true, EpdFontFamily::BOLD);
  drawThickRect(r, kSetKeyPlus, 2, true);
  drawCenteredText(r, kSetKeyPlus, NOTOSANS_14_FONT_ID, "+", true, EpdFontFamily::BOLD);

  char keyInfo[64]{};
  if (song.key[0] != '\0') {
    if (prefs.transpose != 0) {
      char newKey[16]{};
      cc::transposeChordSymbol(song.key, prefs.transpose, newKey, sizeof(newKey));
      if (song.capo > 0) {
        std::snprintf(keyInfo, sizeof(keyInfo), "Orig: %s -> %s (Capo %d)", song.key, newKey, song.capo);
      } else {
        std::snprintf(keyInfo, sizeof(keyInfo), "Orig: %s -> %s", song.key, newKey);
      }
    } else if (song.capo > 0) {
      std::snprintf(keyInfo, sizeof(keyInfo), "Originale: %s (Capo %d)", song.key, song.capo);
    } else {
      std::snprintf(keyInfo, sizeof(keyInfo), "Originale: %s", song.key);
    }
    const int kiw = r.getTextWidth(SMALL_FONT_ID, keyInfo, EpdFontFamily::BOLD);
    r.drawText(SMALL_FONT_ID, 466 - kiw, 476, keyInfo, true, EpdFontFamily::BOLD);
  }

  // Preview sequenza accordi (376px exact usable width)
  r.drawText(SMALL_FONT_ID, 40, 502, "PREVIEW SEQUENZA ACCORDI", true, EpdFontFamily::BOLD);
  drawThickRect(r, kSetChordPreviewBox, 2, true);
  r.drawText(NOTOSANS_12_FONT_ID, kSetChordPreviewBox.x + 12, kSetChordPreviewBox.y + 10, song.title, true,
             EpdFontFamily::BOLD);
  int cy = kSetChordPreviewBox.y + 34;
  const int tightH = lineHeightFor(r, pFontId, prefs.size, true);
  for (int i = 0; i < song.sectionCount && cy + tightH <= kSetChordPreviewBox.y + kSetChordPreviewBox.h - 8; ++i) {
    char trCh[112]{};
    cc::transposeChordLine(song.sections[i].chords, prefs.transpose, trCh, sizeof(trCh));
    char sline[144]{};
    std::snprintf(sline, sizeof(sline), "%s: %s", song.sections[i].name, trCh);
    r.drawText(SMALL_FONT_ID, kSetChordPreviewBox.x + 12, cy, sline, true, EpdFontFamily::BOLD);
    cy += std::max(16, tightH);
  }

  // Bottom FATTO button (14px from bottom)
  r.fillRect(kSetDoneBtn.x, kSetDoneBtn.y, kSetDoneBtn.w, kSetDoneBtn.h, true);
  drawCenteredText(r, kSetDoneBtn, NOTOSANS_14_FONT_ID, "FATTO", false, EpdFontFamily::BOLD);
}

// =========================================================================
// Screen 4: SYNC Wi-Fi overlay (09_overlay_sync.png)
// =========================================================================
inline void renderSync(const GfxRenderer& r, const char* statusLine, const char* ipAddr, int songCount) {
  r.clearScreen();
  drawCenteredText(r, Rect{0, 210, 480, 40}, NOTOSANS_16_FONT_ID, "SINCRONIZZA BRANI", true, EpdFontFamily::BOLD);

  const Rect card{28, 270, 424, 218};
  drawThickRect(r, card, 3, true);
  r.drawText(UI_10_FONT_ID, card.x + 18, card.y + 18, statusLine ? statusLine : "Wi-Fi locale attivo (Opzione A)",
             true, EpdFontFamily::BOLD);
  r.drawText(SMALL_FONT_ID, card.x + 18, card.y + 46, "Apri dal PC e carica file .cho in /chitarra/:", true,
             EpdFontFamily::REGULAR);

  const Rect urlBox{static_cast<int16_t>(card.x + 18), static_cast<int16_t>(card.y + 72),
                    static_cast<int16_t>(card.w - 36), 46};
  drawDashedBox(r, urlBox, 5, 4);
  drawCenteredText(r, urlBox, NOTOSANS_12_FONT_ID, "http://crosspoint.local", true, EpdFontFamily::BOLD);

  char ipBuf[72];
  std::snprintf(ipBuf, sizeof(ipBuf), "oppure http://%s - POST /upload", ipAddr ? ipAddr : "192.168.x.x");
  drawCenteredText(r, Rect{card.x, static_cast<int16_t>(card.y + 128), card.w, 22}, SMALL_FONT_ID, ipBuf, true);

  r.fillRect(card.x + 18, card.y + 162, card.w - 36, 1, true);
  char cntBuf[64];
  std::snprintf(cntBuf, sizeof(cntBuf), "Brani su SD: %d - Preferenze locali protette", songCount);
  r.drawText(SMALL_FONT_ID, card.x + 18, card.y + 178, cntBuf, true, EpdFontFamily::BOLD);

  r.fillRect(kSyncCloseBtn.x, kSyncCloseBtn.y, kSyncCloseBtn.w, kSyncCloseBtn.h, true);
  drawCenteredText(r, kSyncCloseBtn, NOTOSANS_12_FONT_ID, "CHIUDI E RICARICA", false, EpdFontFamily::BOLD);
}

}  // namespace chitarra_ui
