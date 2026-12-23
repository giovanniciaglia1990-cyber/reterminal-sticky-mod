#pragma once
// SD catalog bootstrap for /viaggiatore/viaggiatore_catalog.json.
// Auto-creates the default catalog JSON on SD at first launch using HalStorage.
// Uses makeUniqueNoThrow from Memory.h (never bare new).

#include <ArduinoJson.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>

#include <cstdio>

#include "ViaggiatoreCore.h"

namespace viaggiatore_catalog {

constexpr char kCatalogDir[] = "/viaggiatore";
constexpr char kCatalogPath[] = "/viaggiatore/viaggiatore_catalog.json";

inline const char* categoryKey(viaggiatore::Category c) {
  switch (c) {
    case viaggiatore::Category::Doc:
      return "doc";
    case viaggiatore::Category::Abbigliamento:
      return "abbigliamento";
    case viaggiatore::Category::Elegante:
      return "elegante";
    case viaggiatore::Category::Beauty:
      return "beauty";
    case viaggiatore::Category::Comfort:
      return "comfort";
    case viaggiatore::Category::Tech:
      return "tech";
    default:
      return "doc";
  }
}

inline const char* qtyKey(viaggiatore::QtyKind q) {
  switch (q) {
    case viaggiatore::QtyKind::None:
      return "none";
    case viaggiatore::QtyKind::Swimsuit:
      return "swimsuit";
    case viaggiatore::QtyKind::DaysPlus:
      return "days_plus";
    case viaggiatore::QtyKind::DaysMul:
      return "days_mul";
    case viaggiatore::QtyKind::DaysDiv:
      return "days_div";
    default:
      return "fixed";
  }
}

// Writes the default 67-item catalog JSON to SD if missing.
inline void ensureDefaultCatalogOnSd() {
#if defined(ARDUINO_ARCH_ESP32) || defined(SIMULATOR)
  if (Storage.exists(kCatalogPath)) return;
  if (!Storage.exists(kCatalogDir)) {
    Storage.mkdir(kCatalogDir);
  }

  JsonDocument doc;
  doc["version"] = 1;
  JsonArray items = doc["items"].to<JsonArray>();
  for (int i = 0; i < viaggiatore::kCatalogMaxItems; ++i) {
    const auto& it = viaggiatore::kDefaultCatalog[i];
    JsonObject o = items.add<JsonObject>();
    o["id"] = it.id;
    o["category"] = categoryKey(it.category);
    o["label"] = it.label;
    o["qtyType"] = qtyKey(it.qtyKind);
    if (it.qtyA != 0) o["qtyA"] = it.qtyA;
    if (it.qtyB != 0) o["qtyB"] = it.qtyB;
    if (it.bulkyCarryOn) o["bulkyCarryOn"] = true;
  }

  JsonArray exitArr = doc["exitItems"].to<JsonArray>();
  for (int i = 0; i < viaggiatore::kExitItemsCount; ++i) {
    JsonObject o = exitArr.add<JsonObject>();
    o["id"] = viaggiatore::kDefaultExitItems[i].id;
    o["label"] = viaggiatore::kDefaultExitItems[i].label;
  }

  constexpr size_t kBufSize = 12288;
  auto buf = makeUniqueNoThrow<uint8_t[]>(kBufSize);
  if (!buf) {
    LOG_ERR("VIAG", "OOM creating default catalog buffer");
    return;
  }
  const size_t n = serializeJson(doc, reinterpret_cast<char*>(buf.get()), kBufSize - 1);
  if (n == 0) {
    LOG_ERR("VIAG", "Failed to serialize default catalog");
    return;
  }
  buf[n] = '\0';
  if (!Storage.writeFile(kCatalogPath, String(reinterpret_cast<const char*>(buf.get())))) {
    LOG_ERR("VIAG", "Failed to write %s", kCatalogPath);
    return;
  }
  LOG_INF("VIAG", "Seeded default catalog (%u bytes) to %s", static_cast<unsigned>(n), kCatalogPath);
#endif
}

}  // namespace viaggiatore_catalog
