#pragma once

#include <cstddef>
#include <cstdint>

#include "IndovinellaRiddles.h"

namespace indovinella {

enum class Difficulty : uint8_t { Acuto = 0, Enigma = 1, Sfinge = 2 };
constexpr int kDifficultyCount = 3;

enum class Category : uint8_t {
  Logica = 0,
  Laterale = 1,
  Visivo = 2,
  Numerico = 3,
  Verbale = 4,
  Riflesso = 5,
};
constexpr int kCategoryCount = 6;
constexpr int kFreeCategoryCount = 5;

enum class CategoryFilter : uint8_t {
  Random = 0,
  Logica = 1,
  Laterale = 2,
  Visivo = 3,
  Numerico = 4,
  Verbale = 5,
  Riflesso = 6,
};
constexpr int kCategoryFilterCount = 7;

enum class Phase : uint8_t {
  Menu = 0,
  Playing = 1,
  Solution = 2,
  SprintSummary = 3,
  Archive = 4,
};

enum class ArchiveTab : uint8_t { Residui = 0, Profilo = 1, Top10 = 2 };
constexpr int kArchiveTabCount = 3;

enum class KeyboardMode : uint8_t { Alpha = 0, Numeric = 1 };

enum class SubmitOutcome : uint8_t { Empty = 0, Wrong = 1, Correct = 2, SprintFinished = 3 };

constexpr int kMaxInputLen = 20;
constexpr int kSprintLength = 5;
constexpr int kMaxRecords = 10;

struct SprintRecord {
  uint8_t correct = 0;
  uint8_t total = kSprintLength;
  uint16_t elapsedSec = 0;
  uint16_t points = 0;
};

struct Stats {
  uint8_t solvedMask[16] = {};  // 128-bit bitset for kRiddleCount (120)
  uint16_t catAttempted[kCategoryCount] = {};
  uint16_t catSolved[kCategoryCount] = {};
  uint16_t catSolvedPure[kCategoryCount] = {};
  uint32_t riflessoTotalSec = 0;
  uint16_t riflessoCount = 0;
  uint16_t currentStreak = 0;
  uint16_t bestStreak = 0;
  uint8_t recordCount[kDifficultyCount] = {};
  SprintRecord records[kDifficultyCount][kMaxRecords] = {};

  bool isSolved(int id) const {
    if (id < 0 || id >= kRiddleCount) return false;
    return (solvedMask[id >> 3] & (1u << (id & 7))) != 0;
  }
  void markSolved(int id) {
    if (id < 0 || id >= kRiddleCount) return;
    solvedMask[id >> 3] |= static_cast<uint8_t>(1u << (id & 7));
  }
  void clearSolved() {
    for (int i = 0; i < 16; ++i) solvedMask[i] = 0;
  }
};

const char* difficultyName(Difficulty d);
const char* difficultySubLabel(Difficulty d);
const char* categoryName(Category c);
const char* categoryCognitiveDesc(Category c);

// Semantic-tolerant Italian answer normalization & validation (100% offline, zero heap).
void normalizeAnswer(const char* src, char* dst, size_t cap);
bool validateAnswer(const char* userInput, const char* acceptedPipeList);
int damerauLevenshtein(const char* a, const char* b);

// Serialization for /.crosspoint/indovinella.cfg
size_t packStats(const Stats& st, char* out, size_t cap);
bool unpackStats(const char* in, Stats& st);

class Game {
 public:
  Game();

  // Navigation
  void openMenu();
  void openArchive(ArchiveTab tab = ArchiveTab::Residui);
  void setArchiveTab(ArchiveTab tab);
  void setTop10Difficulty(Difficulty d);

  // Menu configuration
  void setDifficulty(Difficulty d);
  void setCategoryFilter(CategoryFilter f);
  Difficulty difficulty() const { return difficulty_; }
  CategoryFilter categoryFilter() const { return categoryFilter_; }

  // Starting & advancing games
  bool startPlay(uint32_t seed);
  bool nextRiddle(uint32_t seed);
  void resetSolvedProgress();

  // Input during Playing phase
  void appendChar(char ch);
  void backspace();
  void clearInput();
  void toggleKeyboardMode();
  void setKeyboardMode(KeyboardMode mode) { kbMode_ = mode; }
  bool revealNextHint();
  SubmitOutcome submitAnswer();
  SubmitOutcome giveUpOrSkip();

  // Timer tick (called every second during RIFLESSO Playing phase)
  void tickSecond();

  // Queries
  Phase phase() const { return phase_; }
  ArchiveTab archiveTab() const { return archiveTab_; }
  Difficulty top10Difficulty() const { return top10Diff_; }
  KeyboardMode keyboardMode() const { return kbMode_; }

  const RiddleEntry& currentRiddle() const { return kRiddles[currentRiddleId_]; }
  int currentRiddleId() const { return currentRiddleId_; }
  const char* input() const { return input_; }
  int hintsRevealed() const { return hintsRevealed_; }
  const char* feedback() const { return feedback_; }
  bool lastWasCorrect() const { return lastCorrect_; }
  const char* lastSubmitted() const { return lastSubmitted_; }

  bool isTimedMode() const { return categoryFilter_ == CategoryFilter::Riflesso; }
  int sprintIndex() const { return sprintIndex_; }
  int sprintCorrect() const { return sprintCorrect_; }
  uint16_t sprintElapsedSec() const { return sprintElapsedSec_; }
  uint16_t sprintLastPoints() const { return sprintLastPoints_; }
  int lastRankInserted() const { return lastRankInserted_; }

  // Remaining & progress counters
  int totalCount(Difficulty d, Category c) const;
  int remainingCount(Difficulty d, Category c) const;
  int totalForDifficulty(Difficulty d) const;
  int remainingForDifficulty(Difficulty d) const;
  int remainingTotal() const;
  int solvedTotal() const { return kRiddleCount - remainingTotal(); }
  int currentPoolIndex() const { return currentPoolPos_; }
  int currentPoolTotal() const { return currentPoolTot_; }

  // Cognitive profile helpers
  int categoryAccuracyPct(Category c) const;
  int categoryPurePct(Category c) const;
  int riflessoAvgSec() const;
  Category strongestCategory() const;
  Category weakestCategory() const;

  Stats& stats() { return stats_; }
  const Stats& stats() const { return stats_; }

 private:
  int pickNextRiddle(uint32_t seed);
  void beginRiddle(int id);
  void finishSprint();
  int insertSprintRecord(Difficulty d, const SprintRecord& rec);

  Phase phase_ = Phase::Menu;
  Difficulty difficulty_ = Difficulty::Acuto;
  CategoryFilter categoryFilter_ = CategoryFilter::Random;
  ArchiveTab archiveTab_ = ArchiveTab::Residui;
  Difficulty top10Diff_ = Difficulty::Acuto;
  KeyboardMode kbMode_ = KeyboardMode::Alpha;

  int currentRiddleId_ = 0;
  int currentPoolPos_ = 1;
  int currentPoolTot_ = 10;
  int hintsRevealed_ = 0;
  char input_[kMaxInputLen + 1] = {};
  char lastSubmitted_[kMaxInputLen + 1] = {};
  const char* feedback_ = nullptr;
  bool lastCorrect_ = false;
  bool resetConfirmPending_ = false;

  // RIFLESSO sprint state
  int sprintIds_[kSprintLength] = {};
  int sprintIndex_ = 0;
  int sprintCorrect_ = 0;
  uint16_t sprintElapsedSec_ = 0;
  uint16_t riddleStartSec_ = 0;
  uint16_t sprintLastPoints_ = 0;
  int lastRankInserted_ = -1;

  Stats stats_{};

 public:
  bool resetConfirmPending() const { return resetConfirmPending_; }
  void setResetConfirmPending(bool v) { resetConfirmPending_ = v; }
};

}  // namespace indovinella
