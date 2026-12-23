#pragma once
// Freestanding C++20 core engine for VIAGGIATORE (Travel Checklist).
// Zero Arduino / ESP / HalStorage / std::string dependencies so it can be
// host-unit-tested directly with g++ / clang++.
//
// Source of truth:
// - my_mod/specs/viaggio.md
// - my_mod/prototypes/viaggio.html

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace viaggiatore {

constexpr int kCatalogMaxItems = 67;
constexpr int kExitItemsCount = 5;
constexpr int kMaxPages = 16;
constexpr int kMaxRowsPerPage = 24;
constexpr int kMaxTotalRows = 160;

// Exact pagination geometry from my_mod/specs/viaggio.md (§3.2)
constexpr int16_t kScreenW = 480;
constexpr int16_t kScreenH = 800;
constexpr int16_t kListPadX = 12;
constexpr int16_t kListPadTop = 4;
constexpr int16_t kListAreaW = 456;
constexpr int16_t kHeaderS2H = 60;
constexpr int16_t kToolbarS2H = 48;
constexpr int16_t kAlertH = 28;
constexpr int16_t kPagerH = 46;
constexpr int16_t kMaxListHWithAlert = 608;
constexpr int16_t kMaxListHNoAlert = 636;

constexpr int16_t kCatHeaderH = 26;
constexpr int16_t kSpecialHeaderH = 32;
constexpr int16_t kItemRowH = 44;
constexpr int16_t kBeautyToggleH = 46;
constexpr int16_t kExcludedRowH = 42;

enum class Place : uint8_t { Verona = 0, Reggio = 1, Altro = 2 };
enum class Transport : uint8_t { Auto = 0, Treno = 1, AereoMano = 2, AereoStiva = 3 };
enum class Category : uint8_t {
  Doc = 0,
  Abbigliamento = 1,
  Elegante = 2,
  Beauty = 3,
  Comfort = 4,
  Tech = 5,
  Count = 6
};

enum class QtyKind : uint8_t {
  Fixed = 0,
  None = 1,      // "MAN."
  Swimsuit = 2,  // days >= 3 ? 2 : 1
  DaysPlus = 3,  // days + paramA, washerCap
  DaysMul = 4,   // ceil(days * factor10 / 10), washerCap
  DaysDiv = 5,   // ceil(days * 10 / div10), max paramB
};

enum class RuleKind : uint8_t {
  Always = 0,
  Abroad,
  WorkEvent,
  WorkPc,
  Beach,
  Sport,
  FlightOrAutoReggio,
  Rain,
  TMaxGt,
  TMaxLte,
  TMaxLt,
  TMinLt,
  TMinLte,
  TMaxBetween,
  PlaceVerona,
  PlaceAltro,
  PlaceHomeAndDaysGte,
  TransportCarryOn,
  JacketRule,
  HatRule,
  SlippersRule,
  SunscreenRule,
  MultiCharger,
  SingleCharger,
};

struct Weather {
  bool sun = true;
  bool rain = false;
  bool windCold = false;
};

struct Vars {
  int days = 3;
  int tMin = 10;
  int tMax = 20;
  Place place = Place::Altro;
  Transport transport = Transport::Treno;
  bool washer = false;
  bool washerOverride = false;
  bool workEvent = false;
  bool workPc = false;
  bool beach = false;
  bool sport = false;
  Weather weather{};
  bool abroad = false;
};

// Fixed 128-bit set indexed by catalog item index (0..127).
struct IdBitset {
  uint64_t lo = 0;
  uint64_t hi = 0;

  constexpr void clear() {
    lo = 0;
    hi = 0;
  }
  constexpr bool test(int idx) const {
    if (idx < 0 || idx >= 128) return false;
    return idx < 64 ? ((lo >> idx) & 1ULL) != 0 : ((hi >> (idx - 64)) & 1ULL) != 0;
  }
  constexpr void set(int idx, bool on = true) {
    if (idx < 0 || idx >= 128) return;
    if (idx < 64) {
      const uint64_t bit = 1ULL << idx;
      if (on) {
        lo |= bit;
      } else {
        lo &= ~bit;
      }
    } else {
      const uint64_t bit = 1ULL << (idx - 64);
      if (on) {
        hi |= bit;
      } else {
        hi &= ~bit;
      }
    }
  }
  constexpr void toggle(int idx) { set(idx, !test(idx)); }
};

struct State {
  uint8_t version = 1;
  uint8_t screen = 1;  // 1 = Variabili, 2 = Checklist
  int page = 0;
  Vars vars{};
  bool beautyExpanded = false;
  bool onlyMissing = false;
  IdBitset checked{};
  uint8_t exitChecked = 0;  // 5-bit mask for EXIT_ITEMS
  IdBitset forceInclude{};
  IdBitset forceExclude{};
};

struct CatalogItem {
  const char* id;
  Category category;
  const char* label;
  QtyKind qtyKind;
  int16_t qtyA;       // Fixed value, DaysPlus value, DaysMul factor*10, DaysDiv div*10
  int16_t qtyB;       // washerCap (DaysPlus/DaysMul) or max (DaysDiv)
  RuleKind ruleKind;
  int16_t ruleA;      // threshold / daysGte
  int16_t ruleB;      // upper bound for TMaxBetween
  bool bulkyCarryOn;
};

struct ExitItem {
  const char* id;
  const char* label;
};

constexpr const char* categoryLabel(Category c) {
  switch (c) {
    case Category::Doc:
      return "DOCUMENTI & TASCA";
    case Category::Abbigliamento:
      return "ABBIGLIAMENTO";
    case Category::Elegante:
      return "ELEGANTE / LAVORO";
    case Category::Beauty:
      return "BEAUTY & SALUTE";
    case Category::Comfort:
      return "SALUTE / COMFORT";
    case Category::Tech:
      return "TECH & FOTO/VIDEO";
    default:
      return "";
  }
}

constexpr const char* placeId(Place p) {
  switch (p) {
    case Place::Verona:
      return "verona";
    case Place::Reggio:
      return "reggio";
    default:
      return "altro";
  }
}

constexpr const char* placeLabel(Place p) {
  switch (p) {
    case Place::Verona:
      return "Verona";
    case Place::Reggio:
      return "Reggio Cal.";
    default:
      return "Altro";
  }
}

constexpr bool defaultWasherForPlace(Place p) { return p == Place::Verona || p == Place::Reggio; }

constexpr const char* transportId(Transport t) {
  switch (t) {
    case Transport::Auto:
      return "auto";
    case Transport::Treno:
      return "treno";
    case Transport::AereoMano:
      return "aereo_mano";
    default:
      return "aereo_stiva";
  }
}

constexpr const char* transportLabel(Transport t) {
  switch (t) {
    case Transport::Auto:
      return "Auto";
    case Transport::Treno:
      return "Treno";
    case Transport::AereoMano:
      return "Aereo mano";
    default:
      return "Aereo stiva";
  }
}

constexpr Vars defaultVars() {
  Vars v{};
  v.days = 3;
  v.tMin = 10;
  v.tMax = 20;
  v.place = Place::Altro;
  v.transport = Transport::Treno;
  v.washer = false;
  v.washerOverride = false;
  v.workEvent = false;
  v.workPc = false;
  v.beach = false;
  v.sport = false;
  v.weather = {true, false, false};
  v.abroad = false;
  return v;
}

constexpr State defaultState() {
  State s{};
  s.version = 1;
  s.screen = 1;
  s.page = 0;
  s.vars = defaultVars();
  s.beautyExpanded = false;
  s.onlyMissing = false;
  return s;
}

// Complete 67-item default catalog (matches my_mod/specs/viaggio.md §4 & viaggio.html verbatim).
inline constexpr CatalogItem kDefaultCatalog[kCatalogMaxItems] = {
    // Documenti & Tasca (6)
    {"documenti", Category::Doc, "Documenti (CI, patente, TS)", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"passaporto", Category::Doc, "Passaporto / doc. extra", QtyKind::Fixed, 1, 0, RuleKind::Abroad, 0, 0, false},
    {"portafoglio", Category::Doc, "Portafoglio", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"chiavi_milano", Category::Doc, "Chiavi casa Milano", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"chiavi_verona", Category::Doc, "Chiavi casa Verona", QtyKind::Fixed, 1, 0, RuleKind::PlaceVerona, 0, 0, false},
    {"occhiali_sole", Category::Doc, "Occhiali da sole", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},

    // Abbigliamento (23)
    {"calze", Category::Abbigliamento, "Calze", QtyKind::DaysPlus, 2, 9, RuleKind::Always, 0, 0, false},
    {"mutande", Category::Abbigliamento, "Mutande", QtyKind::DaysPlus, 2, 9, RuleKind::Always, 0, 0, false},
    {"canottiera", Category::Abbigliamento, "Canottiera", QtyKind::DaysPlus, 2, 9, RuleKind::TMaxBetween, 15, 25, false},
    {"canottiera_lana", Category::Abbigliamento, "Canottiera di lana", QtyKind::DaysDiv, 70, 0, RuleKind::TMaxLt, 15, 0,
     false},
    {"pantaloni", Category::Abbigliamento, "Pantaloni / jeans", QtyKind::DaysDiv, 30, 3, RuleKind::Always, 0, 0, false},
    {"maglie_tshirt", Category::Abbigliamento, "Maglie / t-shirt", QtyKind::DaysMul, 15, 9, RuleKind::TMaxGt, 20, 0,
     false},
    {"camicie_ml", Category::Abbigliamento, "Camicie manica lunga", QtyKind::DaysMul, 13, 9, RuleKind::TMaxLte, 20, 0,
     false},
    {"felpa", Category::Abbigliamento, "Felpa / maglione", QtyKind::DaysDiv, 25, 4, RuleKind::TMinLt, 20, 0, false},
    {"piumino", Category::Abbigliamento, "Piumino", QtyKind::Fixed, 1, 0, RuleKind::TMaxLt, 15, 0, false},
    {"giacca_guscio", Category::Abbigliamento, "Giacca leggera / guscio", QtyKind::Fixed, 1, 0, RuleKind::JacketRule,
     0, 0, false},
    {"ombrello", Category::Abbigliamento, "Ombrello pieghevole", QtyKind::Fixed, 1, 0, RuleKind::Rain, 0, 0, false},
    {"pigiama", Category::Abbigliamento, "Pigiama", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"tuta_casa", Category::Abbigliamento, "Tuta da casa", QtyKind::Fixed, 1, 0, RuleKind::PlaceVerona, 0, 0, false},
    {"cappello", Category::Abbigliamento, "Cappello", QtyKind::Fixed, 1, 0, RuleKind::HatRule, 0, 0, false},
    {"guanti", Category::Abbigliamento, "Guanti", QtyKind::Fixed, 1, 0, RuleKind::TMinLte, 10, 0, false},
    {"ciabatte", Category::Abbigliamento, "Ciabatte casa / doccia", QtyKind::Fixed, 1, 0, RuleKind::SlippersRule, 0, 0,
     false},
    {"scarpe_normali", Category::Abbigliamento, "Scarpe normali", QtyKind::DaysDiv, 40, 3, RuleKind::Always, 0, 0,
     false},
    {"scarpe_pioggia", Category::Abbigliamento, "Scarpe pioggia", QtyKind::Fixed, 1, 0, RuleKind::Rain, 0, 0, false},
    {"scarpe_sportive", Category::Abbigliamento, "Scarpe da sport", QtyKind::Fixed, 1, 0, RuleKind::Sport, 0, 0, false},
    {"costumi", Category::Abbigliamento, "Costumi", QtyKind::Swimsuit, 0, 0, RuleKind::Beach, 0, 0, false},
    {"asciugamano", Category::Abbigliamento, "Asciugamano / telo", QtyKind::Fixed, 1, 0, RuleKind::PlaceAltro, 0, 0,
     false},
    {"sacchetto_biancheria", Category::Abbigliamento, "Sacchetto biancheria sporca", QtyKind::Fixed, 1, 0,
     RuleKind::Always, 0, 0, false},
    {"sacca_scarpe", Category::Abbigliamento, "Sacca scarpe", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},

    // Elegante / Lavoro (7)
    {"completo", Category::Elegante, "Completo cene aziendali", QtyKind::Fixed, 1, 0, RuleKind::WorkEvent, 0, 0, false},
    {"camicia_elegante", Category::Elegante, "Camicia elegante", QtyKind::None, 0, 0, RuleKind::WorkEvent, 0, 0, false},
    {"cintura_elegante", Category::Elegante, "Cintura elegante", QtyKind::Fixed, 1, 0, RuleKind::WorkEvent, 0, 0,
     false},
    {"calze_eleganti", Category::Elegante, "Calze eleganti", QtyKind::Fixed, 1, 0, RuleKind::WorkEvent, 0, 0, false},
    {"scarpe_eleganti", Category::Elegante, "Scarpe eleganti", QtyKind::Fixed, 1, 0, RuleKind::WorkEvent, 0, 0, false},
    {"cravatta_gruccia", Category::Elegante, "Cravatta / gruccia / pochette", QtyKind::Fixed, 1, 0, RuleKind::WorkEvent,
     0, 0, false},
    {"stirella", Category::Elegante, "Stirella a vapore", QtyKind::Fixed, 1, 0, RuleKind::WorkEvent, 0, 0, true},

    // Beauty & Salute (17)
    {"ryaltris", Category::Beauty, "Ryaltris", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"olio_capelli", Category::Beauty, "Olio capelli", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"deodorante", Category::Beauty, "Deodorante", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"deodorante_crema", Category::Beauty, "Deodorante crema", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"spazzolino", Category::Beauty, "Spazzolino e dentifricio", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"antidolorifico", Category::Beauty, "Antidolorifico", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"antistaminico", Category::Beauty, "Antistaminico", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"tachipirina", Category::Beauty, "Tachipirina", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"diprosalic", Category::Beauty, "Diprosalic", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"spasmomen", Category::Beauty, "Spasmomen", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"levopraid", Category::Beauty, "Levopraid", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"imodium", Category::Beauty, "Imodium", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"maalox", Category::Beauty, "Maalox", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"rasoio", Category::Beauty, "Rasoio", QtyKind::Fixed, 1, 0, RuleKind::PlaceHomeAndDaysGte, 8, 0, false},
    {"tagliaunghie", Category::Beauty, "Tagliaunghie", QtyKind::Fixed, 1, 0, RuleKind::PlaceHomeAndDaysGte, 8, 0, false},
    {"crema_solare", Category::Beauty, "Crema solare", QtyKind::Fixed, 1, 0, RuleKind::SunscreenRule, 0, 0, false},
    {"sacchetto_liquidi", Category::Beauty, "Sacchetto zip liquidi <=100 ml", QtyKind::Fixed, 1, 0,
     RuleKind::TransportCarryOn, 0, 0, false},

    // Salute / Comfort (3)
    {"cuscino_reflusso", Category::Comfort, "Cuscino per il reflusso", QtyKind::Fixed, 1, 0,
     RuleKind::PlaceHomeAndDaysGte, 5, 0, true},
    {"cuscino_collo", Category::Comfort, "Cuscino da collo", QtyKind::Fixed, 1, 0, RuleKind::FlightOrAutoReggio, 0, 0,
     false},
    {"mascherina", Category::Comfort, "Mascherina occhi / sonno", QtyKind::Fixed, 1, 0, RuleKind::FlightOrAutoReggio, 0,
     0, false},

    // Tech & Foto/Video (11)
    {"caricatore_multiplo", Category::Tech, "Caricabatterie multiplo", QtyKind::Fixed, 1, 0, RuleKind::MultiCharger, 0,
     0, false},
    {"caricatore_singolo", Category::Tech, "Caricabatteria singolo", QtyKind::Fixed, 1, 0, RuleKind::SingleCharger, 0, 0,
     false},
    {"cavi_usb", Category::Tech, "Cavi (USB-C, ecc.)", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"carica_orologio", Category::Tech, "Carica orologio", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"powerbank", Category::Tech, "Powerbank", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"cuffie", Category::Tech, "Cuffie / auricolari", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"adattatore_presa", Category::Tech, "Adattatore presa", QtyKind::Fixed, 1, 0, RuleKind::Abroad, 0, 0, false},
    {"ereader_sticky", Category::Tech, "E-reader / reTerminal Sticky", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0,
     false},
    {"dell_kit", Category::Tech, "Dell + alimentatore + mouse", QtyKind::Fixed, 1, 0, RuleKind::WorkPc, 0, 0, false},
    {"videocamera", Category::Tech, "Videocamera", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0, false},
    {"fotocamera_istantanea", Category::Tech, "Fotocamera istantanea", QtyKind::Fixed, 1, 0, RuleKind::Always, 0, 0,
     false},
};

inline constexpr ExitItem kDefaultExitItems[kExitItemsCount] = {
    {"exit_spazzatura", "Spazzatura buttata"},
    {"exit_finestre", "Finestre chiuse"},
    {"exit_utenze", "Gas / acqua / riscaldamento"},
    {"exit_frigo", "Frigo controllato"},
    {"exit_caricatori", "Caricabatterie staccati"},
};

inline int findItemIndexById(const char* id, const CatalogItem* items = kDefaultCatalog,
                             int count = kCatalogMaxItems) {
  if (!id) return -1;
  for (int i = 0; i < count; ++i) {
    if (std::strcmp(items[i].id, id) == 0) return i;
  }
  return -1;
}

inline int findExitIndexById(const char* id) {
  if (!id) return -1;
  for (int i = 0; i < kExitItemsCount; ++i) {
    if (std::strcmp(kDefaultExitItems[i].id, id) == 0) return i;
  }
  return -1;
}

inline void stepDays(Vars& v, int delta) { v.days = std::clamp(v.days + delta, 1, 30); }

inline void stepTempMin(Vars& v, int delta) {
  v.tMin = std::clamp(v.tMin + delta, -10, 35);
  if (v.tMax < v.tMin) v.tMax = v.tMin;
}

inline void stepTempMax(Vars& v, int delta) {
  v.tMax = std::clamp(v.tMax + delta, -5, 45);
  if (v.tMin > v.tMax) v.tMin = v.tMax;
}

inline void setPlace(Vars& v, Place p) {
  v.place = p;
  v.washer = defaultWasherForPlace(p);
  v.washerOverride = false;
}

inline void toggleWasher(Vars& v) {
  v.washer = !v.washer;
  v.washerOverride = true;
}

inline void resetVarsOnly(State& s) {
  s.vars = defaultVars();
  s.forceInclude.clear();
  s.forceExclude.clear();
  s.page = 0;
}

inline void resetChecksOnly(State& s) {
  s.checked.clear();
  s.exitChecked = 0;
  s.onlyMissing = false;
}

inline void resetAll(State& s) { s = defaultState(); }

// Exact integer ceil(a / b) for positive a, b.
inline int ceilDiv(int a, int b) {
  if (a <= 0 || b <= 0) return 0;
  return (a + b - 1) / b;
}

// Compute quantity (-1 means "MAN." / none).
inline int computeQty(const CatalogItem& item, const Vars& v) {
  switch (item.qtyKind) {
    case QtyKind::None:
      return -1;
    case QtyKind::Fixed:
      return item.qtyA;
    case QtyKind::Swimsuit:
      return v.days >= 3 ? 2 : 1;
    case QtyKind::DaysPlus: {
      const int raw = v.days + item.qtyA;
      return (v.washer && item.qtyB > 0) ? std::min(raw, static_cast<int>(item.qtyB)) : raw;
    }
    case QtyKind::DaysMul: {
      // Exact ceil(days * (factor10 / 10.0)) without floating-point rounding drift.
      const int raw = ceilDiv(v.days * item.qtyA, 10);
      return (v.washer && item.qtyB > 0) ? std::min(raw, static_cast<int>(item.qtyB)) : raw;
    }
    case QtyKind::DaysDiv: {
      // Exact ceil(days / (div10 / 10.0)) = ceil(days * 10 / div10).
      const int raw = ceilDiv(v.days * 10, item.qtyA);
      return (item.qtyB > 0) ? std::min(raw, static_cast<int>(item.qtyB)) : raw;
    }
  }
  return 1;
}

struct RuleEval {
  bool included = false;
  const char* dynamicLabel = nullptr;
};

inline RuleEval evalRule(const CatalogItem& item, const Vars& v) {
  RuleEval r{};
  switch (item.ruleKind) {
    case RuleKind::Always:
      r.included = true;
      break;
    case RuleKind::Abroad:
      r.included = v.abroad;
      break;
    case RuleKind::WorkEvent:
      r.included = v.workEvent;
      break;
    case RuleKind::WorkPc:
      r.included = v.workPc;
      break;
    case RuleKind::Beach:
      r.included = v.beach;
      break;
    case RuleKind::Sport:
      r.included = v.sport;
      break;
    case RuleKind::FlightOrAutoReggio:
      r.included = (v.transport == Transport::AereoMano || v.transport == Transport::AereoStiva ||
                    (v.transport == Transport::Auto && v.place == Place::Reggio));
      break;
    case RuleKind::Rain:
      r.included = v.weather.rain;
      break;
    case RuleKind::TMaxGt:
      r.included = v.tMax > item.ruleA;
      break;
    case RuleKind::TMaxLte:
      r.included = v.tMax <= item.ruleA;
      break;
    case RuleKind::TMaxLt:
      r.included = v.tMax < item.ruleA;
      break;
    case RuleKind::TMinLt:
      r.included = v.tMin < item.ruleA;
      break;
    case RuleKind::TMinLte:
      r.included = v.tMin <= item.ruleA;
      break;
    case RuleKind::TMaxBetween:
      r.included = (v.tMax >= item.ruleA && v.tMax <= item.ruleB);
      break;
    case RuleKind::PlaceVerona:
      r.included = (v.place == Place::Verona);
      break;
    case RuleKind::PlaceAltro:
      r.included = (v.place == Place::Altro);
      break;
    case RuleKind::PlaceHomeAndDaysGte:
      r.included = ((v.place == Place::Verona || v.place == Place::Reggio) && v.days >= item.ruleA);
      break;
    case RuleKind::TransportCarryOn:
      r.included = (v.transport == Transport::AereoMano);
      break;
    case RuleKind::JacketRule:
      r.included = (v.weather.rain || v.weather.windCold || (v.tMax >= 15 && v.tMax < 25));
      break;
    case RuleKind::HatRule:
      if (v.tMin <= 10) {
        r.included = true;
        r.dynamicLabel = "Cappello (invernale)";
      } else if (v.weather.sun && v.tMax >= 25) {
        r.included = true;
        r.dynamicLabel = "Cappello (estivo)";
      }
      break;
    case RuleKind::SlippersRule:
      r.included = (v.place == Place::Altro || v.tMax >= 25);
      break;
    case RuleKind::SunscreenRule:
      r.included = (v.beach || (v.weather.sun && v.tMax >= 25) || (v.place == Place::Reggio && v.tMax >= 25));
      break;
    case RuleKind::MultiCharger:
      r.included = (v.workPc || v.days >= 3);
      break;
    case RuleKind::SingleCharger:
      r.included = (!v.workPc && v.days < 3);
      break;
  }
  return r;
}

struct EvaluatedItem {
  int16_t catalogIndex = -1;
  Category category = Category::Doc;
  const char* label = "";
  int16_t qty = 1;  // -1 => "MAN."
  bool included = false;
  bool extra = false;
  bool manualRemoved = false;
  bool bulky = false;
  bool checked = false;
};

struct ChecklistResult {
  EvaluatedItem included[kCatalogMaxItems]{};
  int includedCount = 0;
  EvaluatedItem excluded[kCatalogMaxItems]{};
  int excludedCount = 0;
  int totalDone = 0;
  int totalMissing = 0;
  int beautyTotal = 0;
  int beautyDone = 0;
  int exitDone = 0;
};

inline void computeChecklist(const State& s, ChecklistResult& out, const CatalogItem* catalog = kDefaultCatalog,
                             int catalogCount = kCatalogMaxItems) {
  out.includedCount = 0;
  out.excludedCount = 0;
  out.totalDone = 0;
  out.beautyTotal = 0;
  out.beautyDone = 0;
  out.exitDone = 0;

  for (int i = 0; i < kExitItemsCount; ++i) {
    if ((s.exitChecked & (1U << i)) != 0) ++out.exitDone;
  }

  for (int i = 0; i < catalogCount && i < kCatalogMaxItems; ++i) {
    const CatalogItem& item = catalog[i];
    const RuleEval ev = evalRule(item, s.vars);
    const bool forcedIn = s.forceInclude.test(i);
    const bool forcedOut = s.forceExclude.test(i);

    EvaluatedItem row{};
    row.catalogIndex = static_cast<int16_t>(i);
    row.category = item.category;
    row.label = ev.dynamicLabel ? ev.dynamicLabel : item.label;
    row.qty = static_cast<int16_t>(computeQty(item, s.vars));
    row.bulky = item.bulkyCarryOn && (s.vars.transport == Transport::AereoMano);
    row.checked = s.checked.test(i);

    if (forcedOut) {
      row.included = false;
      row.manualRemoved = true;
      out.excluded[out.excludedCount++] = row;
    } else if (ev.included || forcedIn) {
      row.included = true;
      row.extra = forcedIn && !ev.included;
      out.included[out.includedCount++] = row;
      if (row.checked) ++out.totalDone;
      if (item.category == Category::Beauty) {
        ++out.beautyTotal;
        if (row.checked) ++out.beautyDone;
      }
    } else {
      row.included = false;
      out.excluded[out.excludedCount++] = row;
    }
  }
  out.totalMissing = out.includedCount - out.totalDone;
}

inline void toggleItemChecked(State& s, int catalogIndex) {
  if (catalogIndex < 0 || catalogIndex >= kCatalogMaxItems) return;
  s.checked.toggle(catalogIndex);
}

inline void toggleExitChecked(State& s, int exitIndex) {
  if (exitIndex < 0 || exitIndex >= kExitItemsCount) return;
  s.exitChecked ^= static_cast<uint8_t>(1U << exitIndex);
}

// Long-press on included item -> move to Excluded marked [RIMOSSO].
inline void forceExcludeItem(State& s, int catalogIndex) {
  if (catalogIndex < 0 || catalogIndex >= kCatalogMaxItems) return;
  s.forceInclude.set(catalogIndex, false);
  s.forceExclude.set(catalogIndex, true);
  s.checked.set(catalogIndex, false);
}

// Single tap on excluded item -> restore to Checklist marked [EXTRA] (or clear manual removal).
inline void forceIncludeItem(State& s, int catalogIndex, const CatalogItem* catalog = kDefaultCatalog,
                             int catalogCount = kCatalogMaxItems) {
  if (catalogIndex < 0 || catalogIndex >= catalogCount) return;
  s.forceExclude.set(catalogIndex, false);
  const RuleEval ev = evalRule(catalog[catalogIndex], s.vars);
  s.forceInclude.set(catalogIndex, !ev.included);
}

enum class RowKind : uint8_t {
  CatHeader = 0,
  ItemRow,
  BeautyToggle,
  BeautyChildRow,
  ExitHeader,
  ExitRow,
  ExcludedHeader,
  ExcludedRow,
};

struct PageRow {
  RowKind kind = RowKind::ItemRow;
  int16_t index = -1;       // index into ChecklistResult::included/excluded, Category, or exit index
  int16_t count = 0;        // category count / done count
  int16_t total = 0;        // total count for beauty / exit headers
  int16_t height = 0;
  bool continuation = false;
};

struct PageSlice {
  int16_t start = 0;
  int16_t count = 0;
};

struct LayoutPlan {
  PageRow rows[kMaxTotalRows]{};
  int rowCount = 0;
  PageSlice pages[kMaxPages]{};
  int pageCount = 1;
};

inline void pushRow(LayoutPlan& plan, const PageRow& r) {
  if (plan.rowCount < kMaxTotalRows) {
    plan.rows[plan.rowCount++] = r;
  }
}

// Build paginated rows matching my_mod/specs/viaggio.md §3.2:
// - Never cuts a row in half.
// - Never leaves an orphan header at the bottom of a page.
// - Counts "(continua)" header height (32 px) inside the pagination loop
//   whenever "Prima di uscire" or "Esclusi dalla formula" continues onto the next page.
inline void buildLayoutPlan(const State& s, const ChecklistResult& cl, LayoutPlan& out) {
  out.rowCount = 0;
  out.pageCount = 0;

  PageRow stream[kMaxTotalRows]{};
  int streamCount = 0;
  auto add = [&](const PageRow& r) {
    if (streamCount < kMaxTotalRows) stream[streamCount++] = r;
  };

  // Regular categories (Doc, Abbigliamento, Elegante, Beauty toggle+children, Comfort, Tech)
  for (int c = 0; c < static_cast<int>(Category::Count); ++c) {
    const Category cat = static_cast<Category>(c);
    if (cat == Category::Beauty) {
      if (cl.beautyTotal == 0) continue;
      int visibleChildren = 0;
      for (int i = 0; i < cl.includedCount; ++i) {
        if (cl.included[i].category != Category::Beauty) continue;
        if (s.onlyMissing && cl.included[i].checked) continue;
        ++visibleChildren;
      }
      if (s.onlyMissing && visibleChildren == 0) continue;
      add({RowKind::BeautyToggle, 0, static_cast<int16_t>(cl.beautyDone), static_cast<int16_t>(cl.beautyTotal),
           kBeautyToggleH, false});
      if (s.beautyExpanded) {
        for (int i = 0; i < cl.includedCount; ++i) {
          if (cl.included[i].category != Category::Beauty) continue;
          if (s.onlyMissing && cl.included[i].checked) continue;
          add({RowKind::BeautyChildRow, static_cast<int16_t>(i), 0, 0, kItemRowH, false});
        }
      }
      continue;
    }

    int catCount = 0;
    for (int i = 0; i < cl.includedCount; ++i) {
      if (cl.included[i].category != cat) continue;
      if (s.onlyMissing && cl.included[i].checked) continue;
      ++catCount;
    }
    if (catCount == 0) continue;
    add({RowKind::CatHeader, static_cast<int16_t>(c), static_cast<int16_t>(catCount), 0, kCatHeaderH, false});
    for (int i = 0; i < cl.includedCount; ++i) {
      if (cl.included[i].category != cat) continue;
      if (s.onlyMissing && cl.included[i].checked) continue;
      add({RowKind::ItemRow, static_cast<int16_t>(i), 0, 0, kItemRowH, false});
    }
  }

  // Exit checklist ("Prima di uscire di casa")
  {
    int exitVisible = 0;
    for (int i = 0; i < kExitItemsCount; ++i) {
      const bool done = (s.exitChecked & (1U << i)) != 0;
      if (s.onlyMissing && done) continue;
      ++exitVisible;
    }
    if (exitVisible > 0) {
      add({RowKind::ExitHeader, 0, static_cast<int16_t>(cl.exitDone), kExitItemsCount, kSpecialHeaderH, false});
      for (int i = 0; i < kExitItemsCount; ++i) {
        const bool done = (s.exitChecked & (1U << i)) != 0;
        if (s.onlyMissing && done) continue;
        add({RowKind::ExitRow, static_cast<int16_t>(i), 0, 0, kItemRowH, false});
      }
    }
  }

  // Excluded items ("Esclusi dalla formula") - hidden only when empty
  if (cl.excludedCount > 0 && !s.onlyMissing) {
    add({RowKind::ExcludedHeader, 0, static_cast<int16_t>(cl.excludedCount), 0, kSpecialHeaderH, false});
    for (int i = 0; i < cl.excludedCount; ++i) {
      add({RowKind::ExcludedRow, static_cast<int16_t>(i), 0, 0, kExcludedRowH, false});
    }
  }

  const int maxH = (s.vars.transport == Transport::AereoMano) ? kMaxListHWithAlert : kMaxListHNoAlert;
  int curH = 0;
  int pageStart = 0;

  auto flushPage = [&]() {
    if (out.rowCount > pageStart && out.pageCount < kMaxPages) {
      out.pages[out.pageCount++] =
          PageSlice{static_cast<int16_t>(pageStart), static_cast<int16_t>(out.rowCount - pageStart)};
    }
    pageStart = out.rowCount;
    curH = 0;
  };

  for (int i = 0; i < streamCount; ++i) {
    const PageRow& r = stream[i];
    const bool isHeader = (r.kind == RowKind::CatHeader || r.kind == RowKind::ExitHeader ||
                           r.kind == RowKind::ExcludedHeader);

    // Avoid orphan headers at bottom of a page: require header + first item to fit together.
    int needed = r.height;
    if (isHeader && i + 1 < streamCount) {
      needed += stream[i + 1].height;
    }

    if (curH > 0 && curH + needed > maxH) {
      flushPage();
      // If a continuation page starts inside Exit or Excluded rows, prepend "(continua)" header
      // inside the loop so its 32px height is strictly accounted for in curH.
      if (r.kind == RowKind::ExitRow) {
        const PageRow cont{RowKind::ExitHeader, 0, static_cast<int16_t>(cl.exitDone), kExitItemsCount, kSpecialHeaderH,
                           true};
        pushRow(out, cont);
        curH += cont.height;
      } else if (r.kind == RowKind::ExcludedRow) {
        const PageRow cont{RowKind::ExcludedHeader, 0, static_cast<int16_t>(cl.excludedCount), 0, kSpecialHeaderH,
                           true};
        pushRow(out, cont);
        curH += cont.height;
      }
    }

    pushRow(out, r);
    curH += r.height;
  }

  flushPage();
  if (out.pageCount == 0) {
    out.pages[0] = PageSlice{0, 0};
    out.pageCount = 1;
  }
}

inline void formatStandbyStatus(const State& s, const ChecklistResult& cl, char* buf, size_t bufSize) {
  if (!buf || bufSize == 0) return;
  if (s.screen == 2) {
    std::snprintf(buf, bufSize, "%d / %d spuntate", cl.totalDone, cl.includedCount);
  } else {
    std::snprintf(buf, bufSize, "%d gg · %s · %s", s.vars.days, placeLabel(s.vars.place),
                  transportLabel(s.vars.transport));
  }
}

}  // namespace viaggiatore
