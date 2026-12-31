#include "IndovinellaCore.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace indovinella {
namespace {

bool isAsciiAlpha(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
bool isAsciiDigit(char c) { return c >= '0' && c <= '9'; }

char toUpperAscii(char c) {
  if (c >= 'a' && c <= 'z') return static_cast<char>(c - ('a' - 'A'));
  return c;
}

bool isPureAlpha(const char* s) {
  if (!s || s[0] == '\0') return false;
  for (size_t i = 0; s[i] != '\0'; ++i) {
    if (!isAsciiAlpha(s[i])) return false;
  }
  return true;
}

struct NumWord {
  const char* word;
  const char* digits;
};

constexpr NumWord kNumWords[] = {
    {"ZERO", "0"},           {"NESSUNO", "0"},       {"NESSUNA", "0"},       {"NIENTE", "0"},
    {"NULLA", "0"},          {"UNO", "1"},           {"UNA", "1"},           {"UN", "1"},
    {"DUE", "2"},            {"SECONDO", "2"},       {"SECONDA", "2"},       {"TRE", "3"},
    {"QUATTRO", "4"},        {"CINQUE", "5"},        {"SEI", "6"},           {"SETTE", "7"},
    {"OTTO", "8"},           {"NOVE", "9"},          {"DIECI", "10"},        {"UNDICI", "11"},
    {"DODICI", "12"},        {"TREDICI", "13"},      {"QUATTORDICI", "14"},  {"QUINDICI", "15"},
    {"SEDICI", "16"},        {"DICIASSETTE", "17"},  {"DICIOTTO", "18"},     {"DICIANNOVE", "19"},
    {"VENTI", "20"},         {"VENTUNO", "21"},      {"VENTIDUE", "22"},     {"VENTITRE", "23"},
    {"VENTIQUATTRO", "24"},  {"VENTICINQUE", "25"},  {"VENTINOVE", "29"},    {"TRENTA", "30"},
    {"TRENTUNO", "31"},      {"TRENTATRE", "33"},    {"TRENTASEI", "36"},    {"TRENTOTTO", "38"},
    {"QUARANTA", "40"},      {"QUARANTUNO", "41"},   {"QUARANTADUE", "42"},  {"QUARANTASETTE", "47"},
    {"QUARANTANOVE", "49"},  {"CINQUANTA", "50"},    {"SESSANTA", "60"},     {"SESSANTUNO", "61"},
    {"SETTANTACINQUE", "75"},{"OTTANTA", "80"},      {"NOVANTA", "90"},      {"NOVANTACINQUE", "95"},
    {"NOVANTOTTO", "98"},    {"CENTO", "100"},       {"CENTOTTANTA", "180"}, {"DUECENTOQUINDICI", "215"},
    {"SETTECENTOVENTI", "720"},
};

constexpr const char* kStopPrefixes[] = {
    "DELLA ", "DELLO ", "DEGLI ", "DELLE ", "NELLA ", "NELLO ", "SULLA ", "SULLO ",
    "ALLA ",  "ALLO ",  "DEL ",   "DEI ",   "DAL ",   "NEL ",   "SUL ",   "CON ",
    "PER ",   "GLI ",   "UNO ",   "UNA ",   "IL ",    "LO ",    "LA ",    "LE ",
    "UN ",    "DI ",    "AL ",    "IN ",    "SU ",    "I ",     "L ",     "E ",
};

void stripCompact(const char* src, char* dst, size_t cap) {
  size_t out = 0;
  for (size_t i = 0; src[i] != '\0' && out + 1 < cap; ++i) {
    if (src[i] != ' ') dst[out++] = src[i];
  }
  dst[out] = '\0';
}

bool containsWholeToken(const char* haystack, const char* needle) {
  const size_t nlen = std::strlen(needle);
  if (nlen == 0) return false;
  const char* p = haystack;
  while (*p != '\0') {
    while (*p == ' ') ++p;
    if (*p == '\0') break;
    const char* start = p;
    while (*p != '\0' && *p != ' ') ++p;
    const size_t tlen = static_cast<size_t>(p - start);
    if (tlen == nlen && std::strncmp(start, needle, nlen) == 0) return true;
  }
  return false;
}

uint32_t nextRand(uint32_t& state) {
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;
  return state;
}

}  // namespace

const char* difficultyName(Difficulty d) {
  switch (d) {
    case Difficulty::Acuto:
      return "ACUTO";
    case Difficulty::Enigma:
      return "ENIGMA";
    case Difficulty::Sfinge:
      return "SFINGE";
  }
  return "ACUTO";
}

const char* difficultySubLabel(Difficulty d) {
  switch (d) {
    case Difficulty::Acuto:
      return "Medio-Alto";
    case Difficulty::Enigma:
      return "Difficile";
    case Difficulty::Sfinge:
      return "Estremo / Mensa";
  }
  return "";
}

const char* categoryName(Category c) {
  switch (c) {
    case Category::Logica:
      return "LOGICA";
    case Category::Laterale:
      return "LATERALE";
    case Category::Visivo:
      return "VISIVO";
    case Category::Numerico:
      return "NUMERICO";
    case Category::Verbale:
      return "VERBALE";
    case Category::Riflesso:
      return "RIFLESSO";
  }
  return "LOGICA";
}

const char* categoryCognitiveDesc(Category c) {
  switch (c) {
    case Category::Logica:
      return "Deduzione (Gf)";
    case Category::Laterale:
      return "Insight / Flessib.";
    case Category::Visivo:
      return "Spaziale (Gv)";
    case Category::Numerico:
      return "Quantitativo (Gq)";
    case Category::Verbale:
      return "Astrazione (Gc)";
    case Category::Riflesso:
      return "Velocita (Gs)";
  }
  return "";
}

void normalizeAnswer(const char* src, char* dst, size_t cap) {
  if (!dst || cap == 0) return;
  dst[0] = '\0';
  if (!src) return;

  char tmp[64] = {};
  size_t out = 0;
  bool prevSpace = true;

  for (size_t i = 0; src[i] != '\0' && out + 1 < sizeof(tmp); ++i) {
    const unsigned char u = static_cast<unsigned char>(src[i]);
    char c = 0;
    if (isAsciiAlpha(static_cast<char>(u)) || isAsciiDigit(static_cast<char>(u))) {
      c = toUpperAscii(static_cast<char>(u));
    } else if (u == ' ' || u == '\'' || u == '-' || u == '_' || u == '.' || u == ',' || u == '/') {
      c = ' ';
    } else {
      continue;
    }

    if (c == ' ') {
      if (!prevSpace) {
        tmp[out++] = ' ';
        prevSpace = true;
      }
    } else {
      tmp[out++] = c;
      prevSpace = false;
    }
  }
  while (out > 0 && tmp[out - 1] == ' ') --out;
  tmp[out] = '\0';

  // Strip leading Italian articles / prepositions (up to 2 passes: e.g. "DEL TUO " -> "TUO ")
  const char* p = tmp;
  for (int pass = 0; pass < 2; ++pass) {
    bool stripped = false;
    for (const char* pref : kStopPrefixes) {
      const size_t plen = std::strlen(pref);
      if (std::strncmp(p, pref, plen) == 0 && p[plen] != '\0') {
        p += plen;
        stripped = true;
        break;
      }
    }
    if (!stripped) break;
  }

  // Convert standalone Italian number word to canonical digits
  for (const auto& nw : kNumWords) {
    if (std::strcmp(p, nw.word) == 0) {
      std::snprintf(dst, cap, "%s", nw.digits);
      return;
    }
  }

  std::snprintf(dst, cap, "%s", p);
}

int damerauLevenshtein(const char* a, const char* b) {
  const int la = static_cast<int>(std::strlen(a));
  const int lb = static_cast<int>(std::strlen(b));
  if (la == 0) return lb;
  if (lb == 0) return la;
  if (la > 32 || lb > 32) return 99;

  uint8_t dp[34][34];
  for (int i = 0; i <= la; ++i) dp[i][0] = static_cast<uint8_t>(i);
  for (int j = 0; j <= lb; ++j) dp[0][j] = static_cast<uint8_t>(j);

  for (int i = 1; i <= la; ++i) {
    for (int j = 1; j <= lb; ++j) {
      const int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
      int best = std::min({static_cast<int>(dp[i - 1][j]) + 1, static_cast<int>(dp[i][j - 1]) + 1,
                           static_cast<int>(dp[i - 1][j - 1]) + cost});
      if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1]) {
        best = std::min(best, static_cast<int>(dp[i - 2][j - 2]) + 1);
      }
      dp[i][j] = static_cast<uint8_t>(best);
    }
  }
  return dp[la][lb];
}

bool validateAnswer(const char* userInput, const char* acceptedPipeList) {
  if (!userInput || !acceptedPipeList) return false;
  char normUser[64] = {};
  normalizeAnswer(userInput, normUser, sizeof(normUser));
  if (normUser[0] == '\0') return false;

  char compactUser[64] = {};
  stripCompact(normUser, compactUser, sizeof(compactUser));

  const char* p = acceptedPipeList;
  while (*p != '\0') {
    const char* sep = std::strchr(p, '|');
    const size_t len = sep ? static_cast<size_t>(sep - p) : std::strlen(p);
    char rawCand[64] = {};
    const size_t cpy = std::min(len, sizeof(rawCand) - 1);
    std::memcpy(rawCand, p, cpy);
    rawCand[cpy] = '\0';

    char normCand[64] = {};
    normalizeAnswer(rawCand, normCand, sizeof(normCand));
    if (normCand[0] != '\0') {
      // 1. Exact normalized match
      if (std::strcmp(normUser, normCand) == 0) return true;

      // 2. Compact match (ignores spaces: e.g. "LOMBRA" vs "L OMBRA")
      char compactCand[64] = {};
      stripCompact(normCand, compactCand, sizeof(compactCand));
      if (std::strcmp(compactUser, compactCand) == 0) return true;

      // 3. Whole-word token containment for alphabetic keywords >= 4 chars
      if (isPureAlpha(normCand) && std::strlen(normCand) >= 4 && containsWholeToken(normUser, normCand)) {
        return true;
      }

      // 4. Typo / singular-plural tolerance (edit distance <= 1 for alphabetic words >= 5 chars)
      if (isPureAlpha(compactUser) && isPureAlpha(compactCand) && std::strlen(compactCand) >= 5 &&
          damerauLevenshtein(compactUser, compactCand) <= 1) {
        return true;
      }
    }

    if (!sep) break;
    p = sep + 1;
  }
  return false;
}

size_t packStats(const Stats& st, char* out, size_t cap) {
  if (!out || cap < 64) return 0;
  size_t pos = 0;
  auto append = [&](const char* s) {
    const size_t n = std::strlen(s);
    if (pos + n + 1 >= cap) return false;
    std::memcpy(out + pos, s, n);
    pos += n;
    out[pos] = '\0';
    return true;
  };

  char line[128];
  if (!append("V1\n")) return 0;

  // Mask as 32 hex chars
  char hex[40] = "M ";
  for (int i = 0; i < 16; ++i) {
    std::snprintf(hex + 2 + i * 2, 3, "%02X", st.solvedMask[i]);
  }
  std::strcat(hex, "\n");
  if (!append(hex)) return 0;

  std::snprintf(line, sizeof(line), "S %u %u %lu %u\n", static_cast<unsigned>(st.currentStreak),
                static_cast<unsigned>(st.bestStreak), static_cast<unsigned long>(st.riflessoTotalSec),
                static_cast<unsigned>(st.riflessoCount));
  if (!append(line)) return 0;

  for (int c = 0; c < kCategoryCount; ++c) {
    std::snprintf(line, sizeof(line), "C %d %u %u %u\n", c, static_cast<unsigned>(st.catAttempted[c]),
                  static_cast<unsigned>(st.catSolved[c]), static_cast<unsigned>(st.catSolvedPure[c]));
    if (!append(line)) return 0;
  }

  for (int d = 0; d < kDifficultyCount; ++d) {
    const int cnt = std::min<int>(st.recordCount[d], kMaxRecords);
    for (int i = 0; i < cnt; ++i) {
      const auto& r = st.records[d][i];
      std::snprintf(line, sizeof(line), "R %d %u %u %u %u\n", d, static_cast<unsigned>(r.correct),
                    static_cast<unsigned>(r.total), static_cast<unsigned>(r.elapsedSec),
                    static_cast<unsigned>(r.points));
      if (!append(line)) return 0;
    }
  }
  return pos;
}

bool unpackStats(const char* in, Stats& st) {
  if (!in || std::strncmp(in, "V1", 2) != 0) return false;
  Stats parsed{};
  const char* p = in;
  while (*p != '\0') {
    const char* nl = std::strchr(p, '\n');
    const size_t len = nl ? static_cast<size_t>(nl - p) : std::strlen(p);
    char line[128] = {};
    const size_t cpy = std::min(len, sizeof(line) - 1);
    std::memcpy(line, p, cpy);
    line[cpy] = '\0';

    if (line[0] == 'M' && line[1] == ' ' && std::strlen(line) >= 34) {
      for (int i = 0; i < 16; ++i) {
        char pair[3] = {line[2 + i * 2], line[3 + i * 2], '\0'};
        parsed.solvedMask[i] = static_cast<uint8_t>(std::strtoul(pair, nullptr, 16));
      }
    } else if (line[0] == 'S' && line[1] == ' ') {
      unsigned cs = 0, bs = 0, rc = 0;
      unsigned long rt = 0;
      if (std::sscanf(line + 2, "%u %u %lu %u", &cs, &bs, &rt, &rc) == 4) {
        parsed.currentStreak = static_cast<uint16_t>(cs);
        parsed.bestStreak = static_cast<uint16_t>(bs);
        parsed.riflessoTotalSec = static_cast<uint32_t>(rt);
        parsed.riflessoCount = static_cast<uint16_t>(rc);
      }
    } else if (line[0] == 'C' && line[1] == ' ') {
      int c = -1;
      unsigned a = 0, s = 0, sp = 0;
      if (std::sscanf(line + 2, "%d %u %u %u", &c, &a, &s, &sp) == 4 && c >= 0 && c < kCategoryCount) {
        parsed.catAttempted[c] = static_cast<uint16_t>(a);
        parsed.catSolved[c] = static_cast<uint16_t>(s);
        parsed.catSolvedPure[c] = static_cast<uint16_t>(sp);
      }
    } else if (line[0] == 'R' && line[1] == ' ') {
      int d = -1;
      unsigned cor = 0, tot = 0, sec = 0, pts = 0;
      if (std::sscanf(line + 2, "%d %u %u %u %u", &d, &cor, &tot, &sec, &pts) == 5 && d >= 0 &&
          d < kDifficultyCount) {
        if (parsed.recordCount[d] < kMaxRecords) {
          auto& rec = parsed.records[d][parsed.recordCount[d]++];
          rec.correct = static_cast<uint8_t>(cor);
          rec.total = static_cast<uint8_t>(tot);
          rec.elapsedSec = static_cast<uint16_t>(sec);
          rec.points = static_cast<uint16_t>(pts);
        }
      }
    }

    if (!nl) break;
    p = nl + 1;
  }
  st = parsed;
  return true;
}

Game::Game() = default;

void Game::openMenu() {
  phase_ = Phase::Menu;
  feedback_ = nullptr;
  resetConfirmPending_ = false;
}

void Game::openArchive(ArchiveTab tab) {
  phase_ = Phase::Archive;
  archiveTab_ = tab;
  top10Diff_ = difficulty_;
  resetConfirmPending_ = false;
}

void Game::setArchiveTab(ArchiveTab tab) {
  archiveTab_ = tab;
  resetConfirmPending_ = false;
}

void Game::setTop10Difficulty(Difficulty d) { top10Diff_ = d; }

void Game::setDifficulty(Difficulty d) { difficulty_ = d; }

void Game::setCategoryFilter(CategoryFilter f) { categoryFilter_ = f; }

int Game::totalCount(Difficulty d, Category c) const {
  int n = 0;
  for (int i = 0; i < kRiddleCount; ++i) {
    if (kRiddles[i].difficulty == static_cast<uint8_t>(d) && kRiddles[i].category == static_cast<uint8_t>(c)) {
      ++n;
    }
  }
  return n;
}

int Game::remainingCount(Difficulty d, Category c) const {
  int n = 0;
  for (int i = 0; i < kRiddleCount; ++i) {
    if (kRiddles[i].difficulty == static_cast<uint8_t>(d) && kRiddles[i].category == static_cast<uint8_t>(c) &&
        !stats_.isSolved(i)) {
      ++n;
    }
  }
  return n;
}

int Game::totalForDifficulty(Difficulty d) const {
  int n = 0;
  for (int i = 0; i < kRiddleCount; ++i) {
    if (kRiddles[i].difficulty == static_cast<uint8_t>(d)) ++n;
  }
  return n;
}

int Game::remainingForDifficulty(Difficulty d) const {
  int n = 0;
  for (int i = 0; i < kRiddleCount; ++i) {
    if (kRiddles[i].difficulty == static_cast<uint8_t>(d) && !stats_.isSolved(i)) ++n;
  }
  return n;
}

int Game::remainingTotal() const {
  int n = 0;
  for (int i = 0; i < kRiddleCount; ++i) {
    if (!stats_.isSolved(i)) ++n;
  }
  return n;
}

void Game::resetSolvedProgress() {
  stats_.clearSolved();
  resetConfirmPending_ = false;
}

int Game::pickNextRiddle(uint32_t seed) {
  int unsolved[kRiddleCount];
  int unsolvedCount = 0;
  int allMatch[kRiddleCount];
  int allCount = 0;

  const uint8_t targetDiff = static_cast<uint8_t>(difficulty_);
  for (int i = 0; i < kRiddleCount; ++i) {
    if (kRiddles[i].difficulty != targetDiff) continue;
    const uint8_t cat = kRiddles[i].category;
    bool match = false;
    if (categoryFilter_ == CategoryFilter::Random) {
      match = (cat < kFreeCategoryCount);  // Random never triggers timed RIFLESSO!
    } else {
      match = (cat == static_cast<uint8_t>(categoryFilter_) - 1);
    }
    if (!match) continue;
    allMatch[allCount++] = i;
    if (!stats_.isSolved(i)) {
      unsolved[unsolvedCount++] = i;
    }
  }

  currentPoolTot_ = allCount;
  if (allCount == 0) return -1;

  uint32_t rng = seed ? seed : 0xA5A55A5Au;
  if (unsolvedCount > 0) {
    currentPoolPos_ = (allCount - unsolvedCount) + 1;
    return unsolved[nextRand(rng) % static_cast<uint32_t>(unsolvedCount)];
  }
  // Pool completed: allow replay of any riddle in pool
  currentPoolPos_ = allCount;
  return allMatch[nextRand(rng) % static_cast<uint32_t>(allCount)];
}

void Game::beginRiddle(int id) {
  currentRiddleId_ = id;
  hintsRevealed_ = 0;
  input_[0] = '\0';
  lastSubmitted_[0] = '\0';
  feedback_ = nullptr;
  lastCorrect_ = false;
  kbMode_ = (kRiddles[id].inputMode == 1) ? KeyboardMode::Numeric : KeyboardMode::Alpha;
  riddleStartSec_ = sprintElapsedSec_;
  phase_ = Phase::Playing;
}

bool Game::startPlay(uint32_t seed) {
  if (categoryFilter_ == CategoryFilter::Riflesso) {
    // Build a 5-riddle (or pool-size) sprint in chosen difficulty (unsolved first, then shuffled)
    int unsolved[24];
    int uCount = 0;
    int solved[24];
    int sCount = 0;
    const uint8_t d = static_cast<uint8_t>(difficulty_);
    for (int i = 0; i < kRiddleCount; ++i) {
      if (kRiddles[i].difficulty == d && kRiddles[i].category == static_cast<uint8_t>(Category::Riflesso)) {
        if (!stats_.isSolved(i)) {
          unsolved[uCount++] = i;
        } else {
          solved[sCount++] = i;
        }
      }
    }
    uint32_t rng = seed ? seed : 0xC0FFEE11u;
    auto shuffle = [&](int* arr, int n) {
      for (int i = n - 1; i > 0; --i) {
        const int j = static_cast<int>(nextRand(rng) % static_cast<uint32_t>(i + 1));
        std::swap(arr[i], arr[j]);
      }
    };
    shuffle(unsolved, uCount);
    shuffle(solved, sCount);

    int filled = 0;
    for (int i = 0; i < uCount && filled < kSprintLength; ++i) sprintIds_[filled++] = unsolved[i];
    for (int i = 0; i < sCount && filled < kSprintLength; ++i) sprintIds_[filled++] = solved[i];
    // For Sfinge (4 Riflesso riddles), pad the 5th from Enigma Riflesso if needed so sprint is always 5!
    if (filled < kSprintLength) {
      int extra[24];
      int eCount = 0;
      for (int i = 0; i < kRiddleCount; ++i) {
        if (kRiddles[i].category == static_cast<uint8_t>(Category::Riflesso) && kRiddles[i].difficulty != d) {
          extra[eCount++] = i;
        }
      }
      shuffle(extra, eCount);
      for (int i = 0; i < eCount && filled < kSprintLength; ++i) sprintIds_[filled++] = extra[i];
    }

    sprintIndex_ = 0;
    sprintCorrect_ = 0;
    sprintElapsedSec_ = 0;
    sprintLastPoints_ = 0;
    lastRankInserted_ = -1;
    currentPoolPos_ = 1;
    currentPoolTot_ = kSprintLength;
    beginRiddle(sprintIds_[0]);
    return true;
  }

  const int id = pickNextRiddle(seed);
  if (id < 0) return false;
  beginRiddle(id);
  return true;
}

bool Game::nextRiddle(uint32_t seed) {
  if (isTimedMode()) {
    return startPlay(seed);
  }
  const int id = pickNextRiddle(seed);
  if (id < 0) return false;
  beginRiddle(id);
  return true;
}

void Game::appendChar(char ch) {
  if (phase_ != Phase::Playing) return;
  const size_t len = std::strlen(input_);
  if (len >= static_cast<size_t>(kMaxInputLen)) return;
  if (ch == ' ' && (len == 0 || input_[len - 1] == ' ')) return;
  input_[len] = toUpperAscii(ch);
  input_[len + 1] = '\0';
  feedback_ = nullptr;
}

void Game::backspace() {
  if (phase_ != Phase::Playing) return;
  const size_t len = std::strlen(input_);
  if (len > 0) {
    input_[len - 1] = '\0';
    feedback_ = nullptr;
  }
}

void Game::clearInput() {
  input_[0] = '\0';
  feedback_ = nullptr;
}

void Game::toggleKeyboardMode() {
  kbMode_ = (kbMode_ == KeyboardMode::Alpha) ? KeyboardMode::Numeric : KeyboardMode::Alpha;
}

bool Game::revealNextHint() {
  if (phase_ != Phase::Playing || isTimedMode()) return false;
  if (hintsRevealed_ >= 2) return false;
  ++hintsRevealed_;
  feedback_ = nullptr;
  return true;
}

void Game::tickSecond() {
  if (phase_ == Phase::Playing && isTimedMode() && sprintElapsedSec_ < 5999) {
    ++sprintElapsedSec_;
  }
}

int Game::insertSprintRecord(Difficulty d, const SprintRecord& rec) {
  const int di = static_cast<int>(d);
  auto& list = stats_.records[di];
  int cnt = std::min<int>(stats_.recordCount[di], kMaxRecords);
  int pos = cnt;
  for (int i = 0; i < cnt; ++i) {
    if (rec.points > list[i].points || (rec.points == list[i].points && rec.elapsedSec < list[i].elapsedSec)) {
      pos = i;
      break;
    }
  }
  if (pos >= kMaxRecords) return -1;
  if (cnt < kMaxRecords) ++cnt;
  for (int i = cnt - 1; i > pos; --i) list[i] = list[i - 1];
  list[pos] = rec;
  stats_.recordCount[di] = static_cast<uint8_t>(cnt);
  return pos;
}

void Game::finishSprint() {
  // Points: 160 per correct + speed bonus (up to 200 for fast full runs)
  const int base = sprintCorrect_ * 160;
  const int parSec = kSprintLength * 30;  // 150s par
  const int speedBonus = (sprintCorrect_ > 0 && sprintElapsedSec_ < parSec)
                             ? ((parSec - static_cast<int>(sprintElapsedSec_)) * sprintCorrect_ * 40) / (parSec * 1)
                             : 0;
  sprintLastPoints_ = static_cast<uint16_t>(base + speedBonus);

  SprintRecord rec{};
  rec.correct = static_cast<uint8_t>(sprintCorrect_);
  rec.total = kSprintLength;
  rec.elapsedSec = sprintElapsedSec_;
  rec.points = sprintLastPoints_;
  lastRankInserted_ = insertSprintRecord(difficulty_, rec);
  phase_ = Phase::SprintSummary;
}

SubmitOutcome Game::submitAnswer() {
  if (phase_ != Phase::Playing) return SubmitOutcome::Empty;
  if (input_[0] == '\0') return SubmitOutcome::Empty;

  const auto& r = kRiddles[currentRiddleId_];
  const bool ok = validateAnswer(input_, r.accepted);

  if (!ok) {
    if (isTimedMode()) {
      // In timed RIFLESSO, a wrong answer still allows quick retry, or user can press SALTA
      feedback_ = "NON ESATTO - RIPROVA O SALTA";
      return SubmitOutcome::Wrong;
    }
    feedback_ = "NON ESATTO - RIPROVA O USA INDIZIO";
    return SubmitOutcome::Wrong;
  }

  std::snprintf(lastSubmitted_, sizeof(lastSubmitted_), "%s", input_);
  lastCorrect_ = true;
  const int cat = r.category;
  ++stats_.catAttempted[cat];
  ++stats_.catSolved[cat];
  if (hintsRevealed_ == 0) ++stats_.catSolvedPure[cat];
  stats_.markSolved(currentRiddleId_);
  ++stats_.currentStreak;
  if (stats_.currentStreak > stats_.bestStreak) stats_.bestStreak = stats_.currentStreak;

  if (isTimedMode()) {
    const uint16_t dt = (sprintElapsedSec_ >= riddleStartSec_) ? (sprintElapsedSec_ - riddleStartSec_) : 1;
    stats_.riflessoTotalSec += std::max<uint16_t>(1, dt);
    ++stats_.riflessoCount;
    ++sprintCorrect_;
    ++sprintIndex_;
    if (sprintIndex_ >= kSprintLength) {
      finishSprint();
      return SubmitOutcome::SprintFinished;
    }
    currentPoolPos_ = sprintIndex_ + 1;
    beginRiddle(sprintIds_[sprintIndex_]);
    return SubmitOutcome::Correct;
  }

  phase_ = Phase::Solution;
  return SubmitOutcome::Correct;
}

SubmitOutcome Game::giveUpOrSkip() {
  if (phase_ != Phase::Playing) return SubmitOutcome::Empty;
  const auto& r = kRiddles[currentRiddleId_];
  const int cat = r.category;
  ++stats_.catAttempted[cat];
  stats_.currentStreak = 0;
  lastCorrect_ = false;
  lastSubmitted_[0] = '\0';

  if (isTimedMode()) {
    ++sprintIndex_;
    if (sprintIndex_ >= kSprintLength) {
      finishSprint();
      return SubmitOutcome::SprintFinished;
    }
    currentPoolPos_ = sprintIndex_ + 1;
    beginRiddle(sprintIds_[sprintIndex_]);
    return SubmitOutcome::Wrong;
  }

  phase_ = Phase::Solution;
  return SubmitOutcome::Wrong;
}

int Game::categoryAccuracyPct(Category c) const {
  const int i = static_cast<int>(c);
  if (stats_.catAttempted[i] == 0) return 0;
  return static_cast<int>((static_cast<uint32_t>(stats_.catSolved[i]) * 100u) / stats_.catAttempted[i]);
}

int Game::categoryPurePct(Category c) const {
  const int i = static_cast<int>(c);
  if (stats_.catAttempted[i] == 0) return 0;
  return static_cast<int>((static_cast<uint32_t>(stats_.catSolvedPure[i]) * 100u) / stats_.catAttempted[i]);
}

int Game::riflessoAvgSec() const {
  if (stats_.riflessoCount == 0) return 0;
  return static_cast<int>((stats_.riflessoTotalSec + stats_.riflessoCount / 2) / stats_.riflessoCount);
}

Category Game::strongestCategory() const {
  int bestIdx = 0;
  int bestPct = -1;
  for (int i = 0; i < kCategoryCount; ++i) {
    if (stats_.catAttempted[i] == 0) continue;
    const int p = categoryAccuracyPct(static_cast<Category>(i));
    if (p > bestPct) {
      bestPct = p;
      bestIdx = i;
    }
  }
  return static_cast<Category>(bestIdx);
}

Category Game::weakestCategory() const {
  int worstIdx = 0;
  int worstPct = 101;
  for (int i = 0; i < kCategoryCount; ++i) {
    if (stats_.catAttempted[i] == 0) continue;
    const int p = categoryAccuracyPct(static_cast<Category>(i));
    if (p < worstPct) {
      worstPct = p;
      worstIdx = i;
    }
  }
  return static_cast<Category>(worstIdx);
}

}  // namespace indovinella
