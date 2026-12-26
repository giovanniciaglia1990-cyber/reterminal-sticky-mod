#include "SudokuActivity.h"

#include <ArduinoJson.h>
#include <HalDisplay.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <SecureHttpClient.h>
#include <TrustedTime.h>
#include <WiFi.h>
#include <esp_wifi.h>
#endif

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "../../fontIds.h"
#include "../Shelf.h"
#include "../ui/Toybox.h"
#include "../ui/ToyboxFonts.h"
#include "../ui/ToyboxTheme.h"
#if defined(ARDUINO_ARCH_ESP32)
#include "../../WifiCredentialStore.h"
#include "../../network/WifiPowerSaveGuard.h"
#endif

namespace sk = sudoku;
namespace ss = sudoku_sticky;
namespace sui = sudoku_sticky_ui;

namespace {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
constexpr char kLegacyStatePath[] = "/.crosspoint/sudoku_sticky.sav";
constexpr char kStateDir[] = "/sudoku";
constexpr char kStateJsonPath[] = "/sudoku/state.json";
constexpr char kSyncConfigPath[] = "/sudoku/sync_config.json";
constexpr int kLegacyStateVersion = 2;
constexpr int kLegacyStateBytes = 4096;
#endif
constexpr int kFullRefreshEvery = 12;

uint64_t nextUpdatedAt(const uint64_t prev) {
  const std::time_t now = std::time(nullptr);
  if (now >= 1700000000) {
    const uint64_t uNow = static_cast<uint64_t>(now);
    return uNow > prev ? uNow : (prev + 1);
  }
  return prev + 1;
}

void writeGridStrings(const sk::Game& g, char initialOut[82], char currentOut[82], char solutionOut[82]) {
  for (int c = 0; c < sk::kCells; ++c) {
    const uint8_t giv = g.puzzle.given[c] <= 9 ? g.puzzle.given[c] : 0;
    const uint8_t val = sk::valueAt(g, c);
    const uint8_t sol = g.puzzle.solution[c] <= 9 ? g.puzzle.solution[c] : 0;
    initialOut[c] = static_cast<char>('0' + giv);
    currentOut[c] = static_cast<char>('0' + (val <= 9 ? val : 0));
    solutionOut[c] = static_cast<char>('0' + sol);
  }
  initialOut[81] = '\0';
  currentOut[81] = '\0';
  solutionOut[81] = '\0';
}

bool parseSlotFromJson(const JsonObjectConst obj, const ss::Diff diff, sk::Game& outGame, uint32_t& outSeed) {
  const char* initStr = obj["initial_grid"] | "";
  const char* currStr = obj["current_grid"] | "";
  const char* solStr = obj["solution_grid"] | "";
  if (std::strlen(initStr) != sk::kCells || std::strlen(currStr) != sk::kCells) return false;

  sk::Game g{};
  g.puzzle.clues = 0;
  for (int c = 0; c < sk::kCells; ++c) {
    if (initStr[c] < '0' || initStr[c] > '9') return false;
    if (currStr[c] < '0' || currStr[c] > '9') return false;
    const uint8_t giv = static_cast<uint8_t>(initStr[c] - '0');
    const uint8_t cur = static_cast<uint8_t>(currStr[c] - '0');
    g.puzzle.given[c] = giv;
    if (giv != 0) ++g.puzzle.clues;
    g.entry[c] = (giv != 0) ? 0 : cur;
  }

  bool hasSol = (std::strlen(solStr) == sk::kCells);
  if (hasSol) {
    for (int c = 0; c < sk::kCells; ++c) {
      if (solStr[c] < '1' || solStr[c] > '9') {
        hasSol = false;
        break;
      }
      g.puzzle.solution[c] = static_cast<uint8_t>(solStr[c] - '0');
    }
  }
  if (!hasSol) {
    if (!ss::solveBacktrack(g.puzzle.given, g.puzzle.solution)) return false;
  }

  const JsonArrayConst notes = obj["notes_mask"].as<JsonArrayConst>();
  if (!notes.isNull()) {
    int idx = 0;
    for (JsonVariantConst v : notes) {
      if (idx >= sk::kCells) break;
      const uint32_t m = v.as<uint32_t>();
      g.note[idx++] = static_cast<sk::Mask>(m & sk::kAllDigits);
    }
  }

  g.puzzle.level = ss::coreLevelFor(diff);
  g.puzzle.hardest = sk::ceilingFor(g.puzzle.level);
  const uint32_t elapsedSec = obj["elapsed_seconds"] | 0u;
  g.elapsedMs = elapsedSec * 1000u;
  const char* st = obj["status"] | "playing";
  g.solvedFlag = (std::strcmp(st, "won") == 0 || std::strcmp(st, "solved") == 0 || sk::isSolved(g)) ? 1 : 0;

  outSeed = obj["seed"] | 0u;
  outGame = g;
  return true;
}

void writeSlotToJson(JsonObject dst, const sk::Game& g, const uint32_t seed, const bool active) {
  dst["active"] = active;
  dst["status"] = g.solvedFlag ? "won" : "playing";
  dst["seed"] = seed;
  dst["elapsed_seconds"] = g.elapsedMs / 1000u;
  char initBuf[82], currBuf[82], solBuf[82];
  writeGridStrings(g, initBuf, currBuf, solBuf);
  dst["initial_grid"] = initBuf;
  dst["current_grid"] = currBuf;
  dst["solution_grid"] = solBuf;
  JsonArray notes = dst["notes_mask"].to<JsonArray>();
  for (int c = 0; c < sk::kCells; ++c) {
    notes.add(static_cast<uint16_t>(g.note[c] & sk::kAllDigits));
  }
}
}  // namespace

std::unique_ptr<Activity> SudokuActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return makeUniqueNoThrow<SudokuActivity>(renderer, mappedInput);
}

void SudokuActivity::onEnter() {
  Activity::onEnter();
  toybox::ensureFonts(renderer);
  screen = sk::Screen::Menu;
  inputState = ss::InputState{};
  sessionBoardTouched = false;
  lastTickMs = millis();
  lastDisplayedSec = 0xFFFFFFFFu;
  rng = static_cast<uint32_t>(millis()) * 2654435761u + 1u;
  loadState();
  if (curHasGame() && curGame().solvedFlag == 0) {
    menuDiff = activeDiff;
  }
  nextRefreshFull = true;
  fastRefreshCount = 0;
  requestUpdate();
}

void SudokuActivity::onExit() {
  tickClock();
  cancelCarve();
  if (sessionBoardTouched || localDirty) {
    saveState(sessionBoardTouched);
  }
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

  const int idx = ss::diffIndex(diff);
  gameSeeds[idx] = rng;

  if (diff == ss::Diff::Extreme) {
    sk::Puzzle puzzle;
    sk::buildExtremePuzzle(puzzle, rng);
    sk::startGame(games[idx], puzzle);
    hasGameSlot[idx] = true;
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
  resultRecorded = curGame().solvedFlag != 0;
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
  if (screen != sk::Screen::Board || generating || curGame().solvedFlag != 0 || !curHasGame()) return;
  const uint32_t prevSec = curGame().elapsedMs / 1000u;
  curGame().elapsedMs += static_cast<uint32_t>(since);
  const uint32_t sec = curGame().elapsedMs / 1000u;
  if (sec != prevSec) {
    sessionBoardTouched = true;
  }

  if (inputState.showClock) {
    if (sec != lastDisplayedSec) {
      lastDisplayedSec = sec;
      requestFastOrFull(false);
    }
  }
}

void SudokuActivity::recordResult() {
  if (resultRecorded) return;
  resultRecorded = true;
  newBest = ss::recordSolve(records, activeDiff, curGame().elapsedMs);
  lastPercentile = ss::computePercentile(records, activeDiff, curGame().elapsedMs);
  saveState();
}

bool SudokuActivity::serializeStateJson(std::string& outJson) const {
  JsonDocument doc;
  doc["schema_version"] = 1;
  doc["updated_at"] = updatedAt;
  doc["device_id"] = "sticky";

  const int actIdx = ss::diffIndex(activeDiff);
  const sk::Game& actGame = games[actIdx];
  const bool actValid = hasGameSlot[actIdx];
  doc["status"] = !actValid ? "idle" : (actGame.solvedFlag ? "won" : "playing");
  doc["seed"] = gameSeeds[actIdx];
  doc["difficulty"] = ss::diffSyncKey(activeDiff);
  doc["elapsed_seconds"] = actValid ? (actGame.elapsedMs / 1000u) : 0u;

  char initBuf[82], currBuf[82], solBuf[82];
  writeGridStrings(actGame, initBuf, currBuf, solBuf);
  doc["initial_grid"] = initBuf;
  doc["current_grid"] = currBuf;
  doc["solution_grid"] = solBuf;

  JsonArray notes = doc["notes_mask"].to<JsonArray>();
  for (int c = 0; c < sk::kCells; ++c) {
    notes.add(static_cast<uint16_t>(actGame.note[c] & sk::kAllDigits));
  }

  JsonObject bestObj = doc["best_times"].to<JsonObject>();
  JsonObject solvedObj = doc["solved_counts"].to<JsonObject>();
  JsonObject histObj = doc["history"].to<JsonObject>();
  JsonObject slotsObj = doc["slots"].to<JsonObject>();

  for (int i = 0; i < ss::kDiffCount; ++i) {
    const ss::Diff d = static_cast<ss::Diff>(i);
    const char* key = ss::diffSyncKey(d);
    bestObj[key] = records.bestMs[i] / 1000u;
    solvedObj[key] = records.solved[i];

    JsonArray arr = histObj[key].to<JsonArray>();
    const int cnt = records.timeCount[i] > ss::kMaxSavedTimes ? ss::kMaxSavedTimes : records.timeCount[i];
    for (int j = 0; j < cnt; ++j) {
      arr.add(records.timesSec[i][j]);
    }

    if (hasGameSlot[i]) {
      JsonObject sObj = slotsObj[key].to<JsonObject>();
      writeSlotToJson(sObj, games[i], gameSeeds[i], true);
    }
  }

  doc["digit_font"] = static_cast<int>(digitFont);
  doc["menu_diff"] = ss::diffSyncKey(menuDiff);
  doc["local_dirty"] = localDirty;
  doc["last_synced_remote_ts"] = lastSyncedRemoteTs;

  outJson.clear();
  serializeJson(doc, outJson);
  return !outJson.empty();
}

bool SudokuActivity::applyStateJson(const std::string& jsonStr, const bool isRemoteMerge, const bool applyGameSlots,
                                    bool* outRecordsChanged, bool* outLocalHasExtra) {
  if (outRecordsChanged) *outRecordsChanged = false;
  if (outLocalHasExtra) *outLocalHasExtra = false;

  JsonDocument doc;
  if (deserializeJson(doc, jsonStr) != DeserializationError::Ok) return false;

  const uint64_t remoteUpdated = doc["updated_at"] | static_cast<uint64_t>(0);
  if (!isRemoteMerge) {
    if (remoteUpdated > 0) updatedAt = remoteUpdated;
    localDirty = doc["local_dirty"] | false;
    lastSyncedRemoteTs = doc["last_synced_remote_ts"] | static_cast<uint64_t>(0);
  } else if (applyGameSlots && remoteUpdated > updatedAt) {
    updatedAt = remoteUpdated;
  }

  // 1. Best times, solved counts e storico.
  const JsonObjectConst bestObj = doc["best_times"].as<JsonObjectConst>();
  const JsonObjectConst solvedObj = doc["solved_counts"].as<JsonObjectConst>();
  const JsonObjectConst histObj = doc["history"].as<JsonObjectConst>();

  if (isRemoteMerge) {
    // Heap allocation per non pesare sullo stack FreeRTOS.
    struct RemoteHistBuf {
      uint32_t hist[ss::kDiffCount][ss::kMaxSavedTimes] = {};
      uint16_t histCount[ss::kDiffCount] = {};
      uint32_t bestSec[ss::kDiffCount] = {};
      uint16_t solved[ss::kDiffCount] = {};
    };
    auto rbuf = makeUniqueNoThrow<RemoteHistBuf>();
    if (!rbuf) return false;

    for (int i = 0; i < ss::kDiffCount; ++i) {
      const ss::Diff d = static_cast<ss::Diff>(i);
      const char* key = ss::diffSyncKey(d);
      if (!bestObj.isNull()) {
        uint32_t bSec = bestObj[key] | 0u;
        if (bSec == 0 && i == 0) bSec = bestObj["easy"] | 0u;
        if (bSec == 0 && i == 1) bSec = bestObj["medium"] | 0u;
        rbuf->bestSec[i] = bSec;
      }
      if (!solvedObj.isNull()) {
        uint16_t s = solvedObj[key] | static_cast<uint16_t>(0);
        if (s == 0 && i == 0) s = solvedObj["easy"] | static_cast<uint16_t>(0);
        if (s == 0 && i == 1) s = solvedObj["medium"] | static_cast<uint16_t>(0);
        rbuf->solved[i] = s;
      }
      if (!histObj.isNull()) {
        JsonArrayConst arr = histObj[key].as<JsonArrayConst>();
        if (arr.isNull() && i == 0) arr = histObj["easy"].as<JsonArrayConst>();
        if (arr.isNull() && i == 1) arr = histObj["medium"].as<JsonArrayConst>();
        if (!arr.isNull()) {
          int cnt = 0;
          for (JsonVariantConst v : arr) {
            if (cnt >= ss::kMaxSavedTimes) break;
            const uint32_t sec = v.as<uint32_t>();
            if (sec > 0) rbuf->hist[i][cnt++] = sec;
          }
          rbuf->histCount[i] = static_cast<uint16_t>(cnt);
        }
      }
    }

    bool localExtra = false;
    const bool recChanged =
        ss::mergeRecordsData(records, rbuf->bestSec, rbuf->solved, rbuf->hist, rbuf->histCount, &localExtra);
    if (outRecordsChanged) *outRecordsChanged = recChanged;
    if (outLocalHasExtra) *outLocalHasExtra = localExtra;
  } else {
    for (int i = 0; i < ss::kDiffCount; ++i) {
      const ss::Diff d = static_cast<ss::Diff>(i);
      const char* key = ss::diffSyncKey(d);
      if (!bestObj.isNull()) {
        uint32_t bSec = bestObj[key] | 0u;
        if (bSec == 0 && i == 0) bSec = bestObj["easy"] | 0u;
        if (bSec == 0 && i == 1) bSec = bestObj["medium"] | 0u;
        if (bSec > 0) records.bestMs[i] = bSec * 1000u;
      }
      if (!solvedObj.isNull()) {
        records.solved[i] = solvedObj[key] | static_cast<uint16_t>(0);
      }
      if (!histObj.isNull()) {
        const JsonArrayConst arr = histObj[key].as<JsonArrayConst>();
        if (!arr.isNull()) {
          int cnt = 0;
          for (JsonVariantConst v : arr) {
            if (cnt >= ss::kMaxSavedTimes) break;
            const uint32_t sec = v.as<uint32_t>();
            if (sec > 0) records.timesSec[i][cnt++] = sec;
          }
          records.timeCount[i] = static_cast<uint16_t>(cnt);
          records.timeNext[i] = static_cast<uint16_t>(cnt % ss::kMaxSavedTimes);
        }
      }
    }
  }

  if (!applyGameSlots) {
    return true;
  }

  // 2. Slot indipendenti per difficolta (se presenti nel JSON esteso).
  bool loadedAnySlot = false;
  const JsonObjectConst slotsObj = doc["slots"].as<JsonObjectConst>();
  if (!slotsObj.isNull()) {
    for (int i = 0; i < ss::kDiffCount; ++i) {
      const ss::Diff d = static_cast<ss::Diff>(i);
      const JsonObjectConst sObj = slotsObj[ss::diffSyncKey(d)].as<JsonObjectConst>();
      if (sObj.isNull()) continue;
      if (!(sObj["active"] | true)) continue;
      sk::Game parsed{};
      uint32_t seed = 0;
      if (parseSlotFromJson(sObj, d, parsed, seed)) {
        games[i] = parsed;
        gameSeeds[i] = seed;
        hasGameSlot[i] = true;
        loadedAnySlot = true;
      }
    }
  }

  // 3. Fallback / applicazione partita top-level (compatibilita piena con schema v1 Tolino).
  const ss::Diff topDiff = ss::diffFromSyncKey(doc["difficulty"] | "hard");
  const int topIdx = ss::diffIndex(topDiff);
  if (!loadedAnySlot) {
    sk::Game parsed{};
    uint32_t seed = 0;
    if (parseSlotFromJson(doc.as<JsonObjectConst>(), topDiff, parsed, seed)) {
      games[topIdx] = parsed;
      gameSeeds[topIdx] = seed;
      hasGameSlot[topIdx] = true;
    }
  }

  activeDiff = topDiff;
  if (!isRemoteMerge) {
    if (!doc["digit_font"].isNull()) {
      digitFont = ss::clampDigitFont(doc["digit_font"] | 0);
    }
    if (!doc["menu_diff"].isNull()) {
      menuDiff = ss::diffFromSyncKey(doc["menu_diff"] | "hard");
    } else {
      menuDiff = activeDiff;
    }
  } else {
    menuDiff = activeDiff;
  }

  resultRecorded = curHasGame() && curGame().solvedFlag != 0;
  if (resultRecorded) {
    lastPercentile = ss::computePercentile(records, activeDiff, curGame().elapsedMs);
  }
  return true;
}

void SudokuActivity::loadLegacyState() {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  if (!Storage.exists(kLegacyStatePath)) return;
  auto buffer = makeUniqueNoThrow<char[]>(kLegacyStateBytes);
  if (!buffer) return;
  std::memset(buffer.get(), 0, kLegacyStateBytes);
  if (Storage.readFileToBuffer(kLegacyStatePath, buffer.get(), kLegacyStateBytes - 1) == 0) return;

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
  if (!nextLong(version) || version != kLegacyStateVersion) return;

  long savedActiveDiff = 0, savedMenuDiff = 0, savedElapsedMs = 0, savedSolved = 0, savedHasGame = 0, savedPencil = 0;
  if (!nextLong(savedActiveDiff) || !nextLong(savedMenuDiff) || !nextLong(savedElapsedMs) || !nextLong(savedSolved) ||
      !nextLong(savedHasGame) || !nextLong(savedPencil)) {
    return;
  }

  auto recTmp = makeUniqueNoThrow<ss::Records>();
  if (!recTmp) return;

  for (int i = 0; i < ss::kDiffCount; ++i) {
    long solved = 0, best = 0, tCount = 0, tNext = 0;
    if (!nextLong(solved) || !nextLong(best) || !nextLong(tCount) || !nextLong(tNext)) return;
    recTmp->solved[i] = static_cast<uint16_t>(solved < 0 ? 0 : (solved > 65535 ? 65535 : solved));
    recTmp->bestMs[i] = static_cast<uint32_t>(best < 0 ? 0 : best);
    const int clampedCount = static_cast<int>(tCount < 0 ? 0 : (tCount > ss::kMaxSavedTimes ? ss::kMaxSavedTimes : tCount));
    recTmp->timeCount[i] = static_cast<uint16_t>(clampedCount);
    recTmp->timeNext[i] = static_cast<uint16_t>(tNext < 0 ? 0 : (tNext % ss::kMaxSavedTimes));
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
  const int idx = ss::diffIndex(loadedActive);
  games[idx] = *restored;
  hasGameSlot[idx] = savedHasGame != 0;
  activeDiff = loadedActive;
  menuDiff = (hasGameSlot[idx] && games[idx].solvedFlag == 0) ? loadedActive : ss::clampDiff(static_cast<int>(savedMenuDiff));
  inputState = ss::InputState{};
  inputState.pencilMode = savedPencil != 0;
  resultRecorded = hasGameSlot[idx] && games[idx].solvedFlag != 0;
  if (resultRecorded) {
    lastPercentile = ss::computePercentile(records, activeDiff, games[idx].elapsedMs);
  }
#endif
}

void SudokuActivity::loadState() {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  if (Storage.exists(kStateJsonPath)) {
    std::string raw;
    if (Storage.readFileToString("SUDOKU", kStateJsonPath, 32 * 1024, raw) && !raw.empty()) {
      if (applyStateJson(raw, false, true)) return;
    }
  }
  // Migrazione automatica trasparente dal vecchio file .sav (zero perdita record, senza falsare updated_at).
  loadLegacyState();
  if (ss::totalSolved(records) > 0 || curHasGame()) {
    saveState(false);
  }
#endif
}

void SudokuActivity::saveState(const bool markDirty) {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  if (markDirty) {
    updatedAt = nextUpdatedAt(updatedAt);
    localDirty = true;
    sessionBoardTouched = false;
  }
  std::string json;
  if (!serializeStateJson(json)) return;
  if (!Storage.exists(kStateDir)) {
    Storage.mkdir(kStateDir);
  }
  Storage.writeFile(kStateJsonPath, String(json.c_str()));
#else
  (void)markDirty;
#endif
}

void SudokuActivity::syncWithCloud() {
#if defined(ARDUINO_ARCH_ESP32)
  auto showPopup = [&](const char* msg, const unsigned long holdMs) {
    GUI.drawPopup(renderer, msg);
    if (holdMs > 0) delay(holdMs);
  };
  auto teardownWifi = [&](const bool startedRadio) {
    if (!startedRadio) return;
    WiFi.disconnect(true);
    delay(40);
    WiFi.mode(WIFI_OFF);
  };

  if (!Storage.exists(kStateDir)) Storage.mkdir(kStateDir);
  if (!Storage.exists(kSyncConfigPath)) {
    Storage.writeFile(kSyncConfigPath, String("{\n  \"url\": \"\",\n  \"token\": \"\"\n}\n"));
    showPopup("Configura /sudoku/sync_config.json", 2600);
    requestFastOrFull(true);
    return;
  }

  std::string cfgRaw;
  std::string syncUrl;
  std::string syncToken;
  if (Storage.readFileToString("SUDOKU", kSyncConfigPath, 2048, cfgRaw) && !cfgRaw.empty()) {
    JsonDocument cfgDoc;
    if (deserializeJson(cfgDoc, cfgRaw) == DeserializationError::Ok) {
      syncUrl = cfgDoc["url"] | "";
      syncToken = cfgDoc["token"] | "";
    }
  }
  if (syncUrl.empty() || syncToken.empty()) {
    showPopup("Inserisci url e token in /sudoku/sync_config.json", 2800);
    requestFastOrFull(true);
    return;
  }

  showPopup("Connessione Wi-Fi...", 0);

  bool startedRadio = false;
  bool connected = (WiFi.getMode() != WIFI_MODE_NULL && WiFi.status() == WL_CONNECTED);
  if (!connected) {
    WIFI_STORE.loadFromFile();
    auto tryConnect = [&](const std::string& ssid, const std::string& pass) -> bool {
      if (ssid.empty()) return false;
      WiFi.mode(WIFI_STA);
      WiFi.setSleep(false);
      WiFi.disconnect(false);
      delay(60);
      WiFi.begin(ssid.c_str(), pass.c_str());
      startedRadio = true;
      const unsigned long startMs = millis();
      while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < 9000UL) {
        const wl_status_t st = WiFi.status();
        if ((millis() - startMs) > 2200UL && (st == WL_NO_SSID_AVAIL || st == WL_CONNECT_FAILED)) {
          break;
        }
        delay(100);
      }
      return WiFi.status() == WL_CONNECTED;
    };

    const std::string lastSsid = WIFI_STORE.getLastConnectedSsid();
    if (!lastSsid.empty()) {
      if (const auto cred = WIFI_STORE.findCredential(lastSsid)) {
        connected = tryConnect(cred->ssid, cred->password);
      }
    }
    const size_t nCreds = WIFI_STORE.getCredentialCount();
    for (size_t i = 0; !connected && i < nCreds; ++i) {
      if (const auto cred = WIFI_STORE.getCredentialAt(i)) {
        if (cred->ssid == lastSsid) continue;
        connected = tryConnect(cred->ssid, cred->password);
        if (connected) {
          WIFI_STORE.setLastConnectedSsid(cred->ssid);
          WIFI_STORE.saveToFile();
        }
      }
    }
  }

  if (!connected) {
    teardownWifi(startedRadio);
    showPopup("Nessuna rete Wi-Fi. Attiva hotspot e riprova.", 2800);
    requestFastOrFull(true);
    return;
  }

  trustedtime::startSync();
  showPopup("Sincronizzazione Sudoku...", 0);
  const std::string authHeader = std::string("Bearer ") + syncToken;

  {
    WifiPowerSaveGuard psGuard;
    freeink::SecureHttpClient http;
    http.setInsecure();

    bool getOk = false;
    bool cloudEmpty = false;
    bool adoptedRemoteSlots = false;
    bool recordsChangedFromRemote = false;
    bool localHasExtraRecords = false;
    uint64_t remoteTs = 0;

    if (http.begin(syncUrl)) {
      http.addHeader("Authorization", authHeader);
      const int getCode = http.GET();
      const std::string getBody = (getCode == 200) ? http.getString() : "";
      http.end();

      if (getCode == 200 && !getBody.empty()) {
        getOk = true;
        JsonDocument probe;
        if (deserializeJson(probe, getBody) == DeserializationError::Ok) {
          remoteTs = probe["updated_at"] | static_cast<uint64_t>(0);
          const char* remoteDev = probe["device_id"] | "";
          const bool fromOtherDevice = (std::strcmp(remoteDev, "sticky") != 0);
          // Adotta gli slot remoti se il timestamp remoto e piu recente OPPURE se
          // arriva un aggiornamento nuovo da un altro dispositivo (es. Tolino) mentre
          // sullo Sticky non ci sono modifiche locali pendenti (immune a fuso/orologio!).
          adoptedRemoteSlots =
              (remoteTs > updatedAt) || (!localDirty && fromOtherDevice && remoteTs > 0 && remoteTs != lastSyncedRemoteTs);

          // Unisce SEMPRE record, best e storico in modo monotonico (mai perdere un record!).
          applyStateJson(getBody, true, adoptedRemoteSlots, &recordsChangedFromRemote, &localHasExtraRecords);
          if (adoptedRemoteSlots && remoteTs > 0) {
            lastSyncedRemoteTs = remoteTs;
          }
          if (adoptedRemoteSlots || recordsChangedFromRemote) {
            saveState(false);
          }
        }
      } else if (getCode == 404) {
        getOk = true;
        cloudEmpty = true;
      } else if (getCode == 401 || getCode == 403) {
        showPopup("SYNC err: token non valido", 2200);
        teardownWifi(startedRadio);
        requestFastOrFull(true);
        return;
      }
    }

    const bool needPut = cloudEmpty || localDirty || localHasExtraRecords || (!adoptedRemoteSlots && updatedAt > remoteTs);
    if (!needPut) {
      localDirty = false;
      sessionBoardTouched = false;
      if (remoteTs > 0) lastSyncedRemoteTs = remoteTs;
      saveState(false);
      if (adoptedRemoteSlots || recordsChangedFromRemote) {
        showPopup("SYNC ok: scaricato da cloud", 1800);
      } else {
        showPopup("SYNC ok: gia aggiornato", 1600);
      }
    } else {
      // Garantisce updated_at >= remoteTs + 1 quando inviamo lo stato unito,
      // cosi il Worker accetta il PUT senza rigettarlo con 409 su dati gia uniti.
      const uint64_t candidateTs = nextUpdatedAt(updatedAt);
      updatedAt = (remoteTs >= candidateTs) ? (remoteTs + 1) : candidateTs;
      std::string payload;
      serializeStateJson(payload);

      freeink::SecureHttpClient putHttp;
      putHttp.setInsecure();
      if (putHttp.begin(syncUrl)) {
        putHttp.addHeader("Content-Type", "application/json");
        putHttp.addHeader("Authorization", authHeader);
        const int putCode = putHttp.sendRequest("PUT", payload);
        const std::string putBody = (putCode == 409) ? putHttp.getString() : "";
        putHttp.end();

        if (putCode >= 200 && putCode < 300) {
          localDirty = false;
          sessionBoardTouched = false;
          lastSyncedRemoteTs = updatedAt;
          saveState(false);
          if (adoptedRemoteSlots || recordsChangedFromRemote) {
            showPopup("SYNC ok: uniti e salvati", 1800);
          } else {
            showPopup("SYNC ok: inviato al cloud", 1800);
          }
        } else if (putCode == 409 && !putBody.empty() && applyStateJson(putBody, true, true)) {
          localDirty = false;
          sessionBoardTouched = false;
          lastSyncedRemoteTs = updatedAt;
          saveState(false);
          showPopup("SYNC ok: aggiornato dal cloud", 1800);
        } else {
          char errBuf[48];
          std::snprintf(errBuf, sizeof(errBuf), "SYNC errore HTTP %d%s", putCode, getOk ? "" : " (rete)");
          showPopup(errBuf, 2200);
        }
      } else {
        showPopup("SYNC errore: URL non valido", 2200);
      }
    }
  }

  teardownWifi(startedRadio);
  requestFastOrFull(true);
#else
  requestFastOrFull(true);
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
      if (sessionBoardTouched || localDirty) saveState(sessionBoardTouched);
      shelf::leave(renderer, mappedInput);
      return;
    }
    if (screen == sk::Screen::Board) {
      cancelCarve();
      inputState.showClock = false;
      if (sessionBoardTouched) saveState(true);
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
      const int idx = ss::diffIndex(generatingDiff);
      sk::startGame(games[idx], puzzle);
      hasGameSlot[idx] = true;
      generating = false;
      saveState();
      requestFastOrFull(true);
    }
    return;
  }

  // Tasti fisici e swipe nella schermata Top 10 Record (Screen::HowTo).
  if (screen == sk::Screen::HowTo) {
    int swipeX = 0, swipeY = 0;
    const auto swipe = mappedInput.wasSwipe(&swipeX, &swipeY);
    const int curPage = ss::diffIndex(recordsPageDiff);
    if ((swipe == MappedInputManager::SwipeDir::Left || mappedInput.wasReleased(MappedInputManager::Button::Down)) &&
        curPage + 1 < ss::kDiffCount) {
      recordsPageDiff = static_cast<ss::Diff>(curPage + 1);
      requestFastOrFull(false);
      return;
    }
    if (((swipe == MappedInputManager::SwipeDir::Right && swipeX >= 120) ||
         mappedInput.wasReleased(MappedInputManager::Button::Up)) &&
        curPage > 0) {
      recordsPageDiff = static_cast<ss::Diff>(curPage - 1);
      requestFastOrFull(false);
      return;
    }
  }

  // 3 tasti fisici dello Sticky in gioco (GPIO5=Up, GPIO6=Down, GPIO4=Confirm).
  if (screen == sk::Screen::Board) {
    if (mappedInput.wasReleased(MappedInputManager::Button::Up) && curGame().solvedFlag == 0) {
      ss::onTogglePencil(inputState);
      saveState();
      requestFastOrFull(false);
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Down) && curGame().solvedFlag == 0) {
      if (sk::undoOnce(curGame())) {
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
    if (sui::hitRect(sui::menuBtnRect(device), tapX, tapY)) {
      inputState.showClock = false;
      menuDiff = activeDiff;
      if (sessionBoardTouched) saveState(true);
      goTo(sk::Screen::Menu, true);
      return;
    }

    if (sui::hitRect(sui::clockBtnRect(device), tapX, tapY)) {
      inputState.showClock = !inputState.showClock;
      lastDisplayedSec = curGame().elapsedMs / 1000u;
      requestFastOrFull(false);
      return;
    }

    if (!surfaceRevealed()) return;

    if (sui::hitRect(sui::pencilBtnRect(device), tapX, tapY)) {
      ss::onTogglePencil(inputState);
      saveState();
      requestFastOrFull(false);
      return;
    }

    int digit = 0;
    if (sui::padKeyAt(device, tapX, tapY, digit)) {
      bool mutated = false;
      if (ss::onNumTap(curGame(), inputState, digit, mutated)) {
        if (mutated) {
          saveState();
          if (curGame().solvedFlag != 0) {
            recordResult();
            goTo(sk::Screen::Result, true);
            return;
          }
        }
        requestFastOrFull(false);
      }
      return;
    }

    int cell = 0;
    if (sui::cellAt(device, tapX, tapY, cell)) {
      const bool hadActiveNum = inputState.activeNum != -1;
      if (ss::onCellTap(curGame(), inputState, cell)) {
        if (hadActiveNum) {
          saveState();
          if (curGame().solvedFlag != 0) {
            recordResult();
            goTo(sk::Screen::Result, true);
            return;
          }
        }
        requestFastOrFull(false);
      }
      return;
    }

    if (ss::onDeselect(inputState)) {
      requestFastOrFull(false);
    }
    return;
  }

  if (screen == sk::Screen::Menu) {
    if (curHasGame() && curGame().solvedFlag == 0 && sui::hitRect(sui::menuCloseRect(device), tapX, tapY)) {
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
    if (sui::hitRect(sui::menuRecordsRect(device), tapX, tapY)) {
      recordsPageDiff = ss::Diff::Hard;
      goTo(sk::Screen::HowTo, true);
      return;
    }
    if (sui::hitRect(sui::menuFontRect(device), tapX, tapY)) {
      digitFont = ss::clampDigitFont((static_cast<int>(digitFont) + 1) % ss::kDigitFontCount);
      saveState(false);
      requestFastOrFull(false);
      return;
    }
    if (sui::hitRect(sui::menuSyncRect(device), tapX, tapY)) {
      syncWithCloud();
      return;
    }
    const int mIdx = ss::diffIndex(menuDiff);
    if (ss::canResumeSlot(hasGameSlot[mIdx], games[mIdx]) && sui::hitRect(sui::menuResumeRect(device), tapX, tapY)) {
      activeDiff = menuDiff;
      inputState = ss::InputState{};
      resultRecorded = false;
      goTo(sk::Screen::Board, true);
      return;
    }
    if (sui::hitRect(sui::menuNewRect(device), tapX, tapY)) {
      beginGame(menuDiff);
      return;
    }
    return;
  }

  if (screen == sk::Screen::HowTo) {
    if (sui::hitRect(sui::recordsCloseRect(device), tapX, tapY)) {
      goTo(sk::Screen::Menu, true);
      return;
    }
    for (int i = 0; i < ss::kDiffCount; ++i) {
      if (sui::hitRect(sui::recordsTabRect(device, i), tapX, tapY)) {
        recordsPageDiff = static_cast<ss::Diff>(i);
        requestFastOrFull(false);
        return;
      }
    }
    const int curPage = ss::diffIndex(recordsPageDiff);
    if (curPage > 0 && sui::hitRect(sui::recordsPrevRect(device), tapX, tapY)) {
      recordsPageDiff = static_cast<ss::Diff>(curPage - 1);
      requestFastOrFull(false);
      return;
    }
    if (curPage + 1 < ss::kDiffCount && sui::hitRect(sui::recordsNextRect(device), tapX, tapY)) {
      recordsPageDiff = static_cast<ss::Diff>(curPage + 1);
      requestFastOrFull(false);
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
  const sk::Game& g = curGame();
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
    const uint8_t value = sk::valueAt(g, cell);
    if (value != 0) {
      char txt[2] = {static_cast<char>('0' + value), '\0'};
      const int tw = renderer.getTextWidth(bigFontId, txt, bigStyle);
      const int tx = box.x + (box.width - tw) / 2;
      const int ty = box.y + (box.height - bigLineH) / 2;
      renderer.drawText(bigFontId, tx, ty, txt, true, bigStyle);
    } else if (g.note[cell] != 0) {
      const int inset = 4;
      const int side = (box.width - 2 * inset) / 3;
      for (int digit = 1; digit <= sk::kSize; ++digit) {
        if (!(g.note[cell] & sk::bitFor(digit))) continue;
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
      for (int i = 0; i < ss::kDiffCount; ++i) {
        model.hasSlot[i] = hasGameSlot[i];
        model.slots[i] = &games[i];
      }
      model.records = &records;
      sui::buildMenu(surface, model);
      break;
    }
    case sk::Screen::Board: {
      sui::BoardModel model;
      model.game = &curGame();
      model.diff = activeDiff;
      model.input = inputState;
      model.digitFont = digitFont;
      model.generating = generating;
      model.drawExternalDigits = (digitFont != ss::DigitFont::Minimal);
      sui::buildBoard(surface, model);
      renderBoardDigits(device);
      break;
    }
    case sk::Screen::HowTo: {
      sui::RecordsModel model;
      model.pageDiff = recordsPageDiff;
      model.records = &records;
      sui::buildRecords(surface, model);
      break;
    }
    case sk::Screen::Result: {
      sui::ResultModel model;
      model.diff = activeDiff;
      model.elapsedMs = curGame().elapsedMs;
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
