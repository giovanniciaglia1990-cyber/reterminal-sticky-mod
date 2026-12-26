#pragma once
// SD storage for /chitarra/*.cho and /.crosspoint/chitarra_prefs.json.
// Never overwrites chitarra_prefs.json during Wi-Fi sync.
// Uses HalStorage + makeUniqueNoThrow (never bare new).

#include <ArduinoJson.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "ChitarraCore.h"
#include "ChitarraParser.h"

namespace chitarra_io {

constexpr char kSongsDir[] = "/chitarra";
constexpr char kPrefsPath[] = "/.crosspoint/chitarra_prefs.json";
constexpr size_t kMaxChoFileSize = 16384;
constexpr size_t kPrefsBufSize = 8192;

inline void stemFromFilename(const char* name, char* out, size_t outSize) {
  if (!name || !out || outSize == 0) return;
  const char* slash = std::strrchr(name, '/');
  const char* base = slash ? slash + 1 : name;
  std::snprintf(out, outSize, "%s", base);
  char* dot = std::strrchr(out, '.');
  if (dot) *dot = '\0';
}

inline bool endsWithCho(const char* name) {
  if (!name) return false;
  const size_t n = std::strlen(name);
  if (n < 4) return false;
  const char* e = name + n - 4;
  return e[0] == '.' && (e[1] == 'c' || e[1] == 'C') && (e[2] == 'h' || e[2] == 'H') && (e[3] == 'o' || e[3] == 'O');
}

inline void ensureSongsDir() {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  if (!Storage.exists(kSongsDir)) {
    Storage.mkdir(kSongsDir);
  }
#endif
}

inline bool loadSongFile(const char* path, const char* idStem, chitarra::SongData& out) {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  if (!path || !Storage.exists(path)) return false;
  auto buf = makeUniqueNoThrow<uint8_t[]>(kMaxChoFileSize);
  if (!buf) {
    LOG_ERR("CHIT", "OOM reading %s", path);
    return false;
  }
  const size_t n = Storage.readFileToBuffer(path, reinterpret_cast<char*>(buf.get()), kMaxChoFileSize - 1);
  if (n == 0) return false;
  buf[n] = '\0';
  chitarra::parseChoText(reinterpret_cast<const char*>(buf.get()), idStem, out);
  return true;
#else
  (void)path;
  (void)idStem;
  (void)out;
  return false;
#endif
}

inline int scanSongs(chitarra::SongSummary* list, int maxCount) {
  int count = 0;
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  ensureSongsDir();
  HalFile dir = Storage.open(kSongsDir);
  if (!dir || !dir.isDirectory()) return 0;

  auto tmp = makeUniqueNoThrow<chitarra::SongData>();
  if (!tmp) return 0;
  while (count < maxCount) {
    HalFile entry = dir.openNextFile();
    if (!entry) break;
    if (entry.isDirectory()) continue;
    char fname[64]{};
    entry.getName(fname, sizeof(fname));
    if (!endsWithCho(fname)) continue;

    auto& item = list[count];
    std::snprintf(item.path, sizeof(item.path), "%s/%s", kSongsDir, fname);
    stemFromFilename(fname, item.id, sizeof(item.id));
    if (loadSongFile(item.path, item.id, *tmp)) {
      std::snprintf(item.artist, sizeof(item.artist), "%s", tmp->artist);
      std::snprintf(item.title, sizeof(item.title), "%s", tmp->title);
      item.capo = tmp->capo;
      ++count;
    }
  }

  // Sort alphabetically by Artist, then Title so songs stay grouped cleanly
  std::sort(list, list + count, [](const chitarra::SongSummary& a, const chitarra::SongSummary& b) {
    const int ac = std::strcmp(a.artist, b.artist);
    if (ac != 0) return ac < 0;
    return std::strcmp(a.title, b.title) < 0;
  });
#else
  (void)list;
  (void)maxCount;
#endif
  return count;
}

inline void loadSongPrefs(const char* songId, chitarra::SongPrefs& out) {
  out = chitarra::SongPrefs{};
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  if (!songId || songId[0] == '\0' || !Storage.exists(kPrefsPath)) return;
  auto buf = makeUniqueNoThrow<uint8_t[]>(kPrefsBufSize);
  if (!buf) return;
  const size_t n = Storage.readFileToBuffer(kPrefsPath, reinterpret_cast<char*>(buf.get()), kPrefsBufSize - 1);
  if (n == 0) return;
  buf[n] = '\0';

  JsonDocument doc;
  if (deserializeJson(doc, reinterpret_cast<const char*>(buf.get()), n) != DeserializationError::Ok) return;
  JsonObjectConst songs = doc["songs"].as<JsonObjectConst>();
  if (songs.isNull() || !songs[songId].is<JsonObjectConst>()) return;
  JsonObjectConst s = songs[songId].as<JsonObjectConst>();

  const int f = s["font"] | static_cast<int>(chitarra::FontChoice::Sans);
  out.font = static_cast<chitarra::FontChoice>(std::clamp(f, 0, 3));
  out.size = static_cast<int8_t>(std::clamp(s["size"] | 12, 9, 18));
  out.transpose = static_cast<int8_t>(std::clamp(s["transpose"] | 0, -6, 6));
  const char* inst = s["instrument"] | "GUI";
  out.instrument = (std::strcmp(inst, "UKE") == 0) ? chitarra::Instrument::Ukulele : chitarra::Instrument::Guitar;

  out.voicingCount = 0;
  if (s["voicings"].is<JsonObjectConst>()) {
    for (JsonPairConst kv : s["voicings"].as<JsonObjectConst>()) {
      if (out.voicingCount >= chitarra::kMaxChordPrefsPerSong) break;
      auto& vp = out.voicings[out.voicingCount++];
      std::snprintf(vp.chord, sizeof(vp.chord), "%s", kv.key().c_str());
      vp.variant = static_cast<uint8_t>(std::clamp(kv.value().as<int>(), 0, chitarra::kMaxVoicings - 1));
    }
  }
#else
  (void)songId;
#endif
}

inline void saveSongPrefs(const char* songId, const chitarra::SongPrefs& prefs) {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  if (!songId || songId[0] == '\0') return;
  JsonDocument doc;
  if (Storage.exists(kPrefsPath)) {
    auto rbuf = makeUniqueNoThrow<uint8_t[]>(kPrefsBufSize);
    if (rbuf) {
      const size_t n = Storage.readFileToBuffer(kPrefsPath, reinterpret_cast<char*>(rbuf.get()), kPrefsBufSize - 1);
      if (n > 0) {
        rbuf[n] = '\0';
        deserializeJson(doc, reinterpret_cast<const char*>(rbuf.get()), n);
      }
    }
  }

  doc["version"] = 1;
  JsonObject songs = doc["songs"].is<JsonObject>() ? doc["songs"].as<JsonObject>() : doc["songs"].to<JsonObject>();
  JsonObject s = songs[songId].to<JsonObject>();
  s["font"] = static_cast<int>(prefs.font);
  s["size"] = prefs.size;
  s["transpose"] = prefs.transpose;
  s["instrument"] = (prefs.instrument == chitarra::Instrument::Ukulele) ? "UKE" : "GUI";
  JsonObject v = s["voicings"].to<JsonObject>();
  for (int i = 0; i < prefs.voicingCount; ++i) {
    v[prefs.voicings[i].chord] = prefs.voicings[i].variant;
  }

  auto wbuf = makeUniqueNoThrow<uint8_t[]>(kPrefsBufSize);
  if (!wbuf) return;
  const size_t n = serializeJson(doc, reinterpret_cast<char*>(wbuf.get()), kPrefsBufSize - 1);
  if (n == 0) return;
  wbuf[n] = '\0';
  if (!Storage.writeFile(kPrefsPath, String(reinterpret_cast<const char*>(wbuf.get())))) {
    LOG_ERR("CHIT", "Failed to save %s", kPrefsPath);
  }
#else
  (void)songId;
  (void)prefs;
#endif
}

// Snapshot for SleepActivity's dedicated 10-min standby ("IN PAUSA" + Title + Artist)
inline char gPausedTitle[64] = "";
inline char gPausedArtist[48] = "";
inline bool gPausedOnSong = false;

inline void setStandbyInfo(bool onSong, const char* title, const char* artist) {
  gPausedOnSong = onSong;
  std::snprintf(gPausedTitle, sizeof(gPausedTitle), "%s", title ? title : "");
  std::snprintf(gPausedArtist, sizeof(gPausedArtist), "%s", artist ? artist : "");
}

}  // namespace chitarra_io
