#pragma once

#include <memory>

#include "../../activities/Activity.h"
#include "../ui/ToyboxScreen.h"
#include "CrittofraseCore.h"
#include "CrittofraseScreens.h"

class CrittofraseActivity final : public Activity {
 public:
  CrittofraseActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("Crittofrase", renderer, mappedInput) {}
  ~CrittofraseActivity() override = default;

  static std::unique_ptr<Activity> create(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  void loadStats();
  void saveStats();
  void activateFocused();
  void activateEndOption(int option);
  void routeAction(const freeink::ui::ActionEvent& event, int tapX, int tapY);
  void refresh(bool full = false);

  crittofrase::Game game_;
  crittofraseui::ScreenLayout layout_{};
  toybox::Interactions interactions_{};
  bool interactionsReady_ = false;
  bool nextRefreshFull_ = true;
  int fastRefreshCount_ = 0;
  uint32_t rngCounter_ = 0;
};
