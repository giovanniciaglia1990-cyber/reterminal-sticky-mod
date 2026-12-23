#pragma once
// SD persistence for /.crosspoint/viaggiatore_state.json.
// Matches the exact JSON schema in my_mod/specs/viaggio.md §5.

#include <ArduinoJson.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>

#include <cstring>

#include "ViaggiatoreCore.h"

namespace viaggiatore_state {

constexpr char kStatePath[] = "/.crosspoint/viaggiatore_state.json";
constexpr size_t kStateBufSize = 4096;

inline viaggiatore::Place parsePlace(const char* s) {
  if (!s) return viaggiatore::Place::Altro;
  if (std::strcmp(s, "verona") == 0) return viaggiatore::Place::Verona;
  if (std::strcmp(s, "reggio") == 0) return viaggiatore::Place::Reggio;
  return viaggiatore::Place::Altro;
}

inline viaggiatore::Transport parseTransport(const char* s) {
  if (!s) return viaggiatore::Transport::Treno;
  if (std::strcmp(s, "auto") == 0) return viaggiatore::Transport::Auto;
  if (std::strcmp(s, "aereo_mano") == 0) return viaggiatore::Transport::AereoMano;
  if (std::strcmp(s, "aereo_stiva") == 0) return viaggiatore::Transport::AereoStiva;
  return viaggiatore::Transport::Treno;
}

inline void loadState(viaggiatore::State& s) {
  s = viaggiatore::defaultState();
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  if (!Storage.exists(kStatePath)) return;
  auto buf = makeUniqueNoThrow<uint8_t[]>(kStateBufSize);
  if (!buf) {
    LOG_ERR("VIAG", "OOM allocating state read buffer");
    return;
  }
  const size_t n = Storage.readFileToBuffer(kStatePath, reinterpret_cast<char*>(buf.get()), kStateBufSize);
  if (n == 0) return;

  JsonDocument doc;
  if (deserializeJson(doc, reinterpret_cast<const char*>(buf.get()), n) != DeserializationError::Ok) {
    LOG_ERR("VIAG", "Corrupt state JSON in %s; using defaults", kStatePath);
    return;
  }

  s.version = doc["version"] | static_cast<uint8_t>(1);
  s.screen = doc["screen"] | static_cast<uint8_t>(1);
  if (s.screen != 1 && s.screen != 2) s.screen = 1;
  s.page = doc["page"] | 0;
  if (s.page < 0) s.page = 0;

  if (doc["vars"].is<JsonObjectConst>()) {
    JsonObjectConst v = doc["vars"].as<JsonObjectConst>();
    s.vars.days = std::clamp(v["days"] | 3, 1, 30);
    s.vars.tMin = std::clamp(v["tMin"] | 10, -10, 35);
    s.vars.tMax = std::clamp(v["tMax"] | 20, -5, 45);
    if (s.vars.tMax < s.vars.tMin) s.vars.tMax = s.vars.tMin;
    s.vars.place = parsePlace(v["place"] | "altro");
    s.vars.transport = parseTransport(v["transport"] | "treno");
    s.vars.washerOverride = v["washerOverride"] | false;
    if (s.vars.washerOverride) {
      s.vars.washer = v["washer"] | viaggiatore::defaultWasherForPlace(s.vars.place);
    } else {
      s.vars.washer = viaggiatore::defaultWasherForPlace(s.vars.place);
    }
    s.vars.workEvent = v["workEvent"] | false;
    s.vars.workPc = v["workPc"] | false;
    s.vars.beach = v["beach"] | false;
    s.vars.sport = v["sport"] | false;
    s.vars.abroad = v["abroad"] | false;
    if (v["weather"].is<JsonObjectConst>()) {
      JsonObjectConst w = v["weather"].as<JsonObjectConst>();
      s.vars.weather.sun = w["sun"] | true;
      s.vars.weather.rain = w["rain"] | false;
      s.vars.weather.windCold = w["windCold"] | false;
    }
  }

  s.beautyExpanded = doc["beautyExpanded"] | false;
  s.onlyMissing = doc["onlyMissing"] | false;

  s.checked.clear();
  if (doc["checkedIds"].is<JsonArrayConst>()) {
    for (const char* id : doc["checkedIds"].as<JsonArrayConst>()) {
      const int idx = viaggiatore::findItemIndexById(id);
      if (idx >= 0) s.checked.set(idx, true);
    }
  }

  s.exitChecked = 0;
  if (doc["exitCheckedIds"].is<JsonArrayConst>()) {
    for (const char* id : doc["exitCheckedIds"].as<JsonArrayConst>()) {
      const int idx = viaggiatore::findExitIndexById(id);
      if (idx >= 0) s.exitChecked |= static_cast<uint8_t>(1U << idx);
    }
  }

  s.forceInclude.clear();
  if (doc["forceIncludeIds"].is<JsonArrayConst>()) {
    for (const char* id : doc["forceIncludeIds"].as<JsonArrayConst>()) {
      const int idx = viaggiatore::findItemIndexById(id);
      if (idx >= 0) s.forceInclude.set(idx, true);
    }
  }

  s.forceExclude.clear();
  if (doc["forceExcludeIds"].is<JsonArrayConst>()) {
    for (const char* id : doc["forceExcludeIds"].as<JsonArrayConst>()) {
      const int idx = viaggiatore::findItemIndexById(id);
      if (idx >= 0) s.forceExclude.set(idx, true);
    }
  }
#endif
}

inline void saveState(const viaggiatore::State& s) {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  JsonDocument doc;
  doc["version"] = s.version;
  doc["screen"] = s.screen;
  doc["page"] = s.page;

  JsonObject v = doc["vars"].to<JsonObject>();
  v["days"] = s.vars.days;
  v["tMin"] = s.vars.tMin;
  v["tMax"] = s.vars.tMax;
  v["place"] = viaggiatore::placeId(s.vars.place);
  v["transport"] = viaggiatore::transportId(s.vars.transport);
  v["washer"] = s.vars.washer;
  v["washerOverride"] = s.vars.washerOverride;
  v["workEvent"] = s.vars.workEvent;
  v["workPc"] = s.vars.workPc;
  v["beach"] = s.vars.beach;
  v["sport"] = s.vars.sport;
  JsonObject w = v["weather"].to<JsonObject>();
  w["sun"] = s.vars.weather.sun;
  w["rain"] = s.vars.weather.rain;
  w["windCold"] = s.vars.weather.windCold;
  v["abroad"] = s.vars.abroad;

  doc["beautyExpanded"] = s.beautyExpanded;
  doc["onlyMissing"] = s.onlyMissing;

  JsonArray checkedArr = doc["checkedIds"].to<JsonArray>();
  for (int i = 0; i < viaggiatore::kCatalogMaxItems; ++i) {
    if (s.checked.test(i)) checkedArr.add(viaggiatore::kDefaultCatalog[i].id);
  }
  JsonArray exitArr = doc["exitCheckedIds"].to<JsonArray>();
  for (int i = 0; i < viaggiatore::kExitItemsCount; ++i) {
    if ((s.exitChecked & (1U << i)) != 0) exitArr.add(viaggiatore::kDefaultExitItems[i].id);
  }
  JsonArray fiArr = doc["forceIncludeIds"].to<JsonArray>();
  for (int i = 0; i < viaggiatore::kCatalogMaxItems; ++i) {
    if (s.forceInclude.test(i)) fiArr.add(viaggiatore::kDefaultCatalog[i].id);
  }
  JsonArray feArr = doc["forceExcludeIds"].to<JsonArray>();
  for (int i = 0; i < viaggiatore::kCatalogMaxItems; ++i) {
    if (s.forceExclude.test(i)) feArr.add(viaggiatore::kDefaultCatalog[i].id);
  }

  auto buf = makeUniqueNoThrow<uint8_t[]>(kStateBufSize);
  if (!buf) {
    LOG_ERR("VIAG", "OOM allocating state write buffer");
    return;
  }
  const size_t n = serializeJson(doc, reinterpret_cast<char*>(buf.get()), kStateBufSize - 1);
  if (n == 0) {
    LOG_ERR("VIAG", "Failed to serialize state JSON");
    return;
  }
  buf[n] = '\0';
  if (!Storage.writeFile(kStatePath, String(reinterpret_cast<const char*>(buf.get())))) {
    LOG_ERR("VIAG", "Failed to save state to %s", kStatePath);
  }
#else
  (void)s;
#endif
}

// Snapshot for SleepActivity's dedicated 5-min standby screen ("VIAGGIATORE — Standby").
inline char gLastStandbyStatus[64] = "";

inline void updateStandbyStatus(const viaggiatore::State& s, const viaggiatore::ChecklistResult& cl) {
  viaggiatore::formatStandbyStatus(s, cl, gLastStandbyStatus, sizeof(gLastStandbyStatus));
}

inline const char* lastStandbyStatus() {
  return gLastStandbyStatus[0] != '\0' ? gLastStandbyStatus : "0 / 0 spuntate";
}

}  // namespace viaggiatore_state
