#pragma once
// VIAGGIATORE (Travel Checklist) Activity for reTerminal Sticky Mod.
// Registered inside Applicazioni submenu (src/apps_local/Shelf.cpp).

#include <memory>

#include "../../activities/Activity.h"
#include "ViaggiatoreCore.h"
#include "ViaggiatoreScreens.h"

class ViaggiatoreActivity final : public Activity {
 public:
  ViaggiatoreActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("Viaggiatore", renderer, mappedInput) {}
  ~ViaggiatoreActivity() override = default;

  static std::unique_ptr<Activity> create(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool handleHomeGesture() override;

 private:
  void recompute();
  void persistAndRefresh(bool fullRefresh);
  void handleScreen1Tap(int x, int y);
  void handleScreen2Tap(int x, int y);
  void handleScreen2LongPress(int x, int y);

  viaggiatore::State state{};
  viaggiatore::ChecklistResult checklist{};
  viaggiatore::LayoutPlan plan{};
  viaggiatore_ui::Overlay overlay = viaggiatore_ui::Overlay::None;

  // Long-press tracking for bidirectional override on Screen 2 (~600 ms)
  bool holdActive = false;
  bool holdFired = false;
  unsigned long holdStartMs = 0;
  int holdX = 0;
  int holdY = 0;

  // Refresh cadence for SSD2677
  bool nextRefreshFull = true;
  int fastRefreshCount = 0;
};
