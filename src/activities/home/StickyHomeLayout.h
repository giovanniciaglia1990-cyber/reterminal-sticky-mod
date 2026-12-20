#pragma once

#include <cstdio>
#include <ctime>

// Geometria e formattazione pura per la Home 20% / 60% / 20% (480x800 verticale)
// definita in my_mod/specs/core-system.md e validata in my_mod/prototypes/core-system.html.
namespace sticky_home {

constexpr int kMargin = 16;
constexpr int kButtonCount = 4;
constexpr int kButtonGap = 16;
constexpr int kCardPadX = 16;
constexpr int kCardPadY = 14;

enum class MenuSlot : int {
  EReader = 0,
  Apps = 1,
  Games = 2,
  Settings = 3,
};

inline const char* menuLabel(const MenuSlot slot) {
  switch (slot) {
    case MenuSlot::EReader:
      return "E-Reader";
    case MenuSlot::Apps:
      return "Applicazioni";
    case MenuSlot::Games:
      return "Giochi";
    case MenuSlot::Settings:
      return "Impostazioni";
  }
  return "";
}

struct Bands {
  int topY;
  int topH;
  int centerY;
  int centerH;
  int bottomY;
  int bottomH;
  int buttonX;
  int buttonW;
  int buttonH;
  int buttonStartY;
};

inline Bands computeBands(const int pageW, const int pageH) {
  Bands b{};
  b.topY = 0;
  b.topH = (pageH * 20) / 100;       // 160 px su 800
  b.bottomH = (pageH * 20) / 100;    // 160 px su 800
  b.centerY = b.topH;                // 160 px
  b.centerH = pageH - b.topH - b.bottomH;  // 480 px
  b.bottomY = b.centerY + b.centerH; // 640 px

  b.buttonX = kMargin;
  b.buttonW = pageW - 2 * kMargin;
  constexpr int kInnerPadY = 20;
  const int usableH = b.centerH - 2 * kInnerPadY - (kButtonCount - 1) * kButtonGap;
  b.buttonH = usableH / kButtonCount;  // ~98 px su 800
  b.buttonStartY = b.centerY + kInnerPadY;
  return b;
}

inline int buttonTopY(const Bands& b, const int index) { return b.buttonStartY + index * (b.buttonH + kButtonGap); }

inline bool isEnabled() { return true; }

inline int buttonAt(const Bands& b, const int x, const int y) {
  if (x < b.buttonX || x >= b.buttonX + b.buttonW) return -1;
  for (int i = 0; i < kButtonCount; ++i) {
    const int top = buttonTopY(b, i);
    if (y >= top && y < top + b.buttonH) return i;
  }
  return -1;
}

inline bool inResumeCard(const Bands& b, const int y) { return y >= b.bottomY && y < b.bottomY + b.bottomH; }

// Restituisce il numero di settimana ISO 8601 (1..53) senza dipendere da %V di newlib.
inline int isoWeekNumber(const struct tm& t) {
  const int yday = t.tm_yday;  // 0..365
  // Converte tm_wday (0=Dom..6=Sab) in ISO (0=Lun..6=Dom).
  const int wday = (t.tm_wday + 6) % 7;
  // Giovedì della settimana corrente (giorno dell'anno).
  const int thursday = yday - wday + 3;
  if (thursday < 0) {
    // Ultima settimana dell'anno precedente: 52 o 53.
    const int prevYear = t.tm_year + 1899;
    const bool prevLeap = (prevYear % 4 == 0 && prevYear % 100 != 0) || (prevYear % 400 == 0);
    const int daysInPrev = prevLeap ? 366 : 365;
    const int prevThursday = thursday + daysInPrev;
    return prevThursday / 7 + 1;
  }
  const int year = t.tm_year + 1900;
  const bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
  const int daysInYear = leap ? 366 : 365;
  if (thursday >= daysInYear) {
    return 1;
  }
  return thursday / 7 + 1;
}

// Formatta la data italiana compatta come nel prototipo: "Dom 20 Dic 2026".
inline void formatItalianDate(const struct tm& t, char* out, const size_t outSize) {
  static constexpr const char* kDays[7] = {"Dom", "Lun", "Mar", "Mer", "Gio", "Ven", "Sab"};
  static constexpr const char* kMonths[12] = {"Gen", "Feb", "Mar", "Apr", "Mag", "Giu",
                                              "Lug", "Ago", "Set", "Ott", "Nov", "Dic"};
  const int w = (t.tm_wday >= 0 && t.tm_wday < 7) ? t.tm_wday : 0;
  const int m = (t.tm_mon >= 0 && t.tm_mon < 12) ? t.tm_mon : 0;
  snprintf(out, outSize, "%s %d %s %d", kDays[w], t.tm_mday, kMonths[m], t.tm_year + 1900);
}

inline void formatIsoWeek(const struct tm& t, char* out, const size_t outSize) {
  snprintf(out, outSize, "W%02d", isoWeekNumber(t));
}

}  // namespace sticky_home
