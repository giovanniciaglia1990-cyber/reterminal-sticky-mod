#include "ChitarraActivity.h"

#include <HalDisplay.h>
#include <Logging.h>
#include <Memory.h>
#include <WiFi.h>

#include <cstdio>

#include "../../WifiCredentialStore.h"
#include "../../network/CrossPointWebServer.h"
#include "../Shelf.h"
#include "../ui/ToyboxFonts.h"
#include "ChitarraPrefs.h"

namespace cc = chitarra;
namespace cu = chitarra_ui;

namespace {
constexpr int kFullRefreshEvery = 12;

struct MeasureCtx {
  const GfxRenderer* renderer = nullptr;
  int fontId = 0;
};

int measureWithRenderer(const char* text, void* ctx) {
  const auto* m = static_cast<const MeasureCtx*>(ctx);
  if (!m || !m->renderer || !text) return 0;
  return m->renderer->getTextWidth(m->fontId, text, EpdFontFamily::REGULAR);
}
}  // namespace

ChitarraActivity::~ChitarraActivity() { stopSyncServer(); }

std::unique_ptr<Activity> ChitarraActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return makeUniqueNoThrow<ChitarraActivity>(renderer, mappedInput);
}

void ChitarraActivity::onEnter() {
  Activity::onEnter();
  renderer.setOrientation(GfxRenderer::Orientation::Portrait);
  toybox::ensureFonts(renderer);
  screen = cu::Screen::Home;
  homePage = 0;
  activeSongIdx = -1;
  chitarra_io::setStandbyInfo(false, "", "");
  reloadLibrary();
  requestRender(true);
}

void ChitarraActivity::onExit() {
  stopSyncServer();
  if (activeSongIdx >= 0 && song.id[0] != '\0') {
    chitarra_io::saveSongPrefs(song.id, prefs);
  }
  Activity::onExit();
}

bool ChitarraActivity::handleHomeGesture() {
  stopSyncServer();
  if (activeSongIdx >= 0 && song.id[0] != '\0') {
    chitarra_io::saveSongPrefs(song.id, prefs);
  }
  return false;
}

void ChitarraActivity::reloadLibrary() {
  songCount = chitarra_io::scanSongs(songs, cc::kMaxSongs);
  cu::buildHomePlan(songs, songCount, homePlan);
  if (homePage >= homePlan.pageCount) homePage = homePlan.pageCount - 1;
  if (homePage < 0) homePage = 0;
}

void ChitarraActivity::rewrapSong() {
  const int fontId = cu::fontIdFor(prefs.font, prefs.size);
  MeasureCtx m{&renderer, fontId};
  cc::wrapLyricsWithHangingIndent(song, cc::kTextContentW, cc::kHangingIndentPx, measureWithRenderer, &m, wrapped);
  layout = cu::computeSongLayout(renderer, song, prefs, wrapped.count);
  if (textPage >= layout.textPageCount) textPage = layout.textPageCount - 1;
  if (textPage < 0) textPage = 0;
  if (chordPage >= layout.chordPageCount) chordPage = layout.chordPageCount - 1;
  if (chordPage < 0) chordPage = 0;
}

void ChitarraActivity::openSong(int index) {
  if (index < 0 || index >= songCount) return;
  if (!chitarra_io::loadSongFile(songs[index].path, songs[index].id, song)) return;
  activeSongIdx = index;
  chitarra_io::loadSongPrefs(song.id, prefs);
  textPage = 0;
  chordPage = 0;
  rewrapSong();
  chitarra_io::setStandbyInfo(true, song.title, song.artist);
  screen = cu::Screen::Song;
  requestRender(true);
}

void ChitarraActivity::requestRender(bool full, bool textOnly, bool rightOnly) {
  if (full || fastCount >= kFullRefreshEvery) {
    nextFull = true;
    nextTextOnly = false;
    nextRightOnly = false;
    fastCount = 0;
  } else {
    nextFull = false;
    nextTextOnly = textOnly;
    nextRightOnly = rightOnly;
    ++fastCount;
  }
  requestUpdate();
}

void ChitarraActivity::startSyncServer() {
  chitarra_io::ensureSongsDir();
  syncActive = true;
  std::snprintf(syncStatus, sizeof(syncStatus), "Wi-Fi locale attivo (Opzione A)");
  std::snprintf(syncIp, sizeof(syncIp), "192.168.4.1");

  WiFi.mode(WIFI_STA);
  WIFI_STORE.loadFromFile();
  const auto ssid = WIFI_STORE.getLastConnectedSsid();
  if (!ssid.empty()) {
    const auto cred = WIFI_STORE.findCredential(ssid);
    if (cred) {
      WiFi.begin(cred->ssid.c_str(), cred->password.c_str());
      const unsigned long start = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - start < 5000) {
        delay(50);
      }
    }
  }
  if (WiFi.status() == WL_CONNECTED) {
    std::snprintf(syncIp, sizeof(syncIp), "%s", WiFi.localIP().toString().c_str());
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP("CrossPoint-Chitarra");
    std::snprintf(syncIp, sizeof(syncIp), "%s", WiFi.softAPIP().toString().c_str());
    std::snprintf(syncStatus, sizeof(syncStatus), "AP: CrossPoint-Chitarra");
  }

  webServer = makeUniqueNoThrow<CrossPointWebServer>(CrossPointWebServer::Surface::Full);
  if (webServer) {
    webServer->begin();
  }
}

void ChitarraActivity::stopSyncServer() {
  if (!syncActive) return;
  syncActive = false;
  if (webServer) {
    webServer->stop();
    webServer.reset();
  }
  WiFi.disconnect(true);
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
}

void ChitarraActivity::loop() {
  if (syncActive && webServer) {
    webServer->handleClient();
  }

  // Global Back swipe (left->right)
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    if (screen == cu::Screen::Sync) {
      stopSyncServer();
      reloadLibrary();
      screen = cu::Screen::Home;
      requestRender(true);
      return;
    }
    if (screen == cu::Screen::Settings) {
      chitarra_io::saveSongPrefs(song.id, prefs);
      rewrapSong();
      screen = cu::Screen::Song;
      requestRender(true);
      return;
    }
    if (screen == cu::Screen::Song) {
      chitarra_io::saveSongPrefs(song.id, prefs);
      chitarra_io::setStandbyInfo(false, "", "");
      screen = cu::Screen::Home;
      requestRender(true);
      return;
    }
    shelf::leave(renderer, mappedInput);
    return;
  }

  // Physical buttons
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    // POWER short = manual FULL_REFRESH
    requestRender(true);
    return;
  }
  if (screen == cu::Screen::Home) {
    if (mappedInput.wasReleased(MappedInputManager::Button::Up) && homePage > 0) {
      --homePage;
      requestRender(false);
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Down) && homePage + 1 < homePlan.pageCount) {
      ++homePage;
      requestRender(false);
      return;
    }
  } else if (screen == cu::Screen::Song) {
    if (mappedInput.wasReleased(MappedInputManager::Button::Up) && textPage > 0) {
      --textPage;
      requestRender(false, true, false);
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Down) && textPage + 1 < layout.textPageCount) {
      ++textPage;
      requestRender(false, true, false);
      return;
    }
  }

  int tapX = 0;
  int tapY = 0;
  if (!mappedInput.wasScreenTapped(tapX, tapY)) return;

  if (screen == cu::Screen::Home) {
    if (cu::kHomeSyncBtn.contains(tapX, tapY)) {
      startSyncServer();
      screen = cu::Screen::Sync;
      requestRender(true);
      return;
    }
    if (homePlan.pageCount > 1) {
      if (cu::kHomePrevBtn.contains(tapX, tapY) && homePage > 0) {
        --homePage;
        requestRender(false);
        return;
      }
      if (cu::kHomeNextBtn.contains(tapX, tapY) && homePage + 1 < homePlan.pageCount) {
        ++homePage;
        requestRender(false);
        return;
      }
    }
    // Hit-test song rows
    const int safeP = std::clamp(homePage, 0, homePlan.pageCount - 1);
    int curY = 86;
    for (int i = 0; i < homePlan.pageLen[safeP]; ++i) {
      const auto& row = homePlan.rows[homePlan.pageStart[safeP] + i];
      if (!row.isArtist && tapY >= curY && tapY < curY + row.h) {
        openSong(row.songIdx);
        return;
      }
      curY += row.h;
    }
    return;
  }

  if (screen == cu::Screen::Sync) {
    if (cu::kSyncCloseBtn.contains(tapX, tapY)) {
      stopSyncServer();
      reloadLibrary();
      screen = cu::Screen::Home;
      requestRender(true);
    }
    return;
  }

  if (screen == cu::Screen::Song) {
    if (cu::kRightInstBtn.contains(tapX, tapY)) {
      prefs.instrument =
          (prefs.instrument == cc::Instrument::Guitar) ? cc::Instrument::Ukulele : cc::Instrument::Guitar;
      chitarra_io::saveSongPrefs(song.id, prefs);
      requestRender(false, false, true);
      return;
    }
    if (cu::kRightGearBtn.contains(tapX, tapY)) {
      screen = cu::Screen::Settings;
      requestRender(true);
      return;
    }
    if (layout.showChordArrows) {
      if (cu::kRightUpBtn.contains(tapX, tapY) && chordPage > 0) {
        --chordPage;
        requestRender(false, false, true);
        return;
      }
      if (cu::kRightDownBtn.contains(tapX, tapY) && chordPage + 1 < layout.chordPageCount) {
        ++chordPage;
        requestRender(false, false, true);
        return;
      }
    }
    const int hitChord = cu::hitTestChordDiagram(song, layout, chordPage, tapX, tapY);
    if (hitChord >= 0) {
      prefs.cycleVoicing(song.uniqueChords[hitChord]);
      chitarra_io::saveSongPrefs(song.id, prefs);
      requestRender(false, false, true);
      return;
    }
    // Tap in center/right of text area (x >= 120) -> next page
    if (tapX >= 120 && tapX < cc::kLeftColW && tapY >= layout.textTopY) {
      if (textPage + 1 < layout.textPageCount) {
        ++textPage;
        requestRender(false, true, false);
      }
    }
    return;
  }

  if (screen == cu::Screen::Settings) {
    if (cu::kSetSizeMinus.contains(tapX, tapY) && prefs.size > 9) {
      --prefs.size;
      requestRender(false);
      return;
    }
    if (cu::kSetSizePlus.contains(tapX, tapY) && prefs.size < 18) {
      ++prefs.size;
      requestRender(false);
      return;
    }
    for (int i = 0; i < 4; ++i) {
      if (cu::kSetFontBtn[i].contains(tapX, tapY)) {
        prefs.font = static_cast<cc::FontChoice>(i);
        requestRender(false);
        return;
      }
    }
    if (cu::kSetKeyMinus.contains(tapX, tapY) && prefs.transpose > -6) {
      --prefs.transpose;
      requestRender(false);
      return;
    }
    if (cu::kSetKeyPlus.contains(tapX, tapY) && prefs.transpose < 6) {
      ++prefs.transpose;
      requestRender(false);
      return;
    }
    if (cu::kSetKeyVal.contains(tapX, tapY)) {
      prefs.transpose = 0;
      requestRender(false);
      return;
    }
    if (cu::kSetDoneBtn.contains(tapX, tapY)) {
      chitarra_io::saveSongPrefs(song.id, prefs);
      rewrapSong();
      screen = cu::Screen::Song;
      requestRender(true);
      return;
    }
  }
}

void ChitarraActivity::render(RenderLock&&) {
  if (screen == cu::Screen::Home) {
    cu::renderHome(renderer, homePlan, homePage, songCount);
  } else if (screen == cu::Screen::Song) {
    if (nextTextOnly) {
      cu::renderSongTextAreaOnly(renderer, wrapped, layout, textPage);
    } else if (nextRightOnly) {
      cu::renderRightChordColumn(renderer, song, prefs, layout, chordPage);
    } else {
      cu::renderSongFull(renderer, song, prefs, wrapped, layout, textPage, chordPage);
    }
  } else if (screen == cu::Screen::Settings) {
    cu::renderSettings(renderer, song, prefs);
  } else if (screen == cu::Screen::Sync) {
    cu::renderSync(renderer, syncStatus, syncIp, songCount);
  }

  renderer.displayBuffer(nextFull ? HalDisplay::FULL_REFRESH : HalDisplay::FAST_REFRESH);
  nextFull = false;
  nextTextOnly = false;
  nextRightOnly = false;
}
