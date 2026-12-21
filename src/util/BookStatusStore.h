#pragma once

#include <ArduinoJson.h>
#include <HalStorage.h>

#include <string>

// Archivio minimale stato manuale libri ("Letto" / "Da leggere") per reTerminal Sticky Mod.
// I libri restano sempre visibili in elenco (nessuno spostamento automatico di cartella).
namespace book_status {

inline constexpr const char* kStorePath = "/.crosspoint/book_status.json";

inline bool loadDoc(JsonDocument& doc) {
  doc.clear();
  HalFile f;
  if (!Storage.openFileForRead("BSTAT", kStorePath, f)) {
    doc.to<JsonObject>();
    return false;
  }
  const auto err = deserializeJson(doc, f);
  if (err || !doc.is<JsonObject>()) {
    doc.to<JsonObject>();
    return false;
  }
  return true;
}

inline bool isBookRead(const std::string& bookPath) {
  if (bookPath.empty()) return false;
  JsonDocument doc;
  if (!loadDoc(doc)) return false;
  const char* val = doc[bookPath.c_str()] | "";
  return std::string(val) == "read";
}

inline bool setBookRead(const std::string& bookPath, const bool read) {
  if (bookPath.empty()) return false;
  JsonDocument doc;
  loadDoc(doc);
  if (read) {
    doc[bookPath.c_str()] = "read";
  } else {
    doc.remove(bookPath.c_str());
  }
  HalFile f;
  if (!Storage.openFileForWrite("BSTAT", kStorePath, f)) {
    return false;
  }
  serializeJson(doc, f);
  f.flush();
  return true;
}

inline bool toggleBookRead(const std::string& bookPath) {
  const bool next = !isBookRead(bookPath);
  setBookRead(bookPath, next);
  return next;
}

}  // namespace book_status
