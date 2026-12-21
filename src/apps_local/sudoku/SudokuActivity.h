#pragma once

// Sudoku personalizzato per reTerminal Sticky Mod (CrossPlay src/apps_local/sudoku/).
// Vedi my_mod/specs/sudoku.md per tutte le scelte UX bloccate:
//   - Griglia 9x9 pulita (zero aiuti/evidenziazioni automatiche), dither 25% solo
//     sugli indizi fissi.
//   - Unico tasto MATITA + tastierino 2x5 (1..9 + cancella).
//   - Doppio flusso ibrido (Casella->Numero, Numero->Caselle, Matita->Numero->Caselle)
//     e deselezione toccando fuori dal campo.
//   - Orologino nascosto di default (0 refresh); al tap mostra MM:SS aggiornato ogni 1s.
//   - Solo 3 difficolta (DIFFICILE, MOLTO DIFFICILE, ESTREMO offline verificato).
//   - Record + storico tempi per difficolta + percentile (personale >= 3 partite).
//   - Tasti fisici: UP = Matita, DOWN = Undo, CONFIRM = Full Refresh manuale.
//   - Pausa/Standby: onExit() salva e ferma il tempo; Menu nasconde la griglia.

#include <memory>

#include "../../activities/Activity.h"
#include "../ui/ToyboxScreen.h"
#include "SudokuFlow.h"
#include "SudokuGame.h"
#include "SudokuStickyMod.h"
#include "SudokuStickyScreens.h"

class SudokuActivity final : public Activity {
 public:
  SudokuActivity(GfxRenderer& renderer, MappedInputManager& mappedInput) : Activity("Sudoku", renderer, mappedInput) {}
  ~SudokuActivity() override = default;

  static std::unique_ptr<Activity> create(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool handleHomeGesture() override;

 private:
  void goTo(sudoku::Screen next, bool forceFullRefresh = true);
  void beginGame(sudoku_sticky::Diff diff);
  void cancelCarve();
  void recordResult();
  void loadState();
  void saveState();
  void tickClock();
  void requestFastOrFull(bool forceFull = false);
  void renderBoardDigits(const freeink::ui::DeviceContext& device) const;
  uint32_t surfaceMeaning() const override;

  sudoku::Screen screen = sudoku::Screen::Menu;
  sudoku::Game game{};
  sudoku_sticky::Records records{};
  sudoku::Workspace work{};

  sudoku_sticky::Diff activeDiff = sudoku_sticky::Diff::Hard;
  sudoku_sticky::Diff menuDiff = sudoku_sticky::Diff::Hard;
  sudoku_sticky::DigitFont digitFont = sudoku_sticky::DigitFont::Sans;
  sudoku_sticky::InputState inputState{};
  bool hasGame = false;

  bool generating = false;
  bool generateDeferred = false;
  sudoku_sticky::Diff generatingDiff = sudoku_sticky::Diff::Hard;
  uint32_t rng = 0;

  unsigned long lastTickMs = 0;
  uint32_t lastDisplayedSec = 0xFFFFFFFFu;

  bool resultRecorded = false;
  bool newBest = false;
  sudoku_sticky::PercentileResult lastPercentile{};

  bool nextRefreshFull = true;
  int fastRefreshCount = 0;

  toybox::Interactions interactions;
};
