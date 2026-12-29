#pragma once

// Freestanding screen builders for Crittofrase (host-testable via FakeDrawTarget).
// All layout rects are computed once and returned in ScreenLayout so drawing and
// touch hit-testing share the exact same geometry.

#include <cstdint>

#include "../ui/ToyboxScreen.h"
#include "CrittofraseCore.h"

namespace crittofraseui {

namespace fui = freeink::ui;

enum : fui::ActionId {
  ActionNone = 0,
  ActionMenuDifficulty = 201,  // value: 0 Relax, 1 Standard, 2 Shannon
  ActionMenuStart = 202,
  ActionHeaderUnlock = 203,
  ActionKey = 204,             // value: ASCII 'A'..'Z'
  ActionEnterAllIn = 205,
  ActionAllInBackspace = 206,
  ActionAllInSubmit = 207,
  ActionAllInCancel = 208,
  ActionBoardCell = 209,       // value: phrase cell index
  ActionEndMenu = 210,         // value: 0 Nuova Partita, 1 Cambia Difficolta, 2 Esci
  ActionOpenRecords = 211,
  ActionRecordsTab = 212,      // value: 0 Relax, 1 Standard, 2 Shannon
  ActionRecordsClose = 213,
};

struct KeyBox {
  char letter = 0;
  int row = 0;
  int col = 0;
  fui::Rect rect{};
};

struct BoardCellBox {
  int cellIndex = -1;
  fui::Rect rect{};
};

struct ScreenLayout {
  fui::Rect headerUnlockRect{};
  bool hasHeaderUnlock = false;

  KeyBox keys[crittofrase::kAlphabetSize] = {};
  int keyCount = 0;

  fui::Rect actionRects[3] = {};  // [RISOLVI] or [CANC, CONFERMA, ANNULLA]
  int actionCount = 0;

  BoardCellBox boardCells[crittofrase::kMaxPhraseLen] = {};
  int boardCellCount = 0;

  fui::Rect menuRows[3] = {};
  fui::Rect menuRecordsRect{};
  fui::Rect menuPlayRect{};

  fui::Rect recordsCloseRect{};
  fui::Rect recordsTabs[3] = {};

  fui::Rect endRows[3] = {};
};

// Helper: find hit key / cell at (x, y) from computed layout (exact geometry match)
char keyAt(const ScreenLayout& layout, int x, int y);
int boardCellAt(const ScreenLayout& layout, int x, int y);
int rectListHit(const fui::Rect* rects, int count, int x, int y);

// Screen builders
ScreenLayout buildMenu(toybox::Screen& screen, const crittofrase::Game& game);
ScreenLayout buildRecords(toybox::Screen& screen, const crittofrase::Game& game);
ScreenLayout buildGame(toybox::Screen& screen, const crittofrase::Game& game);
ScreenLayout buildEnd(toybox::Screen& screen, const crittofrase::Game& game);

}  // namespace crittofraseui
