#include "IndovinellaActivity.h"

#include <HalDisplay.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>

#include <cstdio>

#include "../Shelf.h"
#include "../ui/ToyboxFonts.h"
#include "../ui/ToyboxTheme.h"

namespace {

namespace fui = freeink::ui;
namespace ind = indovinella;
namespace indui = indovinellaui;

constexpr char kStatsPath[] = "/.crosspoint/indovinella.cfg";
constexpr int kFullRefreshEvery = 10;

uint32_t nowMs() {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  return static_cast<uint32_t>(millis());
#else
  return 0;
#endif
}

uint32_t seedNow(uint32_t counter) { return nowMs() ^ (counter * 2654435761u) ^ 0x51A7C3E9u; }

}  // namespace

std::unique_ptr<Activity> IndovinellaActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return makeUniqueNoThrow<IndovinellaActivity>(renderer, mappedInput);
}

void IndovinellaActivity::onEnter() {
  Activity::onEnter();
  toybox::ensureFonts(renderer);
  renderer.setOrientation(GfxRenderer::Orientation::Portrait);
  loadStats();
  game_.openMenu();
  interactionsReady_ = false;
  lastTickMs_ = nowMs();
  idleTimerSec_ = 0;
  refresh(true);
}

void IndovinellaActivity::onExit() {
  saveStats();
  Activity::onExit();
}

void IndovinellaActivity::loadStats() {
  if (!Storage.exists(kStatsPath)) return;
  char buf[2048] = {};
  if (Storage.readFileToBuffer(kStatsPath, buf, sizeof(buf)) == 0) return;
  ind::unpackStats(buf, game_.stats());
}

void IndovinellaActivity::saveStats() {
  char buf[2048] = {};
  const size_t n = ind::packStats(game_.stats(), buf, sizeof(buf));
  if (n == 0) return;
  Storage.writeFile(kStatsPath, String(buf));
}

void IndovinellaActivity::refresh(bool full) {
  if (full || fastRefreshCount_ >= kFullRefreshEvery) {
    nextRefreshFull_ = true;
    fastRefreshCount_ = 0;
  } else {
    nextRefreshFull_ = false;
    ++fastRefreshCount_;
  }
  requestUpdate();
}

void IndovinellaActivity::routeAction(const fui::ActionEvent& event, int tapX, int tapY) {
  idleTimerSec_ = 0;
  switch (event.action) {
    case indui::ActionMenuDifficulty:
      game_.setDifficulty(static_cast<ind::Difficulty>(event.value));
      refresh(false);
      return;
    case indui::ActionMenuCategory:
      game_.setCategoryFilter(static_cast<ind::CategoryFilter>(event.value));
      refresh(false);
      return;
    case indui::ActionMenuArchive: {
      const auto tab = (event.value >= 0 && event.value < ind::kArchiveTabCount)
                           ? static_cast<ind::ArchiveTab>(event.value)
                           : ind::ArchiveTab::Residui;
      game_.openArchive(tab);
      refresh(true);
      return;
    }
    case indui::ActionMenuPlay:
      ++rngCounter_;
      lastTickMs_ = nowMs();
      if (game_.startPlay(seedNow(rngCounter_))) {
        refresh(true);
      }
      return;
    case indui::ActionOpenMenu:
      saveStats();
      game_.openMenu();
      refresh(true);
      return;
    case indui::ActionKeyboard: {
      const char ch = indui::keyAt(layout_, tapX, tapY);
      if (ch != 0) {
        game_.appendChar(ch);
        refresh(false);
      }
      return;
    }
    case indui::ActionSpace:
      game_.appendChar(' ');
      refresh(false);
      return;
    case indui::ActionBackspace:
      game_.backspace();
      refresh(false);
      return;
    case indui::ActionToggleKb:
      game_.toggleKeyboardMode();
      refresh(false);
      return;
    case indui::ActionHint:
      if (game_.revealNextHint()) {
        refresh(false);
      }
      return;
    case indui::ActionGiveUp: {
      const auto out = game_.giveUpOrSkip();
      saveStats();
      refresh(out == ind::SubmitOutcome::SprintFinished || game_.phase() == ind::Phase::Solution);
      return;
    }
    case indui::ActionSubmit: {
      const auto out = game_.submitAnswer();
      if (out == ind::SubmitOutcome::Correct || out == ind::SubmitOutcome::SprintFinished) {
        saveStats();
        refresh(true);
      } else if (out == ind::SubmitOutcome::Wrong) {
        refresh(false);
      }
      return;
    }
    case indui::ActionNextRiddle:
      ++rngCounter_;
      lastTickMs_ = nowMs();
      if (game_.nextRiddle(seedNow(rngCounter_))) {
        refresh(true);
      } else {
        game_.openMenu();
        refresh(true);
      }
      return;
    case indui::ActionArchiveClose:
      game_.openMenu();
      refresh(true);
      return;
    case indui::ActionArchiveTab:
      game_.setArchiveTab(static_cast<ind::ArchiveTab>(event.value));
      refresh(false);
      return;
    case indui::ActionTop10Diff:
      game_.setTop10Difficulty(static_cast<ind::Difficulty>(event.value));
      refresh(false);
      return;
    case indui::ActionResetSolved:
      if (!game_.resetConfirmPending()) {
        game_.setResetConfirmPending(true);
        refresh(false);
      } else {
        game_.resetSolvedProgress();
        saveStats();
        refresh(true);
      }
      return;
    default:
      return;
  }
}

void IndovinellaActivity::loop() {
  // Timed RIFLESSO 1-second ticker (refreshes e-ink every 5s when idle so touch stays snappy)
  if (game_.phase() == ind::Phase::Playing && game_.isTimedMode()) {
    const uint32_t now = nowMs();
    if (now - lastTickMs_ >= 1000u) {
      const uint32_t steps = (now - lastTickMs_) / 1000u;
      lastTickMs_ += steps * 1000u;
      for (uint32_t i = 0; i < steps && i < 10u; ++i) {
        game_.tickSecond();
        ++idleTimerSec_;
      }
      if (idleTimerSec_ >= 5) {
        idleTimerSec_ = 0;
        refresh(false);
      }
    }
  }

  // Global Back handling
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    if (game_.phase() == ind::Phase::Menu) {
      saveStats();
      shelf::leave(renderer, mappedInput);
      return;
    }
    saveStats();
    game_.openMenu();
    refresh(true);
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

void IndovinellaActivity::render(RenderLock&&) {
  renderer.clearScreen();

  // Menu/Archive/SprintSummary use pure Toybox Jersey; Playing/Solution bind Reading Serif 11 for prose.
  const bool proseScreen = (game_.phase() == ind::Phase::Playing || game_.phase() == ind::Phase::Solution);
  const toybox::Faces faces = proseScreen
                                  ? toybox::Faces{toybox::kTileFontId, toybox::kReadingSmallFontId, toybox::kUiFontId}
                                  : toybox::Faces{toybox::kTileFontId, toybox::kUiFontId, toybox::kDisplayFontId};

  fui::GfxRendererTarget target = toybox::makeTarget(renderer, faces);
  const fui::InputSnapshot noInput{};
  interactionsReady_ = false;
  toybox::Frame frame(target, target.deviceContext(), noInput, interactions_);
  toybox::Screen screen(frame);

  switch (game_.phase()) {
    case ind::Phase::Menu:
      layout_ = indui::buildMenu(screen, game_);
      break;
    case ind::Phase::Playing:
      layout_ = indui::buildPlaying(screen, game_);
      break;
    case ind::Phase::Solution:
      layout_ = indui::buildSolution(screen, game_);
      break;
    case ind::Phase::SprintSummary:
      layout_ = indui::buildSprintSummary(screen, game_);
      break;
    case ind::Phase::Archive:
      layout_ = indui::buildArchive(screen, game_);
      break;
  }

  interactionsReady_ = true;
  toybox::reportOverflow(interactions_, "Indovinella");

  if (nextRefreshFull_) {
    nextRefreshFull_ = false;
    renderer.displayBuffer(HalDisplay::RefreshMode::FULL_REFRESH);
  } else {
    renderer.displayBuffer(HalDisplay::RefreshMode::FAST_REFRESH);
  }
}
