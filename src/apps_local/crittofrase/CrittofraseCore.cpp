#include "CrittofraseCore.h"

#include <cstdio>
#include <cstring>

namespace crittofrase {
namespace {

uint32_t nextLcg(uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

uint32_t decodeNextUtf8(const char*& p) {
  const auto c0 = static_cast<unsigned char>(*p);
  if (c0 == 0) return 0;
  if ((c0 & 0x80u) == 0) {
    ++p;
    return c0;
  }
  if ((c0 & 0xE0u) == 0xC0u && p[1] != 0) {
    const auto c1 = static_cast<unsigned char>(p[1]);
    p += 2;
    return ((c0 & 0x1Fu) << 6) | (c1 & 0x3Fu);
  }
  if ((c0 & 0xF0u) == 0xE0u && p[1] != 0 && p[2] != 0) {
    const auto c1 = static_cast<unsigned char>(p[1]);
    const auto c2 = static_cast<unsigned char>(p[2]);
    p += 3;
    return ((c0 & 0x0Fu) << 12) | ((c1 & 0x3Fu) << 6) | (c2 & 0x3Fu);
  }
  if ((c0 & 0xF8u) == 0xF0u && p[1] != 0 && p[2] != 0 && p[3] != 0) {
    const auto c1 = static_cast<unsigned char>(p[1]);
    const auto c2 = static_cast<unsigned char>(p[2]);
    const auto c3 = static_cast<unsigned char>(p[3]);
    p += 4;
    return ((c0 & 0x07u) << 18) | ((c1 & 0x3Fu) << 12) | ((c2 & 0x3Fu) << 6) | (c3 & 0x3Fu);
  }
  ++p;
  return c0;
}

char toUpperAscii(char c) {
  if (c >= 'a' && c <= 'z') return static_cast<char>(c - ('a' - 'A'));
  return c;
}

int letterIndex(char base) {
  if (base >= 'A' && base <= 'Z') return base - 'A';
  return -1;
}

}  // namespace

bool isVowel(char baseLetter) {
  const char u = toUpperAscii(baseLetter);
  return u == 'A' || u == 'E' || u == 'I' || u == 'O' || u == 'U';
}

char toBaseLetter(uint32_t cp) {
  if (cp >= 'a' && cp <= 'z') return static_cast<char>(cp - ('a' - 'A'));
  if (cp >= 'A' && cp <= 'Z') return static_cast<char>(cp);
  // Latin-1 uppercase and lowercase accented vowels
  if ((cp >= 0xC0u && cp <= 0xC5u) || (cp >= 0xE0u && cp <= 0xE5u)) return 'A';
  if ((cp >= 0xC8u && cp <= 0xCBu) || (cp >= 0xE8u && cp <= 0xEBu)) return 'E';
  if ((cp >= 0xCCu && cp <= 0xCFu) || (cp >= 0xECu && cp <= 0xEFu)) return 'I';
  if ((cp >= 0xD2u && cp <= 0xD6u) || (cp >= 0xF2u && cp <= 0xF6u)) return 'O';
  if ((cp >= 0xD9u && cp <= 0xDCu) || (cp >= 0xF9u && cp <= 0xFCu)) return 'U';
  return 0;
}

int decodeUtf8Phrase(const char* utf8, PhraseCell* outCells, int maxCells) {
  if (!utf8 || !outCells || maxCells <= 0) return 0;
  int count = 0;
  const char* p = utf8;
  while (*p != '\0' && count < maxCells) {
    const char* start = p;
    const uint32_t cp = decodeNextUtf8(p);
    const size_t byteLen = static_cast<size_t>(p - start);
    PhraseCell& cell = outCells[count];
    cell = PhraseCell{};
    cell.codepoint = cp;
    cell.baseLetter = toBaseLetter(cp);
    cell.revealed = (cell.baseLetter == 0);
    const size_t copyLen = byteLen < 4 ? byteLen : 4;
    for (size_t i = 0; i < copyLen; ++i) {
      cell.utf8[i] = start[i];
    }
    cell.utf8[copyLen] = '\0';
    ++count;
  }
  return count;
}

int wrapCells(const PhraseCell* cells, int cellCount, int maxCols, WrappedLine* outLines, int maxLines) {
  if (!cells || cellCount <= 0 || maxCols <= 0 || !outLines || maxLines <= 0) return 0;
  int lineCount = 0;
  int i = 0;

  while (i < cellCount && lineCount < maxLines) {
    // Skip leading spaces on a new line
    while (i < cellCount && cells[i].codepoint == ' ') {
      ++i;
    }
    if (i >= cellCount) break;

    const int lineStart = i;
    int lineLen = 0;
    int lastGoodEnd = -1;

    while (i < cellCount) {
      // Measure next word token (non-space run)
      int wordEnd = i;
      while (wordEnd < cellCount && cells[wordEnd].codepoint != ' ') {
        ++wordEnd;
      }
      const int wordLen = wordEnd - i;
      const int spaceNeeded = (lineLen > 0) ? 1 : 0;

      if (lineLen + spaceNeeded + wordLen <= maxCols) {
        lineLen += spaceNeeded + wordLen;
        i = wordEnd;
        lastGoodEnd = i;
        // Skip single space separator after word
        if (i < cellCount && cells[i].codepoint == ' ') {
          ++i;
        }
      } else if (lineLen == 0) {
        // Single word exceeds maxCols: force-split only as a last resort
        i += maxCols;
        lastGoodEnd = i;
        break;
      } else {
        // Wrap cleanly before this word
        break;
      }
    }

    if (lastGoodEnd < lineStart) lastGoodEnd = i;
    outLines[lineCount].start = lineStart;
    outLines[lineCount].count = lastGoodEnd - lineStart;
    ++lineCount;
    i = lastGoodEnd;
  }

  return lineCount;
}

size_t packStats(const Stats& stats, char* out, size_t cap) {
  if (!out || cap == 0) return 0;
  int pos = std::snprintf(out, cap, "2 %lu %lu %lu %lu %u %u\n",
                          static_cast<unsigned long>(stats.played),
                          static_cast<unsigned long>(stats.won),
                          static_cast<unsigned long>(stats.streak),
                          static_cast<unsigned long>(stats.bestStreak),
                          static_cast<unsigned>(stats.lastDifficulty),
                          static_cast<unsigned>(stats.nextPhraseIndex));
  if (pos <= 0 || static_cast<size_t>(pos) >= cap) return 0;

  for (int d = 0; d < kDifficultyCount; ++d) {
    const int count = stats.recordCount[d] <= kMaxRecords ? stats.recordCount[d] : kMaxRecords;
    const int h = std::snprintf(out + pos, cap - static_cast<size_t>(pos), "%d", count);
    if (h <= 0 || static_cast<size_t>(pos + h) >= cap) return 0;
    pos += h;
    for (int i = 0; i < count; ++i) {
      const auto& r = stats.records[d][i];
      const int e = std::snprintf(out + pos, cap - static_cast<size_t>(pos), " %u,%u,%u,%u,%u",
                                  static_cast<unsigned>(r.phraseId), static_cast<unsigned>(r.discoveredPct),
                                  static_cast<unsigned>(r.moves), static_cast<unsigned>(r.livesLeft),
                                  static_cast<unsigned>(r.bitsLeft));
      if (e <= 0 || static_cast<size_t>(pos + e) >= cap) return 0;
      pos += e;
    }
    if (static_cast<size_t>(pos + 1) >= cap) return 0;
    out[pos++] = '\n';
  }
  out[pos] = '\0';
  return static_cast<size_t>(pos);
}

bool unpackStats(const char* in, Stats& stats) {
  if (!in || in[0] == '\0') return false;
  unsigned ver = 0;
  unsigned long played = 0;
  unsigned long won = 0;
  unsigned long streak = 0;
  unsigned long best = 0;
  unsigned diff = 1;
  unsigned nextIdx = 0;
  int consumed = 0;
  if (std::sscanf(in, "%u %lu %lu %lu %lu %u %u%n", &ver, &played, &won, &streak, &best, &diff, &nextIdx, &consumed) != 7) {
    return false;
  }
  if (ver != 1 && ver != 2) return false;
  stats = Stats{};
  stats.played = static_cast<uint32_t>(played);
  stats.won = static_cast<uint32_t>(won);
  stats.streak = static_cast<uint32_t>(streak);
  stats.bestStreak = static_cast<uint32_t>(best);
  stats.lastDifficulty = diff <= 2 ? static_cast<uint8_t>(diff) : static_cast<uint8_t>(Difficulty::Standard);
  stats.nextPhraseIndex = static_cast<uint16_t>(nextIdx % kPhraseCount);

  if (ver == 2) {
    const char* p = in + consumed;
    for (int d = 0; d < kDifficultyCount; ++d) {
      int count = 0;
      int n = 0;
      if (std::sscanf(p, "%d%n", &count, &n) != 1) break;
      p += n;
      if (count < 0) count = 0;
      if (count > kMaxRecords) count = kMaxRecords;
      int loaded = 0;
      for (int i = 0; i < count; ++i) {
        unsigned pid = 0, pct = 100, mv = 0, lv = 0, bt = 0;
        if (std::sscanf(p, "%u,%u,%u,%u,%u%n", &pid, &pct, &mv, &lv, &bt, &n) != 5) break;
        p += n;
        RecordEntry& r = stats.records[d][loaded++];
        r.phraseId = static_cast<uint16_t>(pid);
        r.discoveredPct = static_cast<uint8_t>(pct > 100 ? 100 : pct);
        r.moves = static_cast<uint8_t>(mv);
        r.livesLeft = static_cast<uint8_t>(lv);
        r.bitsLeft = static_cast<uint8_t>(bt);
      }
      stats.recordCount[d] = static_cast<uint8_t>(loaded);
    }
  }
  return true;
}

Game::Game() {
  openMenu();
}

void Game::openMenu() {
  phase_ = Phase::Menu;
  menuSelection_ = stats_.lastDifficulty <= 2 ? static_cast<int>(stats_.lastDifficulty) : 1;
  menuFocus_ = menuSelection_;
  statusMessage_ = nullptr;
}

void Game::openRecords(int tabIndex) {
  phase_ = Phase::Records;
  if (tabIndex >= 0 && tabIndex < kDifficultyCount) {
    recordsTab_ = tabIndex;
  } else {
    recordsTab_ = menuSelection_;
  }
  statusMessage_ = nullptr;
}

void Game::setRecordsTab(int tabIndex) {
  if (tabIndex < 0) tabIndex = 0;
  if (tabIndex >= kDifficultyCount) tabIndex = kDifficultyCount - 1;
  recordsTab_ = tabIndex;
}

void Game::moveRecordsTab(int delta) {
  int next = recordsTab_ + delta;
  if (next < 0) next = kDifficultyCount - 1;
  if (next >= kDifficultyCount) next = 0;
  recordsTab_ = next;
}

void Game::setMenuSelection(int index) {
  if (index < 0) index = 0;
  if (index > 2) index = 2;
  menuSelection_ = index;
  menuFocus_ = index;
}

void Game::setMenuFocus(int focus) {
  if (focus < 0) focus = 0;
  if (focus > 4) focus = 4;
  menuFocus_ = focus;
  if (focus <= 2) {
    menuSelection_ = focus;
  }
}

void Game::moveMenuFocus(int delta) {
  int next = menuFocus_ + delta;
  if (next < 0) next = 4;
  if (next > 4) next = 0;
  setMenuFocus(next);
}

void Game::moveMenu(int delta) {
  moveMenuFocus(delta);
}

bool Game::isBetterRecord(const RecordEntry& a, const RecordEntry& b) {
  if (a.discoveredPct != b.discoveredPct) return a.discoveredPct < b.discoveredPct;
  if (a.moves != b.moves) return a.moves < b.moves;
  if (a.livesLeft != b.livesLeft) return a.livesLeft > b.livesLeft;
  return a.bitsLeft > b.bitsLeft;
}

bool Game::insertRecord(Stats& stats, Difficulty diff, const RecordEntry& entry) {
  const int d = static_cast<int>(diff);
  if (d < 0 || d >= kDifficultyCount) return false;
  int count = stats.recordCount[d] <= kMaxRecords ? stats.recordCount[d] : kMaxRecords;
  int pos = count;
  for (int i = 0; i < count; ++i) {
    if (isBetterRecord(entry, stats.records[d][i])) {
      pos = i;
      break;
    }
  }
  if (pos >= kMaxRecords) return false;
  const int newCount = count < kMaxRecords ? count + 1 : kMaxRecords;
  for (int i = newCount - 1; i > pos; --i) {
    stats.records[d][i] = stats.records[d][i - 1];
  }
  stats.records[d][pos] = entry;
  stats.recordCount[d] = static_cast<uint8_t>(newCount);
  return true;
}

void Game::setEndMenuSelection(int index) {
  if (index < 0) index = 0;
  if (index > 2) index = 2;
  endMenuSelection_ = index;
}

void Game::moveEndMenu(int delta) {
  int next = endMenuSelection_ + delta;
  if (next < 0) next = 2;
  if (next > 2) next = 0;
  endMenuSelection_ = next;
}

size_t Game::pickPhraseIndex(uint32_t seed, uint16_t sequentialHint) {
  if (kPhraseCount == 0) return 0;
  if (sequentialHint < kPhraseCount) return sequentialHint;
  return static_cast<size_t>(seed % kPhraseCount);
}

void Game::startFromMenu(uint32_t seed) {
  const auto diff = static_cast<Difficulty>(menuSelection_);
  stats_.lastDifficulty = static_cast<uint8_t>(diff);
  // Coprime stride (gcd(23, 120) == 1) alternates categories every game without repeating
  // any phrase until all 120 have been played; first game starts from a random seed offset.
  uint32_t s = seed;
  const size_t idx =
      (stats_.played == 0 && stats_.nextPhraseIndex == 0) ? (nextLcg(s) % kPhraseCount) : (stats_.nextPhraseIndex % kPhraseCount);
  stats_.nextPhraseIndex = static_cast<uint16_t>((idx + 23) % kPhraseCount);
  startNewGame(diff, idx, seed);
}

void Game::startNewGame(Difficulty difficulty, size_t phraseIndex, uint32_t seed) {
  difficulty_ = difficulty;
  config_ = configFor(difficulty);
  phraseIndex_ = phraseIndex % kPhraseCount;
  phrase_ = &kPhrases[phraseIndex_];

  cellCount_ = decodeUtf8Phrase(phrase_->text, cells_, kMaxPhraseLen);
  presentMask_ = 0;
  absentMask_ = 0;
  lives_ = config_.startLives;
  bits_ = config_.startBits;
  moves_ = 0;
  categoryUnlocked_ = !config_.categoryHidden;
  discoveredBeforeAllIn_ = 0;
  allInCursor_ = -1;
  outcomeRecorded_ = false;
  endMenuSelection_ = 0;
  statusMessage_ = nullptr;
  phase_ = Phase::Exploration;

  // Start cursor on first consonant row (free) unless player starts with enough bits for vowels
  cursorRow_ = (bits_ >= config_.vowelCost) ? 0 : 1;
  cursorCol_ = 0;

  if (config_.initialRevealedLetters > 0) {
    revealRandomDistinctLetters(config_.initialRevealedLetters, seed);
  }

  if (checkAllRevealed()) {
    discoveredBeforeAllIn_ = 100;
    phase_ = Phase::Victory;
    recordOutcomeIfNeeded();
  }
}

void Game::revealRandomDistinctLetters(int count, uint32_t seed) {
  char candidates[kAlphabetSize];
  int candidateCount = 0;
  for (int i = 0; i < cellCount_; ++i) {
    const char b = cells_[i].baseLetter;
    if (b == 0) continue;
    bool seen = false;
    for (int j = 0; j < candidateCount; ++j) {
      if (candidates[j] == b) {
        seen = true;
        break;
      }
    }
    if (!seen && candidateCount < kAlphabetSize) {
      candidates[candidateCount++] = b;
    }
  }

  uint32_t rng = seed ? seed : 0xA5C39E1Du;
  int revealed = 0;
  while (revealed < count && candidateCount > 0) {
    const int pick = static_cast<int>(nextLcg(rng) % static_cast<uint32_t>(candidateCount));
    const char chosen = candidates[pick];
    candidates[pick] = candidates[--candidateCount];
    if (revealMatchingBase(chosen)) {
      const int idx = letterIndex(chosen);
      if (idx >= 0) presentMask_ |= (1u << idx);
      ++revealed;
    }
  }
}

bool Game::revealMatchingBase(char base) {
  bool found = false;
  for (int i = 0; i < cellCount_; ++i) {
    if (cells_[i].baseLetter == base) {
      cells_[i].revealed = true;
      found = true;
    }
  }
  return found;
}

bool Game::checkAllRevealed() const {
  for (int i = 0; i < cellCount_; ++i) {
    if (cells_[i].baseLetter != 0 && !cells_[i].revealed) return false;
  }
  return true;
}

int Game::totalLetterCells() const {
  int total = 0;
  for (int i = 0; i < cellCount_; ++i) {
    if (cells_[i].baseLetter != 0) ++total;
  }
  return total;
}

int Game::revealedLetterCells() const {
  int rev = 0;
  for (int i = 0; i < cellCount_; ++i) {
    if (cells_[i].baseLetter != 0 && cells_[i].revealed) ++rev;
  }
  return rev;
}

int Game::discoveredPercent() const {
  const int total = totalLetterCells();
  if (total <= 0) return 100;
  return (revealedLetterCells() * 100) / total;
}

bool Game::isDraftComplete() const {
  for (int i = 0; i < cellCount_; ++i) {
    if (cells_[i].baseLetter != 0 && !cells_[i].revealed && cells_[i].draftLetter == 0) {
      return false;
    }
  }
  return true;
}

KeyVisualState Game::keyState(char letter) const {
  const char b = toUpperAscii(letter);
  const int idx = letterIndex(b);
  if (idx < 0) return KeyVisualState::Locked;

  if (phase_ == Phase::AllIn) {
    // In ALL_IN, already-absent letters stay marked absent; all other letters can be typed freely
    if ((absentMask_ & (1u << idx)) != 0) return KeyVisualState::Absent;
    return KeyVisualState::Available;
  }

  if ((presentMask_ & (1u << idx)) != 0) return KeyVisualState::Present;
  if ((absentMask_ & (1u << idx)) != 0) return KeyVisualState::Absent;
  if (isVowel(b) && bits_ < config_.vowelCost) return KeyVisualState::Locked;
  return KeyVisualState::Available;
}

bool Game::isKeySelectable(char letter) const {
  return keyState(letter) == KeyVisualState::Available;
}

bool Game::canUnlockCategory() const {
  return phase_ == Phase::Exploration && !categoryUnlocked_ && bits_ >= kCategoryUnlockCost;
}

void Game::setCursor(int row, int col) {
  cursorRow_ = row;
  cursorCol_ = col;
  clampCursor();
}

void Game::clampCursor() {
  const bool hasHeaderBtn = (phase_ == Phase::Exploration && !categoryUnlocked_);
  const int minRow = hasHeaderBtn ? -1 : 0;
  const int maxRow = 4;
  if (cursorRow_ < minRow) cursorRow_ = minRow;
  if (cursorRow_ > maxRow) cursorRow_ = maxRow;

  int maxCol = 0;
  if (cursorRow_ == -1) {
    maxCol = 0;
  } else if (cursorRow_ >= 0 && cursorRow_ < kKeyboardRows) {
    maxCol = kRowLengths[cursorRow_] - 1;
  } else {
    maxCol = (phase_ == Phase::AllIn) ? 2 : 0;
  }
  if (cursorCol_ < 0) cursorCol_ = 0;
  if (cursorCol_ > maxCol) cursorCol_ = maxCol;
}

void Game::moveCursor(int dRow, int dCol) {
  const bool hasHeaderBtn = (phase_ == Phase::Exploration && !categoryUnlocked_);
  const int minRow = hasHeaderBtn ? -1 : 0;
  const int maxRow = 4;

  if (dRow != 0) {
    cursorRow_ += dRow;
    if (cursorRow_ < minRow) cursorRow_ = maxRow;
    if (cursorRow_ > maxRow) cursorRow_ = minRow;
    clampCursor();
  }
  if (dCol != 0) {
    int cols = 1;
    if (cursorRow_ >= 0 && cursorRow_ < kKeyboardRows) {
      cols = kRowLengths[cursorRow_];
    } else if (cursorRow_ == 4) {
      cols = (phase_ == Phase::AllIn) ? 3 : 1;
    }
    cursorCol_ += dCol;
    if (cursorCol_ < 0) cursorCol_ = cols - 1;
    if (cursorCol_ >= cols) cursorCol_ = 0;
  }
}

char Game::focusedLetter() const {
  if (cursorRow_ < 0 || cursorRow_ >= kKeyboardRows) return 0;
  if (cursorCol_ < 0 || cursorCol_ >= kRowLengths[cursorRow_]) return 0;
  return kRowLetters[cursorRow_][cursorCol_];
}

bool Game::unlockCategory() {
  if (!canUnlockCategory()) {
    if (!categoryUnlocked_ && bits_ < kCategoryUnlockCost) {
      updateStatus("SERVONO 2 BIT PER CATEGORIA");
    }
    return false;
  }
  bits_ -= kCategoryUnlockCost;
  categoryUnlocked_ = true;
  if (cursorRow_ == -1) {
    cursorRow_ = (bits_ >= config_.vowelCost) ? 0 : 1;
    cursorCol_ = 0;
  }
  updateStatus("CATEGORIA SBLOCCATA!");
  return true;
}

GuessOutcome Game::guessLetter(char rawLetter) {
  if (phase_ != Phase::Exploration) return GuessOutcome::Ignored;

  const char b = toUpperAscii(rawLetter);
  const int idx = letterIndex(b);
  if (idx < 0) return GuessOutcome::Ignored;

  const uint32_t mask = (1u << idx);
  if ((presentMask_ & mask) != 0 || (absentMask_ & mask) != 0) {
    updateStatus("LETTERA GIA USATA");
    return GuessOutcome::AlreadyTried;
  }

  const bool vowel = isVowel(b);
  if (vowel && bits_ < config_.vowelCost) {
    updateStatus("BIT INSUFFICIENTI PER VOCALE");
    return GuessOutcome::LockedVowel;
  }

  ++moves_;
  if (vowel) {
    bits_ -= config_.vowelCost;
  }

  const bool found = revealMatchingBase(b);
  if (found) {
    presentMask_ |= mask;
    if (!vowel) {
      ++bits_;
      updateStatus("PRESENTE! +1 BIT");
    } else {
      updateStatus("VOCALE TROVATA!");
    }
    if (checkAllRevealed()) {
      discoveredBeforeAllIn_ = 100;
      phase_ = Phase::Victory;
      recordOutcomeIfNeeded();
      return GuessOutcome::Won;
    }
    return GuessOutcome::Hit;
  }

  absentMask_ |= mask;
  if (vowel) {
    // Vowels never cost a life
    updateStatus("VOCALE ASSENTE (0 VITE PERSE)");
    return GuessOutcome::MissVowel;
  }

  --lives_;
  if (lives_ <= 0) {
    lives_ = 0;
    discoveredBeforeAllIn_ = discoveredPercent();
    phase_ = Phase::GameOver;
    recordOutcomeIfNeeded();
    updateStatus("VITE ESAURITE");
    return GuessOutcome::Lost;
  }
  updateStatus("ASSENTE! -1 VITA");
  return GuessOutcome::MissConsonant;
}

int Game::findFirstEmptyCell(int fromIndex) const {
  if (fromIndex < 0) fromIndex = 0;
  for (int i = fromIndex; i < cellCount_; ++i) {
    if (cells_[i].baseLetter != 0 && !cells_[i].revealed) return i;
  }
  return -1;
}

int Game::findNextEmptyCell(int fromIndex) const {
  for (int i = fromIndex + 1; i < cellCount_; ++i) {
    if (cells_[i].baseLetter != 0 && !cells_[i].revealed) return i;
  }
  return findFirstEmptyCell(0);
}

int Game::findPrevEmptyCell(int fromIndex) const {
  for (int i = fromIndex - 1; i >= 0; --i) {
    if (cells_[i].baseLetter != 0 && !cells_[i].revealed) return i;
  }
  for (int i = cellCount_ - 1; i >= 0; --i) {
    if (cells_[i].baseLetter != 0 && !cells_[i].revealed) return i;
  }
  return -1;
}

void Game::enterAllIn() {
  if (phase_ != Phase::Exploration) return;
  discoveredBeforeAllIn_ = discoveredPercent();
  for (int i = 0; i < cellCount_; ++i) {
    cells_[i].draftLetter = 0;
  }
  allInCursor_ = findFirstEmptyCell(0);
  if (allInCursor_ < 0) {
    phase_ = Phase::Victory;
    recordOutcomeIfNeeded();
    return;
  }
  phase_ = Phase::AllIn;
  cursorRow_ = 1;
  cursorCol_ = 0;
  updateStatus("COMPLETA E CONFERMA");
}

void Game::cancelAllIn() {
  if (phase_ != Phase::AllIn) return;
  for (int i = 0; i < cellCount_; ++i) {
    cells_[i].draftLetter = 0;
  }
  allInCursor_ = -1;
  phase_ = Phase::Exploration;
  cursorRow_ = 4;
  cursorCol_ = 0;
  updateStatus("ALL-IN ANNULLATO");
}

void Game::setAllInCursor(int cellIndex) {
  if (phase_ != Phase::AllIn) return;
  if (cellIndex < 0 || cellIndex >= cellCount_) return;
  if (cells_[cellIndex].baseLetter == 0 || cells_[cellIndex].revealed) return;
  allInCursor_ = cellIndex;
}

void Game::moveAllInCursor(int delta) {
  if (phase_ != Phase::AllIn || allInCursor_ < 0) return;
  const int next = delta >= 0 ? findNextEmptyCell(allInCursor_) : findPrevEmptyCell(allInCursor_);
  if (next >= 0) allInCursor_ = next;
}

bool Game::typeAllInLetter(char rawLetter) {
  if (phase_ != Phase::AllIn || allInCursor_ < 0) return false;
  const char b = toUpperAscii(rawLetter);
  const int idx = letterIndex(b);
  if (idx < 0) return false;
  if ((absentMask_ & (1u << idx)) != 0) {
    updateStatus("LETTERA GIA ESCLUSA");
    return false;
  }
  cells_[allInCursor_].draftLetter = b;
  // Advance to the next still-blank empty cell after cursor; if none, stay/advance
  int nextBlank = -1;
  for (int i = allInCursor_ + 1; i < cellCount_; ++i) {
    if (cells_[i].baseLetter != 0 && !cells_[i].revealed && cells_[i].draftLetter == 0) {
      nextBlank = i;
      break;
    }
  }
  if (nextBlank < 0) {
    for (int i = 0; i < allInCursor_; ++i) {
      if (cells_[i].baseLetter != 0 && !cells_[i].revealed && cells_[i].draftLetter == 0) {
        nextBlank = i;
        break;
      }
    }
  }
  if (nextBlank >= 0) {
    allInCursor_ = nextBlank;
  } else {
    // Draft is complete: jump cursor to [CONFERMA] button
    cursorRow_ = 4;
    cursorCol_ = 1;
    updateStatus("PREMI CONFERMA!");
  }
  return true;
}

bool Game::backspaceAllIn() {
  if (phase_ != Phase::AllIn || allInCursor_ < 0) return false;
  if (cells_[allInCursor_].draftLetter != 0) {
    cells_[allInCursor_].draftLetter = 0;
    return true;
  }
  const int prev = findPrevEmptyCell(allInCursor_);
  if (prev >= 0 && prev != allInCursor_) {
    allInCursor_ = prev;
    cells_[allInCursor_].draftLetter = 0;
    return true;
  }
  return false;
}

bool Game::submitAllIn() {
  if (phase_ != Phase::AllIn) return false;
  if (!isDraftComplete()) {
    updateStatus("COMPLETA TUTTE LE CASELLE");
    return false;
  }

  bool exactMatch = true;
  for (int i = 0; i < cellCount_; ++i) {
    if (cells_[i].baseLetter != 0 && !cells_[i].revealed) {
      if (cells_[i].draftLetter != cells_[i].baseLetter) {
        exactMatch = false;
        break;
      }
    }
  }

  if (exactMatch) {
    for (int i = 0; i < cellCount_; ++i) {
      if (cells_[i].baseLetter != 0) cells_[i].revealed = true;
      cells_[i].draftLetter = 0;
    }
    phase_ = Phase::Victory;
    recordOutcomeIfNeeded();
    updateStatus("FRASE INDOVINATA!");
    return true;
  }

  // Wrong attempt: discard draft completely (no free info leaked) and lose 1 life
  for (int i = 0; i < cellCount_; ++i) {
    cells_[i].draftLetter = 0;
  }
  allInCursor_ = -1;
  --lives_;
  if (lives_ <= 0) {
    lives_ = 0;
    phase_ = Phase::GameOver;
    recordOutcomeIfNeeded();
    updateStatus("ERRATA - VITE ESAURITE");
    return false;
  }
  phase_ = Phase::Exploration;
  cursorRow_ = (bits_ >= config_.vowelCost) ? 0 : 1;
  cursorCol_ = 0;
  updateStatus("FRASE ERRATA! -1 VITA");
  return false;
}

void Game::recordOutcomeIfNeeded() {
  if (outcomeRecorded_) return;
  if (phase_ != Phase::Victory && phase_ != Phase::GameOver) return;
  outcomeRecorded_ = true;
  ++stats_.played;
  if (phase_ == Phase::Victory) {
    ++stats_.won;
    ++stats_.streak;
    if (stats_.streak > stats_.bestStreak) stats_.bestStreak = stats_.streak;
    RecordEntry rec;
    rec.phraseId = phrase_->id;
    rec.discoveredPct = static_cast<uint8_t>(discoveredBeforeAllIn_ > 100 ? 100 : discoveredBeforeAllIn_);
    rec.moves = static_cast<uint8_t>(moves_ > 255 ? 255 : moves_);
    rec.livesLeft = static_cast<uint8_t>(lives_);
    rec.bitsLeft = static_cast<uint8_t>(bits_ > 255 ? 255 : bits_);
    insertRecord(stats_, difficulty_, rec);
  } else {
    stats_.streak = 0;
  }
}

}  // namespace crittofrase
