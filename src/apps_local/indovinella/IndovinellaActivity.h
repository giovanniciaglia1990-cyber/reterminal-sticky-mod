#pragma once

#include <memory>

#include "../../activities/Activity.h"
#include "../ui/ToyboxScreen.h"
#include "IndovinellaCore.h"
#include "IndovinellaScreens.h"

class IndovinellaActivity final : public Activity {
 public:
  IndovinellaActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("Indovinella", renderer, mappedInput) {}
  ~IndovinellaActivity() override = default;

  static std::unique_ptr<Activity> create(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  void loadStats();
  void saveStats();
  void routeAction(const freeink::ui::ActionEvent& event, int tapX, int tapY);
  void refresh(bool full = false);

  indovinella::Game game_;
  indovinellaui::ScreenLayout layout_{};
  toybox::Interactions interactions_{};
  bool interactionsReady_ = false;
  bool nextRefreshFull_ = true;
  int fastRefreshCount_ = 0;
  uint32_t rngCounter_ = 0;
  uint32_t lastTickMs_ = 0;
  int idleTimerSec_ = 0;
};
