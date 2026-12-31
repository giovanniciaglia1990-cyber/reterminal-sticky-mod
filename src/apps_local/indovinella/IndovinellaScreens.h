#pragma once

#include "../ui/ToyboxScreen.h"
#include "IndovinellaCore.h"

namespace indovinellaui {

namespace fui = freeink::ui;

enum ActionId : uint16_t {
  ActionNone = 0,
  ActionMenuDifficulty = 1,
  ActionMenuCategory = 2,
  ActionMenuArchive = 3,
  ActionMenuPlay = 4,
  ActionOpenMenu = 5,
  ActionKeyboard = 6,
  ActionHint = 7,
  ActionGiveUp = 8,
  ActionSubmit = 9,
  ActionToggleKb = 10,
  ActionBackspace = 11,
  ActionSpace = 12,
  ActionNextRiddle = 13,
  ActionArchiveClose = 14,
  ActionArchiveTab = 15,
  ActionTop10Diff = 16,
  ActionResetSolved = 17,
};

struct KeyHit {
  fui::Rect rect{};
  char ch = 0;  // 'A'..'Z', '0'..'9', ' '
};

struct ScreenLayout {
  static constexpr int kMaxKeys = 32;
  KeyHit keys[kMaxKeys]{};
  int keyCount = 0;
};

char keyAt(const ScreenLayout& layout, int x, int y);

ScreenLayout buildMenu(toybox::Screen& screen, const indovinella::Game& game);
ScreenLayout buildPlaying(toybox::Screen& screen, const indovinella::Game& game);
ScreenLayout buildSolution(toybox::Screen& screen, const indovinella::Game& game);
ScreenLayout buildSprintSummary(toybox::Screen& screen, const indovinella::Game& game);
ScreenLayout buildArchive(toybox::Screen& screen, const indovinella::Game& game);

}  // namespace indovinellaui
