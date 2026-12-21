#include "SudokuActivity.h"

#include <HalDisplay.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../../fontIds.h"
#include "../Shelf.h"
#include "../ui/Toybox.h"
#include "../ui/ToyboxFonts.h"
#include "../ui/ToyboxTheme.h"

namespace sk = sudoku;
namespace ss = sudoku_sticky;
namespace sui = sudoku_sticky_ui;

namespace {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
constexpr char kStatePath[] = "/.crosspoint/sudoku_sticky.sav";
constexpr int kStateVersion = 2;
constexpr int kStateBytes = 4096;
#endif
constexpr int kFullRefreshEvery = 12;
}  // namespace

std::unique_ptr<Activity> SudokuActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return makeUniqueNoThrow<SudokuActivity>(renderer, mappedInput);
}

void SudokuActivity::onEnter() {
  Activity::onEnter();
  toybox::ensureFonts(renderer);
  screen = sk::Screen::Menu;
  inputState = ss::InputState{};
  lastTickMs = millis();
  lastDisplayedSec = 0xFFFFFFFFu;
  rng = static_cast<uint32_t>(millis()) * 2654435761u + 1u;
  loadState();
  // Se c'e una partita in corso non finita, apri direttamente sulla griglia
  // (con orologio nascosto e zero spoiler se torni dal Menu/Standby).
  if (hasGame && game.solvedFlag == 0) {
    menuDiff = activeDiff;
  }
  nextRefreshFull = true;
  fastRefreshCount = 0;
  requestUpdate();
}

void SudokuActivity::onExit() {
  // Eseguito anche prima dello sleep/standby: ferma il tempo e salva lo stato.
  tickClock();
  cancelCarve();
  saveState();
  Activity::onExit();
}

void SudokuActivity::requestFastOrFull(const bool forceFull) {
  if (forceFull || fastRefreshCount >= kFullRefreshEvery) {
    nextRefreshFull = true;
    fastRefreshCount = 0;
  } else {
    nextRefreshFull = false;
    ++fastRefreshCount;
  }
  requestUpdate();
}

void SudokuActivity::goTo(const sk::Screen next, const bool forceFullRefresh) {
  screen = next;
  lastTickMs = millis();
  lastDisplayedSec = 0xFFFFFFFFu;
  requestFastOrFull(forceFullRefresh);
}

void SudokuActivity::beginGame(const ss::Diff diff) {
  generatingDiff = diff;
  activeDiff = diff;
  menuDiff = diff;
  inputState = ss::InputState{};
  resultRecorded = false;
  newBest = false;
  lastPercentile = ss::PercentileResult{};
  lastDisplayedSec = 0xFFFFFFFFu;

  if (diff == ss::Diff::Extreme) {
    // Pack verificato offline: apertura istantanea in <1 ms su ESP32-S3.
    sk::Puzzle puzzle;
    sk::buildExtremePuzzle(puzzle, rng);
    sk::startGame(game, puzzle);
    hasGame = true;
    generating = false;
    generateDeferred = false;
    saveState();
    goTo(sk::Screen::Board, true);
    return;
  }

  generating = true;
  generateDeferred = true;
  goTo(sk::Screen::Board, true);
}

void SudokuActivity::cancelCarve() {
  generating = false;
  generateDeferred = false;
  resultRecorded = game.solvedFlag != 0;
}

bool SudokuActivity::handleHomeGesture() {
  tickClock();
  cancelCarve();
  return false;
}

void SudokuActivity::tickClock() {
  const unsigned long now = millis();
  const unsigned long since = now - lastTickMs;
  lastTickMs = now;
  // Il tempo scorre SOLO quando la griglia e visibile, giocabile e non in pausa/menu.
  if (screen != sk::Screen::Board || generating || game.solvedFlag != 0 || !hasGame) return;
  game.elapsedMs += static_cast<uint32_t>(since);

  // Aggiorna il display ogni 1 secondo SOLO quando l'orologino e visibile.
  if (inputState.showClock) {
    const uint32_t sec = game.elapsedMs / 1000u;
    if (sec != lastDisplayedSec) {
      lastDisplayedSec = sec;
      requestFastOrFull(false);
    }
  }
}

void SudokuActivity::recordResult() {
  if (resultRecorded) return;
  resultRecorded = true;
  newBest = ss::recordSolve(records, activeDiff, game.elapsedMs);
  lastPercentile = ss::computePercentile(records, activeDiff, game.elapsedMs);
  saveState();
}

void SudokuActivity::loadState() {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  if (!Storage.exists(kStatePath)) return;
  auto buffer = makeUniqueNoThrow<char[]>(kStateBytes);
  if (!buffer) {
    LOG_ERR("SUDOKU", "OOM: %d bytes for save load", kStateBytes);
    return;
  }
  std::memset(buffer.get(), 0, kStateBytes);
  if (Storage.readFileToBuffer(kStatePath, buffer.get(), kStateBytes - 1) == 0) return;

  char* cursor = buffer.get();
  auto nextLong = [&cursor](long& out) {
    char* end = nullptr;
    out = std::strtol(cursor, &end, 10);
    if (end == cursor) return false;
    cursor = end;
    return true;
  };
  auto takeRun = [&cursor](char* out, const int length) {
    while (*cursor == ' ' || *cursor == '\n' || *cursor == '\r') ++cursor;
    for (int i = 0; i < length; ++i) {
      if (cursor[i] == '\0') return false;
      out[i] = cursor[i];
    }
    cursor += length;
    return true;
  };

  long version = 0;
  if (!nextLong(version) || version != kStateVersion) return;

  long savedActiveDiff = 0;
  long savedMenuDiff = 0;
  long savedElapsedMs = 0;
  long savedSolved = 0;
  long savedHasGame = 0;
  long savedPencil = 0;
  if (!nextLong(savedActiveDiff) || !nextLong(savedMenuDiff) || !nextLong(savedElapsedMs) || !nextLong(savedSolved) ||
      !nextLong(savedHasGame) || !nextLong(savedPencil)) {
    return;
  }

  // Allocati sullo heap insieme a `buffer` per mantenere lo stack minimo.
  auto recTmp = makeUniqueNoThrow<ss::Records>();
  if (!recTmp) return;

  for (int i = 0; i < ss::kDiffCount; ++i) {
    long solved = 0;
    long best = 0;
    long tCount = 0;
    long tNext = 0;
    if (!nextLong(solved) || !nextLong(best) || !nextLong(tCount) || !nextLong(tNext)) return;
    recTmp->solved[i] = static_cast<uint16_t>(solved < 0 ? 0 : (solved > 65535 ? 65535 : solved));
    recTmp->bestMs[i] = static_cast<uint32_t>(best < 0 ? 0 : best);
    const int clampedCount = static_cast<int>(tCount < 0 ? 0 : (tCount > ss::kMaxSavedTimes ? ss::kMaxSavedTimes : tCount));
    recTmp->timeCount[i] = static_cast<uint16_t>(clampedCount);
    recTmp->timeNext[i] =
        static_cast<uint16_t>(tNext < 0 ? 0 : (tNext % ss::kMaxSavedTimes));
    for (int j = 0; j < clampedCount; ++j) {
      long sec = 0;
      if (!nextLong(sec)) return;
      recTmp->timesSec[i][j] = static_cast<uint32_t>(sec < 1 ? 1 : sec);
    }
  }

  char clues[sk::kCells + 1] = {};
  char solution[sk::kCells + 1] = {};
  char entries[sk::kCells + 1] = {};
  char marks[sk::kCells * 3 + 1] = {};
  if (!takeRun(clues, sk::kCells) || !takeRun(solution, sk::kCells) || !takeRun(entries, sk::kCells) ||
      !takeRun(marks, sk::kCells * 3)) {
    return;
  }
  long savedDigitFont = 0;
  if (nextLong(savedDigitFont)) {
    digitFont = ss::clampDigitFont(static_cast<int>(savedDigitFont));
  }

  auto restored = makeUniqueNoThrow<sk::Game>();
  if (!restored) return;

  restored->puzzle.clues = 0;
  for (int cell = 0; cell < sk::kCells; ++cell) {
    if (clues[cell] < '0' || clues[cell] > '9') return;
    if (solution[cell] < '0' || solution[cell] > '9') return;
    if (entries[cell] < '0' || entries[cell] > '9') return;
    restored->puzzle.given[cell] = static_cast<uint8_t>(clues[cell] - '0');
    restored->puzzle.solution[cell] = static_cast<uint8_t>(solution[cell] - '0');
    if (restored->puzzle.given[cell] != 0) ++restored->puzzle.clues;
    restored->entry[cell] = restored->puzzle.given[cell] != 0 ? 0 : static_cast<uint8_t>(entries[cell] - '0');
    char hex[4] = {marks[cell * 3], marks[cell * 3 + 1], marks[cell * 3 + 2], '\0'};
    restored->note[cell] = static_cast<sk::Mask>(std::strtol(hex, nullptr, 16) & sk::kAllDigits);
  }

  const ss::Diff loadedActive = ss::clampDiff(static_cast<int>(savedActiveDiff));
  restored->puzzle.level = ss::coreLevelFor(loadedActive);
  restored->puzzle.hardest = sk::ceilingFor(restored->puzzle.level);
  restored->elapsedMs = static_cast<uint32_t>(savedElapsedMs < 0 ? 0 : savedElapsedMs);
  restored->solvedFlag = savedSolved != 0 ? 1 : 0;

  records = *recTmp;
  game = *restored;
  activeDiff = loadedActive;
  menuDiff = (savedHasGame != 0 && game.solvedFlag == 0) ? loadedActive : ss::clampDiff(static_cast<int>(savedMenuDiff));
  hasGame = savedHasGame != 0;
  inputState = ss::InputState{};
  inputState.pencilMode = savedPencil != 0;
  resultRecorded = game.solvedFlag != 0;
  if (resultRecorded) {
    lastPercentile = ss::computePercentile(records, activeDiff, game.elapsedMs);
  }
#endif
}

void SudokuActivity::saveState() {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  auto buffer = makeUniqueNoThrow<char[]>(kStateBytes);
  if (!buffer) {
    LOG_ERR("SUDOKU", "OOM: %d bytes for save write", kStateBytes);
    return;
  }

  int used = std::snprintf(buffer.get(), kStateBytes, "%d %d %d %u %d %d %d\n", kStateVersion,
                           ss::diffIndex(activeDiff), ss::diffIndex(menuDiff), game.elapsedMs, game.solvedFlag ? 1 : 0,
                           hasGame ? 1 : 0, inputState.pencilMode ? 1 : 0);

  for (int i = 0; i < ss::kDiffCount && used > 0 && used < kStateBytes; ++i) {
    const int cnt = records.timeCount[i] > ss::kMaxSavedTimes ? ss::kMaxSavedTimes : records.timeCount[i];
    used += std::snprintf(buffer.get() + used, static_cast<size_t>(kStateBytes - used), "%u %u %d %u",
                          records.solved[i], records.bestMs[i], cnt, records.timeNext[i]);
    for (int j = 0; j < cnt && used > 0 && used < kStateBytes; ++j) {
      used += std::snprintf(buffer.get() + used, static_cast<size_t>(kStateBytes - used), " %u", records.timesSec[i][j]);
    }
    if (used > 0 && used < kStateBytes) buffer[used++] = '\n';
  }

  if (used <= 0 || used + 3 * sk::kCells + 3 * sk::kCells + 8 >= kStateBytes) {
    LOG_ERR("SUDOKU", "Save overflow (%d bytes)", kStateBytes);
    return;
  }

  for (int cell = 0; cell < sk::kCells; ++cell) {
    buffer[used++] = static_cast<char>('0' + (game.puzzle.given[cell] <= 9 ? game.puzzle.given[cell] : 0));
  }
  buffer[used++] = '\n';
  for (int cell = 0; cell < sk::kCells; ++cell) {
    buffer[used++] = static_cast<char>('0' + (game.puzzle.solution[cell] <= 9 ? game.puzzle.solution[cell] : 0));
  }
  buffer[used++] = '\n';
  for (int cell = 0; cell < sk::kCells; ++cell) {
    buffer[used++] = static_cast<char>('0' + (game.entry[cell] <= 9 ? game.entry[cell] : 0));
  }
  buffer[used++] = '\n';
  for (int cell = 0; cell < sk::kCells; ++cell) {
    static const char kHex[] = "0123456789ABCDEF";
    const sk::Mask mask = game.note[cell];
    buffer[used++] = kHex[(mask >> 8) & 0xF];
    buffer[used++] = kHex[(mask >> 4) & 0xF];
    buffer[used++] = kHex[mask & 0xF];
  }
  used += std::snprintf(buffer.get() + used, static_cast<size_t>(kStateBytes - used), "\n%d\n",
                        static_cast<int>(digitFont));
  buffer[used] = '\0';
  Storage.writeFile(kStatePath, String(buffer.get()));
#endif
}

uint32_t SudokuActivity::surfaceMeaning() const {
  const uint32_t withScreen = paintclock::mixMeaning(paintclock::kMeaningSeed, static_cast<uint32_t>(screen));
  return paintclock::mixMeaning(withScreen, generating ? 1u : 0u);
}

void SudokuActivity::loop() {
  namespace fui = freeink::ui;

  tickClock();

  // Gesto Indietro globale letto per primo prima di qualsiasi return anticipato (host-tests/backgesture/).
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    if (screen == sk::Screen::Menu) {
      saveState();
      shelf::leave(renderer, mappedInput);
      return;
    }
    if (screen == sk::Screen::Board) {
      cancelCarve();
      inputState.showClock = false;
      saveState();
      goTo(sk::Screen::Menu, true);
      return;
    }
    goTo(sk::Screen::Menu, true);
    return;
  }

  // Generazione incrementale per Difficile / Molto Difficile (Estremo e istantaneo).
  if (generating) {
    if (generateDeferred) {
      generateDeferred = false;
      return;
    }
    sk::Puzzle puzzle;
    if (sk::generate(puzzle, ss::coreLevelFor(generatingDiff), work, rng, 24)) {
      sk::startGame(game, puzzle);
      hasGame = true;
      generating = false;
      saveState();
      requestFastOrFull(true);
    }
    return;
  }

  // 3 tasti fisici dello Sticky (GPIO5=Up, GPIO6=Down, GPIO4=Confirm).
  if (screen == sk::Screen::Board) {
    if (mappedInput.wasReleased(MappedInputManager::Button::Up) && game.solvedFlag == 0) {
      ss::onTogglePencil(inputState);
      saveState();
      requestFastOrFull(false);
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Down) && game.solvedFlag == 0) {
      if (sk::undoOnce(game)) {
        saveState();
        requestFastOrFull(false);
      }
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
      requestFastOrFull(true);
      return;
    }
  }

  int tapX = 0;
  int tapY = 0;
  if (!mappedInput.wasScreenTapped(tapX, tapY)) return;

  const fui::DeviceContext device = toybox::makeTarget(renderer).deviceContext();

  if (screen == sk::Screen::Board) {
    // 1. Tasto Menu (= DIFF.) -> ferma il tempo, nasconde la griglia e salva.
    if (sui::hitRect(sui::menuBtnRect(device), tapX, tapY)) {
      inputState.showClock = false;
      menuDiff = activeDiff;
      saveState();
      goTo(sk::Screen::Menu, true);
      return;
    }

    // 2. Iconcina Orologino -> toggle mostra/nascondi tempo live 1s (senza perdere selezioni).
    if (sui::hitRect(sui::clockBtnRect(device), tapX, tapY)) {
      inputState.showClock = !inputState.showClock;
      lastDisplayedSec = game.elapsedMs / 1000u;
      requestFastOrFull(false);
      return;
    }

    if (!surfaceRevealed()) return;

    // 3. Tasto MATITA.
    if (sui::hitRect(sui::pencilBtnRect(device), tapX, tapY)) {
      ss::onTogglePencil(inputState);
      saveState();
      requestFastOrFull(false);
      return;
    }

    // 4. Tastierino 2x5 (1..9 + 0=cancella).
    int digit = 0;
    if (sui::padKeyAt(device, tapX, tapY, digit)) {
      bool mutated = false;
      if (ss::onNumTap(game, inputState, digit, mutated)) {
        if (mutated) {
          saveState();
          if (game.solvedFlag != 0) {
            recordResult();
            goTo(sk::Screen::Result, true);
            return;
          }
        }
        requestFastOrFull(false);
      }
      return;
    }

    // 5. Griglia 9x9.
    int cell = 0;
    if (sui::cellAt(device, tapX, tapY, cell)) {
      const bool hadActiveNum = inputState.activeNum != -1;
      if (ss::onCellTap(game, inputState, cell)) {
        if (hadActiveNum) {
          saveState();
          if (game.solvedFlag != 0) {
            recordResult();
            goTo(sk::Screen::Result, true);
            return;
          }
        }
        requestFastOrFull(false);
      }
      return;
    }

    // 6. Tocco fuori dal campo di gioco -> deseleziona cella e numero attivo.
    if (ss::onDeselect(inputState)) {
      requestFastOrFull(false);
    }
    return;
  }

  if (screen == sk::Screen::Menu) {
    if (hasGame && game.solvedFlag == 0 && sui::hitRect(sui::menuCloseRect(device), tapX, tapY)) {
      inputState.showClock = false;
      goTo(sk::Screen::Board, true);
      return;
    }
    for (int i = 0; i < ss::kDiffCount; ++i) {
      if (sui::hitRect(sui::menuDiffRect(device, i), tapX, tapY)) {
        menuDiff = static_cast<ss::Diff>(i);
        requestFastOrFull(false);
        return;
      }
    }
    if (sui::hitRect(sui::menuFontRect(device), tapX, tapY)) {
      digitFont = ss::clampDigitFont((static_cast<int>(digitFont) + 1) % ss::kDigitFontCount);
      saveState();
      requestFastOrFull(false);
      return;
    }
    if (ss::canResume(hasGame, game, activeDiff, menuDiff) && sui::hitRect(sui::menuResumeRect(device), tapX, tapY)) {
      inputState.showClock = false;
      goTo(sk::Screen::Board, true);
      return;
    }
    if (sui::hitRect(sui::menuNewRect(device), tapX, tapY)) {
      beginGame(menuDiff);
      return;
    }
    return;
  }

  if (screen == sk::Screen::Result) {
    if (sui::hitRect(sui::resultMenuRect(device), tapX, tapY)) {
      menuDiff = activeDiff;
      goTo(sk::Screen::Menu, true);
      return;
    }
    if (sui::hitRect(sui::resultNewRect(device), tapX, tapY)) {
      beginGame(activeDiff);
      return;
    }
  }
}

void SudokuActivity::renderBoardDigits(const freeink::ui::DeviceContext& device) const {
  if (digitFont == ss::DigitFont::Minimal || generating) return;
  int bigFontId = NOTOSANS_18_FONT_ID;
  int noteFontId = UI_10_FONT_ID;
  EpdFontFamily::Style bigStyle = EpdFontFamily::REGULAR;
  EpdFontFamily::Style noteStyle = EpdFontFamily::REGULAR;
  if (digitFont == ss::DigitFont::Serif) {
    bigFontId = toybox::kReadingBoldFontId;
    noteFontId = toybox::kReadingSmallFontId;
  } else if (digitFont == ss::DigitFont::Classico) {
    bigFontId = toybox::kSerifTitleFontId;
    noteFontId = toybox::kSerifSmallFontId;
  }
  const int bigLineH = renderer.getLineHeight(bigFontId);
  const int noteLineH = renderer.getLineHeight(noteFontId);

  for (int cell = 0; cell < sk::kCells; ++cell) {
    const auto box = sui::cellRect(device, cell);
    const uint8_t value = sk::valueAt(game, cell);
    if (value != 0) {
      char txt[2] = {static_cast<char>('0' + value), '\0'};
      const int tw = renderer.getTextWidth(bigFontId, txt, bigStyle);
      const int tx = box.x + (box.width - tw) / 2;
      const int ty = box.y + (box.height - bigLineH) / 2;
      renderer.drawText(bigFontId, tx, ty, txt, true, bigStyle);
    } else if (game.note[cell] != 0) {
      const int inset = 4;
      const int side = (box.width - 2 * inset) / 3;
      for (int digit = 1; digit <= sk::kSize; ++digit) {
        if (!(game.note[cell] & sk::bitFor(digit))) continue;
        const int col = (digit - 1) % 3;
        const int row = (digit - 1) / 3;
        char txt[2] = {static_cast<char>('0' + digit), '\0'};
        const int tw = renderer.getTextWidth(noteFontId, txt, noteStyle);
        const int tx = box.x + inset + col * side + (side - tw) / 2;
        const int ty = box.y + inset + row * side + (side - noteLineH) / 2;
        renderer.drawText(noteFontId, tx, ty, txt, true, noteStyle);
      }
    }
  }

  for (int i = 0; i < 10; ++i) {
    const int digit = sui::padKeyValue(i);
    if (digit == 0) continue;
    const auto key = sui::padKeyRect(device, i);
    const bool active = inputState.activeNum == digit;
    char txt[2] = {static_cast<char>('0' + digit), '\0'};
    const int tw = renderer.getTextWidth(bigFontId, txt, bigStyle);
    const int tx = key.x + (key.width - tw) / 2;
    const int ty = key.y + (key.height - bigLineH) / 2;
    renderer.drawText(bigFontId, tx, ty, txt, !active, bigStyle);
  }
}

void SudokuActivity::render(RenderLock&&) {
  namespace fui = freeink::ui;

  renderer.clearScreen();
  fui::GfxRendererTarget target = toybox::makeTarget(renderer);
  const fui::DeviceContext device = target.deviceContext();
  const fui::InputSnapshot noInput{};
  toybox::Frame frame(target, device, noInput, interactions);
  toybox::Screen surface(frame);

  switch (screen) {
    case sk::Screen::Menu: {
      sui::MenuModel model;
      model.menuDiff = menuDiff;
      model.activeDiff = activeDiff;
      model.digitFont = digitFont;
      model.hasGame = hasGame;
      model.game = &game;
      model.records = &records;
      sui::buildMenu(surface, model);
      break;
    }
    case sk::Screen::Board: {
      sui::BoardModel model;
      model.game = &game;
      model.diff = activeDiff;
      model.input = inputState;
      model.digitFont = digitFont;
      model.generating = generating;
      model.drawExternalDigits = (digitFont != ss::DigitFont::Minimal);
      sui::buildBoard(surface, model);
      renderBoardDigits(device);
      break;
    }
    case sk::Screen::Result:
    case sk::Screen::HowTo: {
      sui::ResultModel model;
      model.diff = activeDiff;
      model.elapsedMs = game.elapsedMs;
      model.newBest = newBest;
      model.pct = lastPercentile;
      sui::buildResult(surface, model);
      break;
    }
  }

  const auto labels = mappedInput.mapLabels("Back", "", "", "");
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);

  const HalDisplay::RefreshMode mode = nextRefreshFull ? HalDisplay::FULL_REFRESH : HalDisplay::FAST_REFRESH;
  nextRefreshFull = false;
  renderer.displayBuffer(mode);
}
