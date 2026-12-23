#include "ViaggiatoreActivity.h"

#include <HalDisplay.h>
#include <HalHaptics.h>
#include <Logging.h>
#include <Memory.h>

#include "../../CrossPointSettings.h"
#include "../Shelf.h"
#include "ViaggiatoreCatalog.h"
#include "ViaggiatoreState.h"

namespace vc = viaggiatore;
namespace vu = viaggiatore_ui;

namespace {
constexpr unsigned long kLongPressMs = 600;
constexpr int kFullRefreshEvery = 12;
}  // namespace

std::unique_ptr<Activity> ViaggiatoreActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return makeUniqueNoThrow<ViaggiatoreActivity>(renderer, mappedInput);
}

void ViaggiatoreActivity::onEnter() {
  Activity::onEnter();
  renderer.setOrientation(GfxRenderer::Orientation::Portrait);
  viaggiatore_catalog::ensureDefaultCatalogOnSd();
  viaggiatore_state::loadState(state);
  overlay = vu::Overlay::None;
  holdActive = false;
  holdFired = false;
  recompute();
  nextRefreshFull = true;
  fastRefreshCount = 0;
  requestUpdate();
}

void ViaggiatoreActivity::onExit() {
  viaggiatore_state::saveState(state);
  viaggiatore_state::updateStandbyStatus(state, checklist);
  Activity::onExit();
}

bool ViaggiatoreActivity::handleHomeGesture() {
  viaggiatore_state::saveState(state);
  viaggiatore_state::updateStandbyStatus(state, checklist);
  return false;
}

void ViaggiatoreActivity::recompute() {
  vc::computeChecklist(state, checklist);
  vc::buildLayoutPlan(state, checklist, plan);
  if (state.page < 0) state.page = 0;
  if (state.page >= plan.pageCount) state.page = plan.pageCount - 1;
  viaggiatore_state::updateStandbyStatus(state, checklist);
}

void ViaggiatoreActivity::persistAndRefresh(const bool fullRefresh) {
  recompute();
  viaggiatore_state::saveState(state);
  if (fullRefresh || fastRefreshCount >= kFullRefreshEvery) {
    nextRefreshFull = true;
    fastRefreshCount = 0;
  } else {
    nextRefreshFull = false;
    ++fastRefreshCount;
  }
  requestUpdate();
}

void ViaggiatoreActivity::loop() {
  // Global Back swipe (left->right)
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    if (overlay != vu::Overlay::None) {
      overlay = vu::Overlay::None;
      persistAndRefresh(true);
      return;
    }
    if (state.screen == 2) {
      state.screen = 1;
      persistAndRefresh(true);
      return;
    }
    viaggiatore_state::saveState(state);
    shelf::leave(renderer, mappedInput);
    return;
  }

  // Physical buttons (GPIO4 = Confirm/Power short, GPIO5 = Up, GPIO6 = Down)
  if (overlay == vu::Overlay::None) {
    if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
      if (state.screen == 1) {
        overlay = vu::Overlay::ResetS1;
        nextRefreshFull = false;
        requestUpdate();
        return;
      }
      // On Screen 2: manual FULL_REFRESH to clear e-ink ghosting
      nextRefreshFull = true;
      fastRefreshCount = 0;
      requestUpdate();
      return;
    }
    if (state.screen == 2) {
      if (mappedInput.wasReleased(MappedInputManager::Button::Up)) {
        if (state.page > 0) {
          --state.page;
          persistAndRefresh(false);
        }
        return;
      }
      if (mappedInput.wasReleased(MappedInputManager::Button::Down)) {
        if (state.page + 1 < plan.pageCount) {
          ++state.page;
          persistAndRefresh(false);
        }
        return;
      }
    }
  }

  // Long-press detection (~600 ms) on Screen 2 included rows -> move to Excluded [RIMOSSO]
  if (state.screen == 2 && overlay == vu::Overlay::None && mappedInput.hasTouch()) {
    int tx = 0;
    int ty = 0;
    if (mappedInput.isScreenTouchHeld(tx, ty)) {
      if (!holdActive) {
        holdActive = true;
        holdFired = false;
        holdStartMs = millis();
        holdX = tx;
        holdY = ty;
      } else if (!holdFired) {
        const int dx = tx - holdX;
        const int dy = ty - holdY;
        if (dx * dx + dy * dy > 24 * 24) {
          // Moved too far (probably swipe): cancel long-press
          holdFired = true;
        } else if (millis() - holdStartMs >= kLongPressMs) {
          holdFired = true;
          handleScreen2LongPress(holdX, holdY);
          return;
        }
      }
    } else {
      holdActive = false;
    }
  } else {
    holdActive = false;
  }

  // Short tap routing
  int tapX = 0;
  int tapY = 0;
  if (!mappedInput.wasScreenTapped(tapX, tapY)) return;

  if (holdFired) {
    holdFired = false;
    return;
  }

  if (overlay == vu::Overlay::ResetS2) {
    if (vu::kOvS2BtnChecks.contains(tapX, tapY)) {
      vc::resetChecksOnly(state);
      overlay = vu::Overlay::None;
      persistAndRefresh(true);
    } else if (vu::kOvS2BtnAll.contains(tapX, tapY)) {
      vc::resetAll(state);
      overlay = vu::Overlay::None;
      persistAndRefresh(true);
    } else if (vu::kOvS2BtnCancel.contains(tapX, tapY) || !vu::kOvS2Card.contains(tapX, tapY)) {
      overlay = vu::Overlay::None;
      nextRefreshFull = true;
      requestUpdate();
    }
    return;
  }

  if (overlay == vu::Overlay::ResetS1) {
    if (vu::kOvS1BtnConfirm.contains(tapX, tapY)) {
      vc::resetVarsOnly(state);
      overlay = vu::Overlay::None;
      persistAndRefresh(true);
    } else if (vu::kOvS1BtnCancel.contains(tapX, tapY) || !vu::kOvS1Card.contains(tapX, tapY)) {
      overlay = vu::Overlay::None;
      nextRefreshFull = true;
      requestUpdate();
    }
    return;
  }

  if (state.screen == 1) {
    handleScreen1Tap(tapX, tapY);
  } else {
    handleScreen2Tap(tapX, tapY);
  }
}

void ViaggiatoreActivity::handleScreen1Tap(int x, int y) {
  if (vu::kS1DaysMinus.contains(x, y)) {
    vc::stepDays(state.vars, -1);
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1DaysPlus.contains(x, y)) {
    vc::stepDays(state.vars, +1);
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1TMinMinus.contains(x, y)) {
    vc::stepTempMin(state.vars, -5);
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1TMinPlus.contains(x, y)) {
    vc::stepTempMin(state.vars, +5);
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1TMaxMinus.contains(x, y)) {
    vc::stepTempMax(state.vars, -5);
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1TMaxPlus.contains(x, y)) {
    vc::stepTempMax(state.vars, +5);
    persistAndRefresh(false);
    return;
  }

  for (int i = 0; i < 3; ++i) {
    if (vu::kS1PlaceBtn[i].contains(x, y)) {
      vc::setPlace(state.vars, static_cast<vc::Place>(i));
      persistAndRefresh(false);
      return;
    }
  }
  for (int i = 0; i < 4; ++i) {
    if (vu::kS1TransBtn[i].contains(x, y)) {
      state.vars.transport = static_cast<vc::Transport>(i);
      persistAndRefresh(false);
      return;
    }
  }

  if (vu::kS1OptWasher.contains(x, y)) {
    vc::toggleWasher(state.vars);
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1OptAbroad.contains(x, y)) {
    state.vars.abroad = !state.vars.abroad;
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1OptWorkEvent.contains(x, y)) {
    state.vars.workEvent = !state.vars.workEvent;
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1OptWorkPc.contains(x, y)) {
    state.vars.workPc = !state.vars.workPc;
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1OptBeach.contains(x, y)) {
    state.vars.beach = !state.vars.beach;
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1OptSport.contains(x, y)) {
    state.vars.sport = !state.vars.sport;
    persistAndRefresh(false);
    return;
  }

  if (vu::kS1WeatherBtn[0].contains(x, y)) {
    state.vars.weather.sun = !state.vars.weather.sun;
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1WeatherBtn[1].contains(x, y)) {
    state.vars.weather.rain = !state.vars.weather.rain;
    persistAndRefresh(false);
    return;
  }
  if (vu::kS1WeatherBtn[2].contains(x, y)) {
    state.vars.weather.windCold = !state.vars.weather.windCold;
    persistAndRefresh(false);
    return;
  }

  if (vu::kS1DoorBtn.contains(x, y)) {
    state.screen = 2;
    state.page = 0;
    persistAndRefresh(true);
    return;
  }
}

void ViaggiatoreActivity::handleScreen2Tap(int x, int y) {
  if (vu::kS2BackBtn.contains(x, y)) {
    state.screen = 1;
    persistAndRefresh(true);
    return;
  }
  if (vu::kS2OnlyMissingBtn.contains(x, y)) {
    state.onlyMissing = !state.onlyMissing;
    state.page = 0;
    persistAndRefresh(true);
    return;
  }
  if (vu::kS2ResetBtn.contains(x, y)) {
    overlay = vu::Overlay::ResetS2;
    nextRefreshFull = false;
    requestUpdate();
    return;
  }
  if (vu::kS2PrevBtn.contains(x, y)) {
    if (state.page > 0) {
      --state.page;
      persistAndRefresh(false);
    }
    return;
  }
  if (vu::kS2NextBtn.contains(x, y)) {
    if (state.page + 1 < plan.pageCount) {
      ++state.page;
      persistAndRefresh(false);
    }
    return;
  }

  const int rowIdx = vu::hitTestS2Row(state.vars, plan, state.page, x, y);
  if (rowIdx < 0) return;

  const vc::PageRow& row = plan.rows[rowIdx];
  switch (row.kind) {
    case vc::RowKind::BeautyToggle:
      state.beautyExpanded = !state.beautyExpanded;
      persistAndRefresh(true);
      break;
    case vc::RowKind::ItemRow:
    case vc::RowKind::BeautyChildRow:
      vc::toggleItemChecked(state, checklist.included[row.index].catalogIndex);
      persistAndRefresh(false);
      break;
    case vc::RowKind::ExitRow:
      vc::toggleExitChecked(state, row.index);
      persistAndRefresh(false);
      break;
    case vc::RowKind::ExcludedRow:
      vc::forceIncludeItem(state, checklist.excluded[row.index].catalogIndex);
      persistAndRefresh(false);
      break;
    default:
      break;
  }
}

void ViaggiatoreActivity::handleScreen2LongPress(int x, int y) {
  const int rowIdx = vu::hitTestS2Row(state.vars, plan, state.page, x, y);
  if (rowIdx < 0) return;

  const vc::PageRow& row = plan.rows[rowIdx];
  if (row.kind == vc::RowKind::ItemRow || row.kind == vc::RowKind::BeautyChildRow) {
    vc::forceExcludeItem(state, checklist.included[row.index].catalogIndex);
    HalHaptics::longPress(SETTINGS.vibration != CrossPointSettings::VIBRATION_OFF, SETTINGS.hapticIntensity);
    persistAndRefresh(true);
  }
}

void ViaggiatoreActivity::render(RenderLock&&) {
  if (state.screen == 1) {
    vu::renderScreen1(renderer, state, checklist);
  } else {
    vu::renderScreen2(renderer, state, checklist, plan, state.page);
  }

  if (overlay == vu::Overlay::ResetS2) {
    vu::renderOverlayResetS2(renderer);
  } else if (overlay == vu::Overlay::ResetS1) {
    vu::renderOverlayResetS1(renderer);
  }

  renderer.displayBuffer(nextRefreshFull ? HalDisplay::FULL_REFRESH : HalDisplay::FAST_REFRESH);
  nextRefreshFull = false;
}
