#pragma once

// reTerminal Sticky Mod — logica UX minimalista per Sudoku (freestanding C++17).
//
// Contiene esclusivamente tipi puri e funzioni senza dipendenze da Arduino o
// GfxRenderer, cosi puo essere testata in host-tests/sudoku su PC senza hardware:
//   - Sole 3 difficolta esperte: DIFFICILE (Hard), MOLTO DIFFICILE (Expert),
//     ESTREMO (pack verificato offline con trasformazioni isomorfe istantanee).
//   - Doppio flusso ibrido: Casella->Numero, Numero->Caselle,
//     Matita->Numero->Caselle, deselezione toccando fuori dal campo.
//   - Orologino nascosto di default, live 1s solo quando visibile.
//   - Record + storico ultimi 100 tempi per difficolta + calcolo percentile
//     (personale reale con >= 3 partite, curva log-normale globale per 1-2).

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "SudokuExtremePack.h"
#include "SudokuGame.h"

namespace sudoku_sticky {

namespace sk = sudoku;

enum class Diff : uint8_t {
  Hard = 0,      // Level::Hard nativo (Naked/Hidden Pair)
  VeryHard = 1,  // Level::Expert nativo (Triple, X-Wing, XY-Wing, Swordfish)
  Extreme = 2,   // Pack verificato offline (soluzione unica, SE 7+)
};
enum class DigitFont : uint8_t {
  Sans = 0,      // Noto Sans (morbido, arrotondato, 1 e 7 ben distinti)
  Serif = 1,     // Noto Serif 1-bit (leggero, pulito, classico)
  Classico = 2,  // Instrument Serif 1-bit (editoriale slanciato)
  Minimal = 3,   // Tratti geometrici ultra-sottili 1-bit
};
constexpr int kDigitFontCount = 4;

constexpr DigitFont clampDigitFont(const int raw) {
  if (raw == 1) return DigitFont::Serif;
  if (raw == 2) return DigitFont::Classico;
  if (raw == 3) return DigitFont::Minimal;
  return DigitFont::Sans;
}

constexpr const char* digitFontLabel(const DigitFont f) {
  switch (f) {
    case DigitFont::Sans:
      return "SANS";
    case DigitFont::Serif:
      return "SERIF";
    case DigitFont::Classico:
      return "CLASSICO";
    case DigitFont::Minimal:
      return "MINIMAL";
  }
  return "SANS";
}

constexpr int kDiffCount = 3;
constexpr int kMaxSavedTimes = 100;

constexpr int diffIndex(const Diff diff) { return static_cast<int>(diff); }

constexpr Diff clampDiff(const int raw) {
  if (raw == 1) return Diff::VeryHard;
  if (raw == 2) return Diff::Extreme;
  return Diff::Hard;
}

constexpr const char* diffLabel(const Diff diff) {
  switch (diff) {
    case Diff::Hard:
      return "DIFFICILE";
    case Diff::VeryHard:
      return "MOLTO DIFFICILE";
    case Diff::Extreme:
      return "ESTREMO";
  }
  return "DIFFICILE";
}

constexpr const char* diffShort(const Diff diff) {
  switch (diff) {
    case Diff::Hard:
      return "DIFF.";
    case Diff::VeryHard:
      return "M.DIFF.";
    case Diff::Extreme:
      return "ESTR.";
  }
  return "DIFF.";
}

constexpr const char* diffSubtitle(const Diff diff) {
  switch (diff) {
    case Diff::Hard:
      return "Coppie nude / nascoste";
    case Diff::VeryHard:
      return "Triple, X-Wing, XY-Wing, Swordfish";
    case Diff::Extreme:
      return "Archivio curato offline (SE 7+)";
  }
  return "Coppie nude / nascoste";
}

constexpr sk::Level coreLevelFor(const Diff diff) {
  switch (diff) {
    case Diff::Hard:
      return sk::Level::Hard;
    case Diff::VeryHard:
    case Diff::Extreme:
      return sk::Level::Expert;
  }
  return sk::Level::Hard;
}

// Record e storico dei tempi (ultimi 100 completamenti per difficolta).
// Allocato come membro dell'Activity (heap), MAI sullo stack di loop()/render().
struct Records {
  uint16_t solved[kDiffCount] = {};
  uint32_t bestMs[kDiffCount] = {};
  uint16_t timeCount[kDiffCount] = {};
  uint16_t timeNext[kDiffCount] = {};
  uint32_t timesSec[kDiffCount][kMaxSavedTimes] = {};
};

inline int totalSolved(const Records& rec) {
  int total = 0;
  for (int i = 0; i < kDiffCount; ++i) total += rec.solved[i];
  return total;
}

// Registra una vittoria. Ritorna true se e il nuovo miglior tempo per quella difficolta.
inline bool recordSolve(Records& rec, const Diff diff, const uint32_t elapsedMs) {
  const int idx = diffIndex(diff);
  if (rec.solved[idx] < 0xFFFF) ++rec.solved[idx];

  const bool isNewBest = rec.bestMs[idx] == 0 || elapsedMs < rec.bestMs[idx];
  if (isNewBest) rec.bestMs[idx] = elapsedMs;

  const uint32_t sec = elapsedMs < 1000u ? 1u : (elapsedMs / 1000u);
  const uint16_t slot = rec.timeNext[idx] % kMaxSavedTimes;
  rec.timesSec[idx][slot] = sec;
  rec.timeNext[idx] = static_cast<uint16_t>((slot + 1) % kMaxSavedTimes);
  if (rec.timeCount[idx] < kMaxSavedTimes) ++rec.timeCount[idx];

  return isNewBest;
}

inline double erfApprox(const double x) {
  const double sign = x < 0.0 ? -1.0 : 1.0;
  const double ax = x < 0.0 ? -x : x;
  const double t = 1.0 / (1.0 + 0.3275911 * ax);
  const double y = 1.0 - (((((1.061405429 * t - 1.453152027) * t) + 1.421413741) * t - 0.284496736) * t + 0.254829592) *
                             t * std::exp(-ax * ax);
  return sign * y;
}

struct PercentileResult {
  int percentile = 50;  // 1..99 (piu alto = piu veloce)
  int topPercent = 50;  // 1..99 (100 - percentile)
  bool personal = false;
  int sampleCount = 0;
};

// Calcola il percentile di posizionamento per la specifica difficolta.
// - Con >= 3 partite vinte locali: percentile personale reale sui tuoi tempi.
// - Con < 3 partite: stima su curva log-normale di riferimento (etichettata).
inline PercentileResult computePercentile(const Records& rec, const Diff diff, const uint32_t elapsedMs) {
  const int idx = diffIndex(diff);
  const uint32_t sec = elapsedMs < 1000u ? 1u : (elapsedMs / 1000u);
  const int n = rec.timeCount[idx];

  PercentileResult res{};
  if (n >= 3) {
    int slowerOrEqual = 0;
    for (int i = 0; i < n; ++i) {
      if (rec.timesSec[idx][i] >= sec) ++slowerOrEqual;
    }
    int pct = static_cast<int>((slowerOrEqual * 100 + n / 2) / n);
    if (pct < 1) pct = 1;
    if (pct > 99) pct = 99;
    res.percentile = pct;
    res.topPercent = 100 - pct < 1 ? 1 : (100 - pct);
    res.personal = true;
    res.sampleCount = n;
    return res;
  }

  // Curve log-normali di riferimento (mediane ~13 min, ~23 min, ~40 min).
  double mu = 6.65929;     // ln(780)
  double sigma = 0.42;
  if (diff == Diff::VeryHard) {
    mu = 7.22984;          // ln(1380)
    sigma = 0.45;
  } else if (diff == Diff::Extreme) {
    mu = 7.78322;          // ln(2400)
    sigma = 0.48;
  }
  const double z = (std::log(static_cast<double>(sec)) - mu) / (sigma * 1.4142135623730951);
  const double cdf = 0.5 * (1.0 + erfApprox(z));
  int pct = static_cast<int>(std::lround((1.0 - cdf) * 100.0));
  if (pct < 1) pct = 1;
  if (pct > 99) pct = 99;
  res.percentile = pct;
  res.topPercent = 100 - pct < 1 ? 1 : (100 - pct);
  res.personal = false;
  res.sampleCount = n;
  return res;
}

// Formatta MM:SS (o H:MM:SS oltre l'ora). Usa "--:--" per ms == 0 se `dashIfZero`.
inline void formatTime(const uint32_t ms, char* out, const int size, const bool dashIfZero = false) {
  if (dashIfZero && ms == 0) {
    std::snprintf(out, static_cast<size_t>(size), "--:--");
    return;
  }
  const uint32_t sec = ms / 1000u;
  const uint32_t hours = sec / 3600u;
  if (hours > 0) {
    std::snprintf(out, static_cast<size_t>(size), "%u:%02u:%02u", hours, (sec / 60u) % 60u, sec % 60u);
    return;
  }
  std::snprintf(out, static_cast<size_t>(size), "%02u:%02u", sec / 60u, sec % 60u);
}

// Stato transitorio dell'input UX minimalista.
struct InputState {
  int selectedCell = sk::kNoCell;  // kNoCell oppure 0..80
  int activeNum = -1;              // -1 nessuno, 0 cancella, 1..9 cifra
  bool pencilMode = false;
  bool showClock = false;
};

// Applica scrittura "carta e penna pura":
// - zero auto-cancellazione note nelle celle vicine
// - zero evidenziazione automatica conflitti
// - ogni modifica salva un passo di undo
inline bool applyWrite(sk::Game& game, const int cell, const int num, const bool pencilMode) {
  if (cell < 0 || cell >= sk::kCells || sk::isGiven(game, cell) || game.solvedFlag != 0) return false;
  if (num < 0 || num > sk::kSize) return false;

  sk::pushUndo(game, cell);
  if (num == 0) {
    game.entry[cell] = 0;
    game.note[cell] = 0;
  } else if (pencilMode) {
    game.entry[cell] = 0;
    game.note[cell] = static_cast<sk::Mask>(game.note[cell] ^ sk::bitFor(num));
  } else {
    game.entry[cell] = (game.entry[cell] == static_cast<uint8_t>(num)) ? 0 : static_cast<uint8_t>(num);
    game.note[cell] = 0;
  }
  if (sk::isSolved(game)) game.solvedFlag = 1;
  return true;
}

// Ritorna true se lo stato visibile e cambiato (serve refresh schermo).
inline bool onCellTap(sk::Game& game, InputState& st, const int cell) {
  if (cell < 0 || cell >= sk::kCells || game.solvedFlag != 0) return false;
  // Flusso 2: numero gia attivo -> applica subito alla casella (se non fissa).
  if (st.activeNum != -1) {
    if (sk::isGiven(game, cell)) return false;
    return applyWrite(game, cell, st.activeNum, st.pencilMode);
  }
  // Flusso 1: nessun numero attivo -> seleziona o deseleziona la casella.
  st.selectedCell = (st.selectedCell == cell) ? sk::kNoCell : cell;
  return true;
}

// Ritorna true se e stata scritta una cifra (da salvare su SD).
inline bool onNumTap(sk::Game& game, InputState& st, const int num, bool& outMutatedBoard) {
  outMutatedBoard = false;
  if (num < 0 || num > sk::kSize || game.solvedFlag != 0) return false;
  // Flusso 1: casella selezionata -> scrivi subito.
  if (st.selectedCell != sk::kNoCell) {
    outMutatedBoard = applyWrite(game, st.selectedCell, num, st.pencilMode);
    return true;
  }
  // Flusso 2: nessuna casella -> blocca/sblocca numero per applicazione multipla.
  st.activeNum = (st.activeNum == num) ? -1 : num;
  return true;
}

inline void onTogglePencil(InputState& st) {
  st.pencilMode = !st.pencilMode;
  // Attivando Matita, libera eventuale singola casella cosi si entra subito
  // nel flusso Matita -> Numero -> Caselle.
  if (st.pencilMode) st.selectedCell = sk::kNoCell;
}

inline bool onDeselect(InputState& st) {
  if (st.selectedCell == sk::kNoCell && st.activeNum == -1) return false;
  st.selectedCell = sk::kNoCell;
  st.activeNum = -1;
  return true;
}

// Helper: verifica se un'offerta di menu puo riprendere la partita salvata.
inline bool canResume(const bool hasGame, const sk::Game& game, const Diff activeDiff, const Diff menuDiff) {
  return hasGame && game.solvedFlag == 0 && activeDiff == menuDiff;
}

}  // namespace sudoku_sticky
