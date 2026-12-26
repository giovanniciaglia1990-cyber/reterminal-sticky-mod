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
constexpr int kTopTimesCount = 10;

constexpr const char* diffSyncKey(const Diff diff) {
  switch (diff) {
    case Diff::Hard:
      return "hard";
    case Diff::VeryHard:
      return "very_hard";
    case Diff::Extreme:
      return "extreme";
  }
  return "hard";
}

inline Diff diffFromSyncKey(const char* key) {
  if (!key) return Diff::Hard;
  if (key[0] == 'v' || key[0] == 'm') return Diff::VeryHard;  // "very_hard" or legacy "medium"
  if (key[0] == 'e') {
    // Distinguish "extreme" vs legacy "easy"
    return (key[1] == 'x') ? Diff::Extreme : Diff::Hard;
  }
  return Diff::Hard;
}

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

// Restituisce fino a 10 migliori tempi (in secondi, ordinati crescenti) per difficolta.
inline int getTopTimes(const Records& rec, const Diff diff, uint32_t outSec[kTopTimesCount]) {
  const int idx = diffIndex(diff);
  const int n = rec.timeCount[idx] > kMaxSavedTimes ? kMaxSavedTimes : rec.timeCount[idx];
  uint32_t tmp[kMaxSavedTimes];
  int valid = 0;
  for (int i = 0; i < n; ++i) {
    if (rec.timesSec[idx][i] > 0) tmp[valid++] = rec.timesSec[idx][i];
  }
  if (valid == 0 && rec.bestMs[idx] > 0) {
    const uint32_t sec = rec.bestMs[idx] < 1000u ? 1u : (rec.bestMs[idx] / 1000u);
    tmp[valid++] = sec;
  }
  // Insertion sort (al massimo 100 elementi, zero allocazioni).
  for (int i = 1; i < valid; ++i) {
    const uint32_t v = tmp[i];
    int j = i - 1;
    while (j >= 0 && tmp[j] > v) {
      tmp[j + 1] = tmp[j];
      --j;
    }
    tmp[j + 1] = v;
  }
  const int take = valid < kTopTimesCount ? valid : kTopTimesCount;
  for (int i = 0; i < take; ++i) outSec[i] = tmp[i];
  return take;
}

inline uint32_t averageTimeSec(const Records& rec, const Diff diff) {
  const int idx = diffIndex(diff);
  const int n = rec.timeCount[idx] > kMaxSavedTimes ? kMaxSavedTimes : rec.timeCount[idx];
  uint64_t sum = 0;
  int valid = 0;
  for (int i = 0; i < n; ++i) {
    if (rec.timesSec[idx][i] > 0) {
      sum += rec.timesSec[idx][i];
      ++valid;
    }
  }
  if (valid == 0) return rec.bestMs[idx] > 0 ? (rec.bestMs[idx] / 1000u) : 0u;
  return static_cast<uint32_t>((sum + static_cast<uint64_t>(valid / 2)) / static_cast<uint64_t>(valid));
}

// Merge monotonico dei record (best, storico tempi, conteggio vinti):
// non perde MAI un record o un tempo vinto su uno dei due dispositivi.
// Ritorna true se almeno un campo locale e stato aggiornato.
// Se `outLocalHasExtra` != nullptr, indica se il locale ha dati piu ricchi/veloci del remoto.
inline bool mergeRecordsData(Records& local, const uint32_t remoteBestSec[kDiffCount],
                             const uint16_t remoteSolved[kDiffCount],
                             const uint32_t remoteHist[kDiffCount][kMaxSavedTimes],
                             const uint16_t remoteHistCount[kDiffCount],
                             bool* outLocalHasExtra = nullptr) {
  bool localChanged = false;
  bool localExtra = false;

  for (int i = 0; i < kDiffCount; ++i) {
    const int locCount0 = local.timeCount[i] > kMaxSavedTimes ? kMaxSavedTimes : local.timeCount[i];
    const int remCount = remoteHistCount[i] > kMaxSavedTimes ? kMaxSavedTimes : remoteHistCount[i];

    // Controlla se il locale ha best piu veloce, piu vinti o tempi assenti nel remoto.
    if (local.bestMs[i] > 0) {
      const uint32_t locBestSec = local.bestMs[i] < 1000u ? 1u : (local.bestMs[i] / 1000u);
      if (remoteBestSec[i] == 0 || locBestSec < remoteBestSec[i]) localExtra = true;
    }
    if (local.solved[i] > remoteSolved[i]) localExtra = true;
    for (int a = 0; a < locCount0 && !localExtra; ++a) {
      const uint32_t v = local.timesSec[i][a];
      if (v == 0) continue;
      int locOcc = 0, remOcc = 0;
      for (int k = 0; k < locCount0; ++k) {
        if (local.timesSec[i][k] == v) ++locOcc;
      }
      for (int k = 0; k < remCount; ++k) {
        if (remoteHist[i][k] == v) ++remOcc;
      }
      if (locOcc > remOcc) localExtra = true;
    }

    // 1. Unione multiset dei tempi da remoteHist verso local.timesSec.
    auto appendTime = [&](const uint32_t sec) {
      if (sec == 0) return;
      const uint16_t slot = local.timeNext[i] % kMaxSavedTimes;
      local.timesSec[i][slot] = sec;
      local.timeNext[i] = static_cast<uint16_t>((slot + 1) % kMaxSavedTimes);
      if (local.timeCount[i] < kMaxSavedTimes) ++local.timeCount[i];
      localChanged = true;
    };

    for (int r = 0; r < remCount; ++r) {
      const uint32_t v = remoteHist[i][r];
      if (v == 0) continue;
      bool seenEarlier = false;
      for (int p = 0; p < r; ++p) {
        if (remoteHist[i][p] == v) {
          seenEarlier = true;
          break;
        }
      }
      if (seenEarlier) continue;

      int remOcc = 0;
      for (int k = r; k < remCount; ++k) {
        if (remoteHist[i][k] == v) ++remOcc;
      }
      const int curCount = local.timeCount[i] > kMaxSavedTimes ? kMaxSavedTimes : local.timeCount[i];
      int locOcc = 0;
      for (int k = 0; k < curCount; ++k) {
        if (local.timesSec[i][k] == v) ++locOcc;
      }
      for (int add = locOcc; add < remOcc; ++add) {
        appendTime(v);
      }
    }

    // 2. Miglior tempo (best_times) dal remoto, garantendo che compaia anche nello storico Top 10.
    if (remoteBestSec[i] > 0) {
      const uint32_t bMs = remoteBestSec[i] * 1000u;
      if (local.bestMs[i] == 0 || bMs < local.bestMs[i]) {
        local.bestMs[i] = bMs;
        localChanged = true;
      }
      bool bestInHist = false;
      const int curCount = local.timeCount[i] > kMaxSavedTimes ? kMaxSavedTimes : local.timeCount[i];
      for (int k = 0; k < curCount; ++k) {
        if (local.timesSec[i][k] == remoteBestSec[i]) {
          bestInHist = true;
          break;
        }
      }
      if (!bestInHist) {
        appendTime(remoteBestSec[i]);
      }
    }

    // 3. Assicura che bestMs rifletta anche l'eventuale tempo piu veloce nello storico.
    const int finalCount = local.timeCount[i] > kMaxSavedTimes ? kMaxSavedTimes : local.timeCount[i];
    for (int k = 0; k < finalCount; ++k) {
      const uint32_t s = local.timesSec[i][k];
      if (s > 0 && (local.bestMs[i] == 0 || s * 1000u < local.bestMs[i])) {
        local.bestMs[i] = s * 1000u;
        localChanged = true;
      }
    }

    // 4. Conteggio vinti >= max(local, remote, timeCount).
    uint16_t maxSolved = local.solved[i];
    if (remoteSolved[i] > maxSolved) maxSolved = remoteSolved[i];
    if (local.timeCount[i] > maxSolved) maxSolved = local.timeCount[i];
    if (maxSolved > local.solved[i]) {
      local.solved[i] = maxSolved;
      localChanged = true;
    }
  }

  if (outLocalHasExtra) *outLocalHasExtra = localExtra;
  return localChanged;
}

// Piccolo risolutore backtracking MRV per ricostruire puzzle.solution[81] quando
// un JSON remoto (es. da Tolino) invia solo initial_grid senza solution_grid.
inline bool solveBacktrackRec(uint8_t board[sk::kCells], uint16_t rowMask[9], uint16_t colMask[9],
                              uint16_t boxMask[9]) {
  int bestCell = -1;
  uint16_t bestCands = 0;
  int bestCount = 10;
  for (int c = 0; c < sk::kCells; ++c) {
    if (board[c] != 0) continue;
    const int r = c / 9;
    const int col = c % 9;
    const int b = (r / 3) * 3 + (col / 3);
    const uint16_t used = static_cast<uint16_t>(rowMask[r] | colMask[col] | boxMask[b]);
    const uint16_t cands = static_cast<uint16_t>(0x1FFu & ~used);
    if (cands == 0) return false;
    int cnt = 0;
    for (uint16_t m = cands; m; m &= static_cast<uint16_t>(m - 1)) ++cnt;
    if (cnt < bestCount) {
      bestCount = cnt;
      bestCell = c;
      bestCands = cands;
      if (cnt == 1) break;
    }
  }
  if (bestCell == -1) return true;
  const int r = bestCell / 9;
  const int col = bestCell % 9;
  const int b = (r / 3) * 3 + (col / 3);
  for (int d = 1; d <= 9; ++d) {
    const uint16_t bit = static_cast<uint16_t>(1u << (d - 1));
    if (!(bestCands & bit)) continue;
    board[bestCell] = static_cast<uint8_t>(d);
    rowMask[r] |= bit;
    colMask[col] |= bit;
    boxMask[b] |= bit;
    if (solveBacktrackRec(board, rowMask, colMask, boxMask)) return true;
    board[bestCell] = 0;
    rowMask[r] &= static_cast<uint16_t>(~bit);
    colMask[col] &= static_cast<uint16_t>(~bit);
    boxMask[b] &= static_cast<uint16_t>(~bit);
  }
  return false;
}

inline bool solveBacktrack(const uint8_t given[sk::kCells], uint8_t outSolution[sk::kCells]) {
  uint16_t rowMask[9] = {};
  uint16_t colMask[9] = {};
  uint16_t boxMask[9] = {};
  for (int c = 0; c < sk::kCells; ++c) {
    const uint8_t v = given[c];
    outSolution[c] = v;
    if (v == 0) continue;
    if (v > 9) return false;
    const int r = c / 9;
    const int col = c % 9;
    const int b = (r / 3) * 3 + (col / 3);
    const uint16_t bit = static_cast<uint16_t>(1u << (v - 1));
    if ((rowMask[r] | colMask[col] | boxMask[b]) & bit) return false;
    rowMask[r] |= bit;
    colMask[col] |= bit;
    boxMask[b] |= bit;
  }
  return solveBacktrackRec(outSolution, rowMask, colMask, boxMask);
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

// Helper: verifica se lo slot della difficolta selezionata nel menu ha una partita riprendibile.
inline bool canResumeSlot(const bool hasSlot, const sk::Game& slotGame) {
  return hasSlot && slotGame.solvedFlag == 0;
}

// Compatibilita con eventuali test esistenti.
inline bool canResume(const bool hasGame, const sk::Game& game, const Diff activeDiff, const Diff menuDiff) {
  return hasGame && game.solvedFlag == 0 && activeDiff == menuDiff;
}

}  // namespace sudoku_sticky
