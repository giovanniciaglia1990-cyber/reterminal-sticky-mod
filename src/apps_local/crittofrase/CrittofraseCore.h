#pragma once

// Freestanding game engine for Crittofrase (no Arduino, no renderer, no heap).
// Implements the Vite/Bit economy, 3 difficulty modes, EXPLORATION/ALL_IN/VICTORY/GAME_OVER
// state machine, accented Italian vowel matching, smart word-wrapping, and D-Pad cursor.

#include <cstddef>
#include <cstdint>

#include "CrittofrasePhrases.h"

namespace crittofrase {

constexpr int kMaxPhraseLen = 64;
constexpr int kMaxWrappedLines = 4;
constexpr int kAlphabetSize = 26;
constexpr int kCategoryUnlockCost = 2;

enum class Difficulty : uint8_t {
  Relax = 0,
  Standard = 1,
  Shannon = 2,
};

enum class Phase : uint8_t {
  Menu = 0,
  Exploration = 1,
  AllIn = 2,
  Victory = 3,
  GameOver = 4,
  Records = 5,
};

enum class KeyVisualState : uint8_t {
  Available = 0,
  Present = 1,
  Absent = 2,
  Locked = 3,
};

enum class GuessOutcome : uint8_t {
  Ignored = 0,
  LockedVowel = 1,
  AlreadyTried = 2,
  Hit = 3,
  MissConsonant = 4,
  MissVowel = 5,
  Won = 6,
  Lost = 7,
};

struct DifficultyConfig {
  const char* name;
  const char* summary;
  int8_t startLives;
  int8_t startBits;
  int8_t vowelCost;
  int8_t initialRevealedLetters;
  bool categoryHidden;
};

constexpr DifficultyConfig configFor(Difficulty d) {
  switch (d) {
    case Difficulty::Relax:
      return {"RELAX", "6 Vite | 2 Bit | Vocale 1B | +2 Lettere", 6, 2, 1, 2, false};
    case Difficulty::Shannon:
      return {"SHANNON", "4 Vite | 0 Bit | Vocale 2B | Cat. nascosta", 4, 0, 2, 0, true};
    case Difficulty::Standard:
    default:
      return {"STANDARD", "5 Vite | 0 Bit | Vocale 2B", 5, 0, 2, 0, false};
  }
}

struct PhraseCell {
  uint32_t codepoint = 0;
  char baseLetter = 0;  // 'A'..'Z' for letters, 0 for space/punctuation
  char utf8[5] = {};    // null-terminated UTF-8 representation
  bool revealed = false;
  char draftLetter = 0;  // used only during ALL_IN for unrevealed cells
};

struct WrappedLine {
  int start = 0;
  int count = 0;
};

// Unified alphabetical virtual keyboard for D-Pad navigation (all 26 letters together,
// vowels A/E/I/O/U highlighted distinctly on screen).
// Row -1: Header category unlock button (only when Shannon && !categoryUnlocked)
// Row  0: A B C D E F G (7 cols)
// Row  1: H I J K L M N (7 cols)
// Row  2: O P Q R S T U (7 cols)
// Row  3: V W X Y Z     (5 cols)
// Row  4: Actions       EXPLORATION: [RISOLVI] (1 col)
//                       ALL_IN:      [CANC] [CONFERMA] [ANNULLA] (3 cols)
constexpr int kKeyboardRows = 4;
constexpr int kRowLengths[kKeyboardRows] = {7, 7, 7, 5};
inline constexpr const char* kRowLetters[kKeyboardRows] = {
    "ABCDEFG",
    "HIJKLMN",
    "OPQRSTU",
    "VWXYZ",
};

constexpr int kDifficultyCount = 3;
constexpr int kMaxRecords = 10;

struct RecordEntry {
  uint16_t phraseId = 0;
  uint8_t discoveredPct = 100;  // lower is better (more daring ALL_IN)
  uint8_t moves = 0;            // lower is better
  uint8_t livesLeft = 0;        // higher is better
  uint8_t bitsLeft = 0;         // higher is better
};

struct Stats {
  uint32_t played = 0;
  uint32_t won = 0;
  uint32_t streak = 0;
  uint32_t bestStreak = 0;
  uint8_t lastDifficulty = static_cast<uint8_t>(Difficulty::Standard);
  uint16_t nextPhraseIndex = 0;
  uint8_t recordCount[kDifficultyCount] = {};
  RecordEntry records[kDifficultyCount][kMaxRecords] = {};
};

// Utility functions
bool isVowel(char baseLetter);
char toBaseLetter(uint32_t cp);
int decodeUtf8Phrase(const char* utf8, PhraseCell* outCells, int maxCells);
int wrapCells(const PhraseCell* cells, int cellCount, int maxCols, WrappedLine* outLines, int maxLines);

// Compact text serialization for /.crosspoint/crittofrase.cfg
size_t packStats(const Stats& stats, char* out, size_t cap);
bool unpackStats(const char* in, Stats& stats);

class Game {
 public:
  Game();

  // Start / reset
  void openMenu();
  void openRecords(int tabIndex = -1);
  int recordsTab() const { return recordsTab_; }
  void setRecordsTab(int tabIndex);
  void moveRecordsTab(int delta);
  // Menu focus: 0 = Relax, 1 = Standard, 2 = Shannon, 3 = Record Top 10, 4 = Gioca
  void setMenuSelection(int index);
  int menuSelection() const { return menuSelection_; }
  void setMenuFocus(int focus);
  int menuFocus() const { return menuFocus_; }
  void moveMenuFocus(int delta);
  void moveMenu(int delta);
  void startNewGame(Difficulty difficulty, size_t phraseIndex, uint32_t seed);
  void startFromMenu(uint32_t seed);

  // Records helpers (Top 10 per difficulty, sorted best-first)
  static bool isBetterRecord(const RecordEntry& a, const RecordEntry& b);
  static bool insertRecord(Stats& stats, Difficulty diff, const RecordEntry& entry);

  // End screen menu (0 = Nuova Partita, 1 = Cambia Difficolta, 2 = Esci)
  int endMenuSelection() const { return endMenuSelection_; }
  void setEndMenuSelection(int index);
  void moveEndMenu(int delta);

  // State queries
  Phase phase() const { return phase_; }
  Difficulty difficulty() const { return difficulty_; }
  const DifficultyConfig& config() const { return config_; }
  const PhraseEntry& phrase() const { return *phrase_; }
  size_t phraseIndex() const { return phraseIndex_; }

  int lives() const { return lives_; }
  int maxLives() const { return config_.startLives; }
  int bitCount() const { return bits_; }
  int vowelCost() const { return config_.vowelCost; }
  int moves() const { return moves_; }
  bool categoryUnlocked() const { return categoryUnlocked_; }
  int discoveredPercent() const;
  int discoveredPercentBeforeAllIn() const { return discoveredBeforeAllIn_; }

  int cellCount() const { return cellCount_; }
  const PhraseCell& cell(int index) const { return cells_[index]; }
  int totalLetterCells() const;
  int revealedLetterCells() const;
  int allInCursor() const { return allInCursor_; }
  bool isDraftComplete() const;

  KeyVisualState keyState(char letter) const;
  bool isKeySelectable(char letter) const;
  bool canUnlockCategory() const;

  // D-Pad cursor (rows: -1 header unlock, 0..3 keyboard, 4 action bar)
  int cursorRow() const { return cursorRow_; }
  int cursorCol() const { return cursorCol_; }
  void setCursor(int row, int col);
  void moveCursor(int dRow, int dCol);
  char focusedLetter() const;

  // Feedback message (static ASCII string, safe for any toybox font)
  const char* statusMessage() const { return statusMessage_; }
  void clearStatusMessage() { statusMessage_ = nullptr; }

  // Core actions
  bool unlockCategory();
  GuessOutcome guessLetter(char rawLetter);
  void enterAllIn();
  void cancelAllIn();
  void setAllInCursor(int cellIndex);
  void moveAllInCursor(int delta);
  bool typeAllInLetter(char rawLetter);
  bool backspaceAllIn();
  bool submitAllIn();  // returns true if victory, false if wrong/incomplete

  // Persistence helpers
  Stats& stats() { return stats_; }
  const Stats& stats() const { return stats_; }
  void recordOutcomeIfNeeded();

  // Compute next phrase index using deterministic LCG/offset
  static size_t pickPhraseIndex(uint32_t seed, uint16_t sequentialHint);

 private:
  void revealRandomDistinctLetters(int count, uint32_t seed);
  bool revealMatchingBase(char base);
  bool checkAllRevealed() const;
  int findFirstEmptyCell(int fromIndex) const;
  int findNextEmptyCell(int fromIndex) const;
  int findPrevEmptyCell(int fromIndex) const;
  void clampCursor();
  void updateStatus(const char* msg) { statusMessage_ = msg; }

  Phase phase_ = Phase::Menu;
  Difficulty difficulty_ = Difficulty::Standard;
  DifficultyConfig config_ = configFor(Difficulty::Standard);
  const PhraseEntry* phrase_ = &kPhrases[0];
  size_t phraseIndex_ = 0;

  PhraseCell cells_[kMaxPhraseLen] = {};
  int cellCount_ = 0;

  // Bitmasks indexed by (letter - 'A')
  uint32_t presentMask_ = 0;
  uint32_t absentMask_ = 0;

  int lives_ = 5;
  int bits_ = 0;
  int moves_ = 0;
  bool categoryUnlocked_ = true;
  int discoveredBeforeAllIn_ = 0;
  int allInCursor_ = -1;
  bool outcomeRecorded_ = false;

  int menuSelection_ = 1;  // Selected difficulty: Default Standard
  int menuFocus_ = 1;      // Focused menu item: 0..2 diff, 3 Record Top 10, 4 Gioca
  int recordsTab_ = 1;     // Active tab on Records screen (0..2)
  int endMenuSelection_ = 0;
  int cursorRow_ = 1;  // Start on consonants (free) in Standard/Shannon
  int cursorCol_ = 0;
  const char* statusMessage_ = nullptr;

  Stats stats_{};
};

}  // namespace crittofrase
