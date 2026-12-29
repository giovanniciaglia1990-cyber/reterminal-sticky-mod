#include "CrittofraseActivity.h"

#include <HalDisplay.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>

#include <cstdio>

#include "../../components/UITheme.h"
#include "../Shelf.h"
#include "../ui/ToyboxFonts.h"
#include "../ui/ToyboxTheme.h"

namespace {

namespace fui = freeink::ui;
namespace cf = crittofrase;
namespace cfui = crittofraseui;

constexpr char kStatsPath[] = "/.crosspoint/crittofrase.cfg";
constexpr int kFullRefreshEvery = 10;

uint32_t seedNow(uint32_t counter) {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  return static_cast<uint32_t>(millis()) ^ (counter * 2654435761u);
#else
  return 0x12345678u ^ (counter * 2654435761u);
#endif
}

}  // namespace

std::unique_ptr<Activity> CrittofraseActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return makeUniqueNoThrow<CrittofraseActivity>(renderer, mappedInput);
}

void CrittofraseActivity::onEnter() {
  Activity::onEnter();
  toybox::ensureFonts(renderer);
  renderer.setOrientation(GfxRenderer::Orientation::Portrait);
  loadStats();
  game_.openMenu();
  interactionsReady_ = false;
  refresh(true);
}

void CrittofraseActivity::onExit() {
  saveStats();
  Activity::onExit();
}

void CrittofraseActivity::loadStats() {
  if (!Storage.exists(kStatsPath)) return;
  char buf[1024] = {};
  if (Storage.readFileToBuffer(kStatsPath, buf, sizeof(buf)) == 0) return;
  cf::unpackStats(buf, game_.stats());

  // Pulizia una tantum richiesta dall'utente: rimuove il primo record Standard da 28%.
  constexpr char kPruneMarker[] = "/.crosspoint/crittofrase_prune28.done";
  if (!Storage.exists(kPruneMarker)) {
    auto& st = game_.stats();
    constexpr int kStd = static_cast<int>(cf::Difficulty::Standard);
    if (st.recordCount[kStd] > 0 && st.records[kStd][0].discoveredPct == 28) {
      for (int i = 1; i < st.recordCount[kStd]; ++i) {
        st.records[kStd][i - 1] = st.records[kStd][i];
      }
      --st.recordCount[kStd];
      st.records[kStd][st.recordCount[kStd]] = cf::RecordEntry{};
      saveStats();
    }
    Storage.writeFile(kPruneMarker, String("1"));
  }
}

void CrittofraseActivity::saveStats() {
  char buf[1024] = {};
  const size_t n = cf::packStats(game_.stats(), buf, sizeof(buf));
  if (n == 0) return;
  Storage.writeFile(kStatsPath, String(buf));
}

void CrittofraseActivity::refresh(bool full) {
  if (full || fastRefreshCount_ >= kFullRefreshEvery) {
    nextRefreshFull_ = true;
    fastRefreshCount_ = 0;
  } else {
    nextRefreshFull_ = false;
    ++fastRefreshCount_;
  }
  requestUpdate();
}

void CrittofraseActivity::activateEndOption(int option) {
  switch (option) {
    case 0:  // Nuova Partita (stessa difficolta)
      game_.startFromMenu(seedNow(++rngCounter_));
      saveStats();
      refresh(true);
      return;
    case 1:  // Cambia Difficolta
      game_.openMenu();
      refresh(true);
      return;
    case 2:  // Esci
    default:
      saveStats();
      shelf::leave(renderer, mappedInput);
      return;
  }
}

void CrittofraseActivity::activateFocused() {
  switch (game_.phase()) {
    case cf::Phase::Menu:
      if (game_.menuFocus() == 3) {
        game_.openRecords(game_.menuSelection());
        refresh(true);
      } else {
        game_.startFromMenu(seedNow(++rngCounter_));
        saveStats();
        refresh(true);
      }
      return;
    case cf::Phase::Records:
      game_.openMenu();
      refresh(true);
      return;
    case cf::Phase::Exploration: {
      const int row = game_.cursorRow();
      if (row == -1) {
        game_.unlockCategory();
        refresh(false);
        return;
      }
      if (row == 4) {
        game_.enterAllIn();
        refresh(game_.phase() == cf::Phase::Victory);
        return;
      }
      const char ch = game_.focusedLetter();
      if (ch != 0) {
        const auto outcome = game_.guessLetter(ch);
        if (outcome == cf::GuessOutcome::Won || outcome == cf::GuessOutcome::Lost) {
          saveStats();
          refresh(true);
        } else {
          refresh(false);
        }
      }
      return;
    }
    case cf::Phase::AllIn: {
      const int row = game_.cursorRow();
      if (row == 4) {
        const int col = game_.cursorCol();
        if (col == 0) {
          game_.backspaceAllIn();
          refresh(false);
        } else if (col == 1) {
          const bool won = game_.submitAllIn();
          if (won || game_.phase() == cf::Phase::GameOver) {
            saveStats();
            refresh(true);
          } else {
            refresh(false);
          }
        } else {
          game_.cancelAllIn();
          refresh(false);
        }
        return;
      }
      const char ch = game_.focusedLetter();
      if (ch != 0) {
        game_.typeAllInLetter(ch);
        refresh(false);
      }
      return;
    }
    case cf::Phase::Victory:
    case cf::Phase::GameOver:
      activateEndOption(game_.endMenuSelection());
      return;
  }
}

void CrittofraseActivity::routeAction(const fui::ActionEvent& event, int tapX, int tapY) {
  switch (event.action) {
    case cfui::ActionMenuDifficulty: {
      const int idx = static_cast<int>(event.value);
      game_.setMenuSelection(idx);
      refresh(false);
      return;
    }
    case cfui::ActionOpenRecords:
      game_.openRecords(game_.menuSelection());
      refresh(true);
      return;
    case cfui::ActionRecordsTab:
      game_.setRecordsTab(static_cast<int>(event.value));
      refresh(false);
      return;
    case cfui::ActionRecordsClose:
      game_.openMenu();
      refresh(true);
      return;
    case cfui::ActionMenuStart:
      game_.startFromMenu(seedNow(++rngCounter_));
      saveStats();
      refresh(true);
      return;
    case cfui::ActionHeaderUnlock:
      game_.setCursor(-1, 0);
      game_.unlockCategory();
      refresh(false);
      return;
    case cfui::ActionKey: {
      const char ch = cfui::keyAt(layout_, tapX, tapY);
      if (ch == 0) return;
      if (game_.phase() == cf::Phase::Exploration) {
        const auto outcome = game_.guessLetter(ch);
        if (outcome == cf::GuessOutcome::Won || outcome == cf::GuessOutcome::Lost) {
          saveStats();
          refresh(true);
        } else {
          refresh(false);
        }
      } else if (game_.phase() == cf::Phase::AllIn) {
        game_.typeAllInLetter(ch);
        refresh(false);
      }
      return;
    }
    case cfui::ActionBoardCell: {
      const int cellIdx = cfui::boardCellAt(layout_, tapX, tapY);
      if (cellIdx >= 0) {
        game_.setAllInCursor(cellIdx);
        refresh(false);
      }
      return;
    }
    case cfui::ActionEnterAllIn:
      game_.enterAllIn();
      refresh(game_.phase() == cf::Phase::Victory);
      return;
    case cfui::ActionAllInBackspace:
      game_.backspaceAllIn();
      refresh(false);
      return;
    case cfui::ActionAllInSubmit: {
      const bool won = game_.submitAllIn();
      if (won || game_.phase() == cf::Phase::GameOver) {
        saveStats();
        refresh(true);
      } else {
        refresh(false);
      }
      return;
    }
    case cfui::ActionAllInCancel:
      game_.cancelAllIn();
      refresh(false);
      return;
    case cfui::ActionEndMenu:
      activateEndOption(static_cast<int>(event.value));
      return;
    default:
      return;
  }
}

void CrittofraseActivity::loop() {
  // Global Back handling
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    if (game_.phase() == cf::Phase::AllIn) {
      game_.cancelAllIn();
      refresh(false);
      return;
    }
    if (game_.phase() == cf::Phase::Records) {
      game_.openMenu();
      refresh(true);
      return;
    }
    saveStats();
    shelf::leave(renderer, mappedInput);
    return;
  }

  // D-Pad / button navigation
  if (mappedInput.wasReleased(MappedInputManager::Button::Up)) {
    if (game_.phase() == cf::Phase::Menu) {
      game_.moveMenuFocus(-1);
    } else if (game_.phase() == cf::Phase::Records) {
      game_.moveRecordsTab(-1);
    } else if (game_.phase() == cf::Phase::Victory || game_.phase() == cf::Phase::GameOver) {
      game_.moveEndMenu(-1);
    } else {
      game_.moveCursor(-1, 0);
    }
    refresh(false);
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Down)) {
    if (game_.phase() == cf::Phase::Menu) {
      game_.moveMenuFocus(1);
    } else if (game_.phase() == cf::Phase::Records) {
      game_.moveRecordsTab(1);
    } else if (game_.phase() == cf::Phase::Victory || game_.phase() == cf::Phase::GameOver) {
      game_.moveEndMenu(1);
    } else {
      game_.moveCursor(1, 0);
    }
    refresh(false);
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Left)) {
    if (game_.phase() == cf::Phase::Records) {
      game_.moveRecordsTab(-1);
      refresh(false);
      return;
    }
    if (game_.phase() == cf::Phase::Exploration || game_.phase() == cf::Phase::AllIn) {
      game_.moveCursor(0, -1);
      refresh(false);
      return;
    }
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Right)) {
    if (game_.phase() == cf::Phase::Records) {
      game_.moveRecordsTab(1);
      refresh(false);
      return;
    }
    if (game_.phase() == cf::Phase::Exploration || game_.phase() == cf::Phase::AllIn) {
      game_.moveCursor(0, 1);
      refresh(false);
      return;
    }
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    activateFocused();
    return;
  }

  // Touch routing
  int tapX = 0;
  int tapY = 0;
  if (!mappedInput.wasScreenTapped(tapX, tapY)) return;
  if (!interactionsReady_) return;

  fui::InputSnapshot input{};
  input.touchReleased = true;
  input.touchX = static_cast<int16_t>(tapX);
  input.touchY = static_cast<int16_t>(tapY);
  const fui::ActionEvent event = interactions_.route(input);
  if (event.action != 0) {
    routeAction(event, tapX, tapY);
  }
}

void CrittofraseActivity::render(RenderLock&&) {
  renderer.clearScreen();
  // Fine 1-bit serif cuts (11pt regular / 14pt regular / 16pt bold): crisp, thin strokes, full Italian accents.
  const toybox::Faces faces{toybox::kReadingSmallFontId, toybox::kReadingFontId, toybox::kReadingBoldFontId};
  fui::GfxRendererTarget target = toybox::makeTarget(renderer, faces);
  const fui::InputSnapshot noInput{};
  interactionsReady_ = false;
  toybox::Frame frame(target, target.deviceContext(), noInput, interactions_);
  toybox::Screen screen(frame);

  switch (game_.phase()) {
    case cf::Phase::Menu:
      layout_ = cfui::buildMenu(screen, game_);
      break;
    case cf::Phase::Records:
      layout_ = cfui::buildRecords(screen, game_);
      break;
    case cf::Phase::Exploration:
    case cf::Phase::AllIn:
      layout_ = cfui::buildGame(screen, game_);
      break;
    case cf::Phase::Victory:
    case cf::Phase::GameOver:
      layout_ = cfui::buildEnd(screen, game_);
      break;
  }

  interactionsReady_ = true;
  toybox::reportOverflow(interactions_, "Crittofrase");

  if (nextRefreshFull_) {
    nextRefreshFull_ = false;
    renderer.displayBuffer(HalDisplay::RefreshMode::FULL_REFRESH);
  } else {
    renderer.displayBuffer(HalDisplay::RefreshMode::FAST_REFRESH);
  }
}
