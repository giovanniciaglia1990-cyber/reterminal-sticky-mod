#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "CrittofraseCore.h"

using namespace crittofrase;

namespace {

int passed = 0;

void check(bool cond, const char* msg) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    std::exit(1);
  }
  ++passed;
}

void testDatabaseAndWrapping() {
  check(kPhraseCount >= 100, "at least 100 phrases");
  check(kPhraseCount == 150, "exactly 150 phrases");

  for (size_t i = 0; i < kPhraseCount; ++i) {
    const auto& p = kPhrases[i];
    check(p.id == i + 1, "sequential id");
    check(p.category != nullptr && p.category[0] != '\0', "non-empty category");
    check(p.text != nullptr && p.text[0] != '\0', "non-empty text");
    check(p.par >= 4 && p.par <= 10, "reasonable par");

    PhraseCell cells[kMaxPhraseLen];
    const int n = decodeUtf8Phrase(p.text, cells, kMaxPhraseLen);
    check(n >= 25 && n <= 45, "phrase codepoint length 25..45");

    WrappedLine lines[kMaxWrappedLines];
    const int lineCount = wrapCells(cells, n, 14, lines, kMaxWrappedLines);
    check(lineCount >= 1 && lineCount <= 4, "phrase wraps into 1..4 lines at maxCols=14");

    // Verify no word is split across lines (unless single word > 14 chars)
    for (int r = 0; r < lineCount; ++r) {
      check(lines[r].count > 0 && lines[r].count <= 14, "line count within maxCols=14");
      const int endIdx = lines[r].start + lines[r].count;
      if (endIdx < n && cells[endIdx - 1].codepoint != ' ' && cells[endIdx].codepoint != ' ') {
        // Only allowed if the single word itself exceeds 14 characters
        int wStart = endIdx - 1;
        while (wStart > 0 && cells[wStart - 1].codepoint != ' ') --wStart;
        int wEnd = endIdx;
        while (wEnd < n && cells[wEnd].codepoint != ' ') ++wEnd;
        check((wEnd - wStart) > 14, "word was split unexpectedly across lines");
      }
    }
  }
}

void testInitialVisibilityAndAccents() {
  Game g;
  // Phrase 7: "IL TEMPO È UNA DIMENSIONE RELATIVA" (index 6)
  g.startNewGame(Difficulty::Standard, 6, 42);
  check(g.phase() == Phase::Exploration, "starts in Exploration");
  check(g.lives() == 5, "Standard starts with 5 lives");
  check(g.bitCount() == 0, "Standard starts with 0 bits");
  check(g.vowelCost() == 2, "Standard vowel cost 2");
  check(g.categoryUnlocked(), "Standard category unlocked");
  check(g.revealedLetterCells() == 0, "Standard starts with 0 revealed letters");

  // Spaces are visible from start
  bool foundSpace = false;
  bool foundAccentedE = false;
  for (int i = 0; i < g.cellCount(); ++i) {
    if (g.cell(i).codepoint == ' ') {
      foundSpace = true;
      check(g.cell(i).revealed, "space visible initially");
    }
    if (g.cell(i).codepoint == 0x00C8) {  // 'È'
      foundAccentedE = true;
      check(g.cell(i).baseLetter == 'E', "È normalizes to E");
      check(!g.cell(i).revealed, "È hidden initially");
    }
  }
  check(foundSpace, "phrase contains spaces");
  check(foundAccentedE, "phrase contains È");

  // Vowels locked when bits < 2
  check(g.keyState('E') == KeyVisualState::Locked, "E locked at 0 bits");
  check(g.guessLetter('E') == GuessOutcome::LockedVowel, "cannot buy E at 0 bits");
  check(g.moves() == 0, "locked vowel does not increment moves");

  // Earn 2 bits with consonants T and L (each +1 fixed regardless of occurrences)
  check(g.guessLetter('T') == GuessOutcome::Hit, "T present");
  check(g.bitCount() == 1, "T gives exactly +1 bit (fixed)");
  check(g.keyState('T') == KeyVisualState::Present, "T marked Present");
  check(g.keyState('E') == KeyVisualState::Locked, "E still locked at 1 bit");

  check(g.guessLetter('L') == GuessOutcome::Hit, "L present");
  check(g.bitCount() == 2, "L gives +1 bit -> 2 bits");
  check(g.keyState('E') == KeyVisualState::Available, "E unlocked at 2 bits");

  // Buy E -> reveals BOTH 'E' and 'È'
  check(g.guessLetter('E') == GuessOutcome::Hit, "E bought and found");
  check(g.bitCount() == 0, "E costs 2 bits");
  check(g.keyState('E') == KeyVisualState::Present, "E marked Present");
  for (int i = 0; i < g.cellCount(); ++i) {
    if (g.cell(i).codepoint == 0x00C8 || g.cell(i).codepoint == 'E') {
      check(g.cell(i).revealed, "calling E reveals both E and È");
    }
  }

  // Punctuation visibility (Phrase 23: "TRA IL DIRE E IL FARE C'È IL MARE", index 22)
  g.startNewGame(Difficulty::Standard, 22, 99);
  bool foundApos = false;
  for (int i = 0; i < g.cellCount(); ++i) {
    if (g.cell(i).codepoint == '\'') {
      foundApos = true;
      check(g.cell(i).revealed, "apostrophe visible initially");
    }
  }
  check(foundApos, "phrase 23 contains apostrophe");
}

void testEconomyMissRules() {
  Game g;
  // Phrase 1: "NULLA SI CREA E NULLA SI DISTRUGGE" (no Z, no O)
  g.startNewGame(Difficulty::Standard, 0, 123);

  // Consonant miss loses 1 life
  check(g.guessLetter('Z') == GuessOutcome::MissConsonant, "Z absent");
  check(g.lives() == 4, "consonant miss costs 1 life");
  check(g.keyState('Z') == KeyVisualState::Absent, "Z marked Absent");
  check(g.guessLetter('Z') == GuessOutcome::AlreadyTried, "cannot retry absent letter");

  // Earn 2 bits, then miss vowel O -> costs 2 bits, 0 lives lost!
  check(g.guessLetter('N') == GuessOutcome::Hit, "N hit");
  check(g.guessLetter('L') == GuessOutcome::Hit, "L hit");
  check(g.bitCount() == 2, "2 bits earned");
  check(g.lives() == 4, "lives unchanged after hits");

  check(g.guessLetter('O') == GuessOutcome::MissVowel, "O absent vowel");
  check(g.bitCount() == 0, "vowel miss still spends 2 bits");
  check(g.lives() == 4, "vowel miss NEVER loses a life");
  check(g.keyState('O') == KeyVisualState::Absent, "O marked Absent");
}

void testDifficulties() {
  Game g;
  // Relax: 6 lives, 2 bits, vowel cost 1, 2 distinct letters revealed
  g.startNewGame(Difficulty::Relax, 0, 777);
  check(g.lives() == 6, "Relax 6 lives");
  check(g.bitCount() == 2, "Relax 2 bits");
  check(g.vowelCost() == 1, "Relax vowel cost 1");
  check(g.categoryUnlocked(), "Relax category visible");
  check(g.keyState('A') == KeyVisualState::Available || g.keyState('A') == KeyVisualState::Present,
        "Relax vowels unlocked at start");
  check(g.revealedLetterCells() > 0, "Relax starts with revealed letters");

  // Shannon: 4 lives, 0 bits, vowel cost 2, category hidden
  g.startNewGame(Difficulty::Shannon, 0, 777);
  check(g.lives() == 4, "Shannon 4 lives");
  check(g.bitCount() == 0, "Shannon 0 bits");
  check(g.vowelCost() == 2, "Shannon vowel cost 2");
  check(!g.categoryUnlocked(), "Shannon category hidden initially");
  check(!g.unlockCategory(), "cannot unlock category at 0 bits");

  check(g.guessLetter('N') == GuessOutcome::Hit, "N hit");
  check(g.guessLetter('L') == GuessOutcome::Hit, "L hit");
  check(g.bitCount() == 2, "earned 2 bits");
  check(g.canUnlockCategory(), "can unlock category at 2 bits");
  check(g.unlockCategory(), "category unlocked");
  check(g.categoryUnlocked(), "categoryUnlocked flag true");
  check(g.bitCount() == 0, "category unlock spent 2 bits");
}

void testAllInFlow() {
  Game g;
  // Phrase 1: "NULLA SI CREA E NULLA SI DISTRUGGE"
  g.startNewGame(Difficulty::Standard, 0, 1);
  check(g.guessLetter('N') == GuessOutcome::Hit, "reveal N");
  const int pctBefore = g.discoveredPercent();
  check(pctBefore > 0 && pctBefore < 100, "partial discovery");

  g.enterAllIn();
  check(g.phase() == Phase::AllIn, "entered ALL_IN");
  check(g.discoveredPercentBeforeAllIn() == pctBefore, "captured discovery pct before ALL_IN");
  check(g.allInCursor() >= 0 && !g.cell(g.allInCursor()).revealed, "cursor on first empty cell");

  // Cancel without penalty
  const int livesBefore = g.lives();
  g.cancelAllIn();
  check(g.phase() == Phase::Exploration, "cancel returns to Exploration");
  check(g.lives() == livesBefore, "cancel has no penalty");

  // Wrong ALL_IN costs 1 life and discards draft (no free info leaked)
  g.enterAllIn();
  for (int i = 0; i < g.cellCount(); ++i) {
    if (g.cell(i).baseLetter != 0 && !g.cell(i).revealed) {
      g.typeAllInLetter('M');  // wrong fill
    }
  }
  check(g.isDraftComplete(), "draft complete");
  check(!g.submitAllIn(), "wrong draft rejected");
  check(g.phase() == Phase::Exploration, "wrong ALL_IN returns to Exploration if lives > 0");
  check(g.lives() == livesBefore - 1, "wrong ALL_IN costs 1 life");
  for (int i = 0; i < g.cellCount(); ++i) {
    check(g.cell(i).draftLetter == 0, "draft cleared after wrong submit");
  }

  // Exact ALL_IN wins!
  g.enterAllIn();
  for (int i = 0; i < g.cellCount(); ++i) {
    if (g.cell(i).baseLetter != 0 && !g.cell(i).revealed) {
      g.setAllInCursor(i);
      g.typeAllInLetter(g.cell(i).baseLetter);
    }
  }
  check(g.submitAllIn(), "correct draft wins");
  check(g.phase() == Phase::Victory, "Victory phase");
  check(g.stats().played == 1 && g.stats().won == 1 && g.stats().streak == 1, "stats updated on win");

  // Game Over on 0 lives via wrong consonant guesses
  Game loseGame;
  loseGame.startNewGame(Difficulty::Shannon, 0, 1);  // 4 lives
  const char misses[4] = {'B', 'F', 'H', 'K'};
  for (int i = 0; i < 3; ++i) {
    check(loseGame.guessLetter(misses[i]) == GuessOutcome::MissConsonant, "miss consonant");
  }
  check(loseGame.guessLetter(misses[3]) == GuessOutcome::Lost, "4th miss triggers GameOver");
  check(loseGame.phase() == Phase::GameOver, "GameOver phase");
  check(loseGame.lives() == 0, "0 lives left");
}

void testDpadNavigationAndStatsPack() {
  Game g;
  g.startNewGame(Difficulty::Shannon, 0, 1);
  // In Shannon with locked category, row -1 is reachable via Up from row 0
  g.setCursor(0, 0);
  g.moveCursor(-1, 0);
  check(g.cursorRow() == -1, "Up from row 0 reaches Shannon header unlock");
  g.moveCursor(1, 0);
  check(g.cursorRow() == 0, "Down returns to unified row 0 (ABCDEFG)");
  g.moveCursor(0, -1);
  check(g.cursorCol() == 6, "Left wraps around row 0");
  check(g.focusedLetter() == 'G', "focused letter is G");

  // Top 10 sorting & cap (lower discoveredPct wins, then fewer moves, then more lives/bits)
  Stats s{12, 9, 3, 5, static_cast<uint8_t>(Difficulty::Shannon), 42};
  for (int i = 0; i < 12; ++i) {
    RecordEntry e;
    e.phraseId = static_cast<uint16_t>(i + 1);
    e.discoveredPct = static_cast<uint8_t>(90 - i * 5);
    e.moves = static_cast<uint8_t>(10 - (i % 4));
    e.livesLeft = 3;
    e.bitsLeft = 1;
    Game::insertRecord(s, Difficulty::Shannon, e);
  }
  check(s.recordCount[static_cast<int>(Difficulty::Shannon)] == kMaxRecords, "records capped at 10");
  check(s.records[static_cast<int>(Difficulty::Shannon)][0].discoveredPct == 35, "best record (35%) ranked #1");
  check(s.records[static_cast<int>(Difficulty::Shannon)][9].discoveredPct == 80, "10th record is 80%");

  char buf[1024];
  const size_t n = packStats(s, buf, sizeof(buf));
  check(n > 0, "packStats v2 succeeded");
  Stats loaded{};
  check(unpackStats(buf, loaded), "unpackStats v2 succeeded");
  check(loaded.played == 12 && loaded.won == 9 && loaded.streak == 3 && loaded.bestStreak == 5 &&
            loaded.lastDifficulty == static_cast<uint8_t>(Difficulty::Shannon) && loaded.nextPhraseIndex == 42,
        "stats header round-trip matches");
  check(loaded.recordCount[static_cast<int>(Difficulty::Shannon)] == kMaxRecords, "loaded 10 Shannon records");
  check(loaded.records[static_cast<int>(Difficulty::Shannon)][0].discoveredPct == 35,
        "loaded #1 record matches");

  // v1 backward compatibility
  Stats v1{};
  check(unpackStats("1 5 3 2 2 0 7\n", v1), "unpackStats v1 backward compatible");
  check(v1.played == 5 && v1.won == 3 && v1.recordCount[0] == 0, "v1 fields loaded cleanly");
}

}  // namespace

int main() {
  testDatabaseAndWrapping();
  testInitialVisibilityAndAccents();
  testEconomyMissRules();
  testDifficulties();
  testAllInFlow();
  testDpadNavigationAndStatsPack();
  std::printf("PASS: %d assertions passed\n", passed);
  return 0;
}
