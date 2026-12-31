#include <cassert>
#include <cstdio>
#include <cstring>

#include "IndovinellaCore.h"

using namespace indovinella;

namespace {

void testCatalogIntegrity() {
  Game g;
  assert(kRiddleCount == 120);
  assert(g.totalForDifficulty(Difficulty::Acuto) == 60);
  assert(g.totalForDifficulty(Difficulty::Enigma) == 36);
  assert(g.totalForDifficulty(Difficulty::Sfinge) == 24);
  assert(g.remainingTotal() == 120);

  const int expectedByDiff[3] = {10, 6, 4};
  for (int d = 0; d < kDifficultyCount; ++d) {
    for (int c = 0; c < kCategoryCount; ++c) {
      const int tot = g.totalCount(static_cast<Difficulty>(d), static_cast<Category>(c));
      assert(tot == expectedByDiff[d]);
      assert(g.remainingCount(static_cast<Difficulty>(d), static_cast<Category>(c)) == tot);
    }
  }

  for (int i = 0; i < kRiddleCount; ++i) {
    const auto& r = kRiddles[i];
    assert(r.id == i);
    assert(r.question && r.question[0] != '\0');
    assert(r.canonical && r.canonical[0] != '\0');
    assert(r.accepted && r.accepted[0] != '\0');
    assert(r.hint1 && r.hint1[0] != '\0');
    assert(r.hint2 && r.hint2[0] != '\0');
    assert(r.explanation && r.explanation[0] != '\0');

    // Every canonical answer must pass our own semantic validator!
    if (!validateAnswer(r.canonical, r.accepted)) {
      std::fprintf(stderr, "FAIL: riddle #%d canonical '%s' did not match accepted '%s'\n", i, r.canonical, r.accepted);
      assert(false);
    }

    // Every VISIVO riddle must have a 1-bit diagram
    if (r.category == static_cast<uint8_t>(Category::Visivo)) {
      assert(r.diagramKind != 0);
    }
  }
}

void testSemanticValidator() {
  // User's exact example: "Il terreno" / "la terra" / "terreno" / "suolo"
  const char* terraSpec = "TERRENO|TERRA|SUOLO|PAVIMENTO";
  assert(validateAnswer("Il terreno", terraSpec));
  assert(validateAnswer("la terra", terraSpec));
  assert(validateAnswer("TERRENO", terraSpec));
  assert(validateAnswer("un terreno", terraSpec));
  assert(validateAnswer("suolo", terraSpec));
  assert(validateAnswer("tereno", terraSpec));  // 1-char typo tolerance (>= 5 alpha)
  assert(!validateAnswer("cielo", terraSpec));

  // Articles, punctuation, token containment, plural/typo
  const char* bucaSpec = "BUCA|BUCO|FOSSA|FORO";
  assert(validateAnswer("una buca", bucaSpec));
  assert(validateAnswer("LA BUCA", bucaSpec));
  assert(validateAnswer("un buco", bucaSpec));
  assert(validateAnswer("una buca profonda", bucaSpec));
  assert(!validateAnswer("casa", bucaSpec));

  const char* ombraSpec = "OMBRA|LA TUA OMBRA|LOMBRA";
  assert(validateAnswer("l'ombra", ombraSpec));
  assert(validateAnswer("LOMBRA", ombraSpec));
  assert(validateAnswer("ombre", ombraSpec));  // plural edit distance 1

  // Number words <-> digits
  assert(validateAnswer("cinque", "5|CINQUE"));
  assert(validateAnswer("5", "5|CINQUE"));
  assert(validateAnswer("quarantasette", "47|QUARANTASETTE"));
  assert(validateAnswer("zero", "0|ZERO"));
  assert(!validateAnswer("4", "5|CINQUE"));
  assert(!validateAnswer("10", "5|CINQUE"));

  // Short words remain strict (no 1-char fuzzy match on <= 4 letters)
  assert(!validateAnswer("ORE", "ORO"));
  assert(validateAnswer("ORO", "ORO"));
  assert(!validateAnswer("", "BUCA"));
}

void testFreePlayAndRemainingCounters() {
  Game g;
  g.setDifficulty(Difficulty::Acuto);
  g.setCategoryFilter(CategoryFilter::Random);

  // Random must never pick RIFLESSO
  for (uint32_t s = 1; s <= 40; ++s) {
    assert(g.startPlay(s));
    assert(g.currentRiddle().category < kFreeCategoryCount);
    assert(!g.isTimedMode());
  }

  // Solve a specific Laterale riddle without hints
  g.setCategoryFilter(CategoryFilter::Laterale);
  assert(g.startPlay(12345));
  const int beforeRem = g.remainingCount(Difficulty::Acuto, Category::Laterale);
  assert(beforeRem == 10);

  // Wrong answer stays on Playing with feedback
  g.appendChar('X');
  g.appendChar('Y');
  g.appendChar('Z');
  assert(g.submitAnswer() == SubmitOutcome::Wrong);
  assert(g.phase() == Phase::Playing);
  assert(g.feedback() != nullptr);

  // Clear and enter canonical answer
  g.clearInput();
  const char* canon = g.currentRiddle().canonical;
  for (size_t i = 0; canon[i] != '\0'; ++i) g.appendChar(canon[i]);
  assert(g.submitAnswer() == SubmitOutcome::Correct);
  assert(g.phase() == Phase::Solution);
  assert(g.lastWasCorrect());
  assert(g.remainingCount(Difficulty::Acuto, Category::Laterale) == 9);
  assert(g.remainingTotal() == 119);
  assert(g.categoryAccuracyPct(Category::Laterale) == 100);
  assert(g.categoryPurePct(Category::Laterale) == 100);

  // Reset solved restores 120 remaining
  g.resetSolvedProgress();
  assert(g.remainingTotal() == 120);
}

void testTimedRiflessoSprintAndPersistence() {
  Game g;
  g.setDifficulty(Difficulty::Acuto);
  g.setCategoryFilter(CategoryFilter::Riflesso);
  assert(g.startPlay(777));
  assert(g.isTimedMode());
  assert(!g.revealNextHint());  // No hints allowed in timed mode!

  // Complete all 5 sprint riddles (4 right, 1 skipped)
  for (int i = 0; i < kSprintLength; ++i) {
    for (int s = 0; s < 10; ++s) g.tickSecond();
    if (i < 4) {
      const char* canon = g.currentRiddle().canonical;
      for (size_t k = 0; canon[k] != '\0'; ++k) g.appendChar(canon[k]);
      const auto out = g.submitAnswer();
      assert(out == SubmitOutcome::Correct);
    } else {
      const auto out = g.giveUpOrSkip();
      assert(out == SubmitOutcome::SprintFinished);
    }
  }

  assert(g.phase() == Phase::SprintSummary);
  assert(g.sprintCorrect() == 4);
  assert(g.sprintElapsedSec() == 50);
  assert(g.sprintLastPoints() > 640);
  assert(g.lastRankInserted() == 0);
  assert(g.stats().recordCount[0] == 1);
  assert(g.riflessoAvgSec() == 10);

  // Pack / unpack persistence round-trip
  char buf[2048] = {};
  const size_t n = packStats(g.stats(), buf, sizeof(buf));
  assert(n > 20);

  Stats restored{};
  assert(unpackStats(buf, restored));
  assert(restored.recordCount[0] == 1);
  assert(restored.records[0][0].correct == 4);
  assert(restored.records[0][0].elapsedSec == 50);
  assert(restored.records[0][0].points == g.sprintLastPoints());
  assert(restored.riflessoCount == 4);
  assert(restored.riflessoTotalSec == 40);
  assert(restored.bestStreak == g.stats().bestStreak);
}

}  // namespace

int main() {
  testCatalogIntegrity();
  testSemanticValidator();
  testFreePlayAndRemainingCounters();
  testTimedRiflessoSprintAndPersistence();
  std::printf("indovinella host tests: ALL PASSED (120 riddles verified)\n");
  return 0;
}
