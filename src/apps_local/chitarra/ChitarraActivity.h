#pragma once
// IL CANTATORE (Guitar / Ukulele Songbook) Activity for reTerminal Sticky Mod.
// Registered inside Applicazioni submenu (src/apps_local/Shelf.cpp).

#include <memory>

#include "../../activities/Activity.h"
#include "ChitarraCore.h"
#include "ChitarraScreens.h"

class CrossPointWebServer;

class ChitarraActivity final : public Activity {
 public:
  ChitarraActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("Chitarra", renderer, mappedInput) {}
  ~ChitarraActivity() override;

  static std::unique_ptr<Activity> create(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool handleHomeGesture() override;

 private:
  void reloadLibrary();
  void openSong(int index);
  void rewrapSong();
  void startSyncServer();
  void stopSyncServer();
  void requestRender(bool full, bool textOnly = false, bool rightOnly = false);

  chitarra_ui::Screen screen = chitarra_ui::Screen::Home;
  chitarra::SongSummary songs[chitarra::kMaxSongs]{};
  int songCount = 0;
  chitarra_ui::HomeListPlan homePlan{};
  int homePage = 0;

  int activeSongIdx = -1;
  chitarra::SongData song{};
  chitarra::SongPrefs prefs{};
  chitarra::WrappedLyrics wrapped{};
  chitarra_ui::SongLayout layout{};
  int textPage = 0;
  int chordPage = 0;

  // Refresh cadence for SSD2677
  bool nextFull = true;
  bool nextTextOnly = false;
  bool nextRightOnly = false;
  int fastCount = 0;

  // Wi-Fi Sync (Option A)
  std::unique_ptr<CrossPointWebServer> webServer;
  bool syncActive = false;
  char syncStatus[48] = "Avvio Wi-Fi...";
  char syncIp[24] = "192.168.4.1";
};
