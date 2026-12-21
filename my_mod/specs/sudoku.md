# Specifica UX & Architettura — Modulo Sudoku (`reTerminal Sticky Mod`)

- **Progetto:** `reterminal-sticky-mod` (fork di CrossPlay `ma-r-s/crossplay`, branch `xteink`)
- **Modulo:** Chat 2 — Sudoku (Pilota UX E-Ink)
- **Stato:** Definitiva v3.2 (implementata in C++ in `src/apps_local/sudoku/` + prototipo `my_mod/prototypes/sudoku.html`)
- **Target Hardware:** Seeed Studio reTerminal Sticky (`[env:sticky]` in `platformio.ini`, ESP32-S3, 32 MB Flash, 8 MB Octal PSRAM, schermo E-Ink 3,97" **480×800 verticale @ 235 PPI**, 1-bit `GfxRenderer::BW` / 4 grigi, NO frontlight, controller **SSD2677**, touch **GT911**, 3 tasti fisici `GPIO4/5/6`, MicroSD su bus SPI condiviso col display).
- **Riferimenti vincolanti:** `my_mod/README.md` (Costituzione UX), `docs/design-language.md` (Toybox), `docs/buttons.md`, `my_mod/specs/core-system.md`.

---

## 1. Perimetro e Filosofia ("Carta e Penna Pura")

### Cosa FA nella v1
1. **Esperienza carta e penna essenziale** su schermo verticale `480×800` usabile comodamente **a una mano** col pollice nella metà inferiore.
2. **Solo gli elementi essenziali sullo schermo di gioco:**
   - Micro-riga superiore: tasto **Menu (`≡`)** con sigla difficoltà (`DIFF.` / `M.DIFF.` / `ESTR.`) a sinistra e **iconcina Orologino (`◷`)** a destra.
   - Campo di gioco **9×9** pulito.
   - **Un solo tasto** per attivare/disattivare la modalità **Matita** (`MATITA`).
   - Tastierino con i **9 numeri (`1–9`) + tasto cancella (`⌫`)**.
3. **Orologino a richiesta (live 1s solo quando visibile):**
   - Il cronometro gira sempre in memoria in silenzio (e si salva su MicroSD).
   - Di default è visibile **solo l'icona `◷`** (**0 refresh timer**).
   - Al tap sull'icona compare `MM:SS` e si **aggiorna ogni secondo** (`FAST_REFRESH`); al tap successivo torna l'icona `◷`. Non altera la selezione della cella o del numero.
4. **Doppio flusso di inserimento ibrido automatico:**
   - **Casella → Numero:** selezioni una casella, poi tocchi un numero (o `⌫`).
   - **Numero → Caselle:** senza nessuna casella selezionata, tocchi un numero (o `⌫`) per bloccarlo e poi tocchi in sequenza tutte le caselle in cui inserirlo.
   - **Matita → Numero → Caselle:** tocchi `MATITA`, poi un numero, e ogni casella toccata dopo riceve quel numero come nota a matita (ritoccandola lo toglie).
   - **Toccare fuori dal campo di gioco** deseleziona immediatamente sia la casella sia il numero attivo.
5. **Solo 3 difficoltà esperte + Menu Record (fisso in 480×800, zero scroll):**
   - **`DIFFICILE`** → `Level::Hard` nativo di `SudokuCore` (`NakedPair` / `HiddenPair`).
   - **`MOLTO DIFFICILE`** → `Level::Expert` nativo di `SudokuCore` (`NakedTriple`, `HiddenTriple`, `XWing`, `XYWing`, `Swordfish`).
   - **`ESTREMO`** → archivio curato offline in `src/apps_local/sudoku/SudokuExtremePack.h` (schemi verificati con soluzione unica, apertura istantanea in `<1 ms` senza bloccare la CPU dell'ESP32-S3).
   - **Record:** partite vinte e miglior tempo per ciascuna delle 3 difficoltà + totale risolti.
6. **Schermata di Completamento con Tempo & Percentile:**
   - Alla vittoria (con `FULL_REFRESH`) compaiono **difficoltà**, **tempo finale**, **percentile di posizionamento** (`XX° · TOP YY%` + barra 1-bit) e badge **`★ NUOVO RECORD`** se battuto.
   - Con **≥ 3 partite vinte** sulla stessa difficoltà usa il **percentile personale reale** sullo storico dei tempi salvato su MicroSD (ultimi 100 tempi per difficoltà).
   - Con **< 3 partite vinte** usa una **stima su curva log-normale di riferimento** (`DIFFICILE` mediana ~13 min, `MOLTO DIFFICILE` ~23 min, `ESTREMO` ~40 min), etichettata chiaramente come *Stima curva globale*.
7. **Protezione anti-spoiler in Pausa / Standby:**
   - Standby automatico per inattività: il Modulo Core (`SleepActivity::renderGamePausedSleepScreen`) nasconde la griglia mostrando **`IN PAUSA` / `"Griglia nascosta - Timer fermo"`**.
   - Spegnimento manuale (`POWER`): mostra l'immagine personalizzata globale (`/sleep.bmp`, T-Rex che dorme).
   - Apertura Menu/Record (`≡`): nasconde subito la griglia e ferma `tickClock()`.
8. **Salvataggio istantaneo su MicroSD** a ogni singola mossa, undo, toggle matita e su `onExit()` (sleep/Home/Back).

### Cosa NON fa (Scartato intenzionalmente)
- **Nessun aiuto visivo automatico:** niente evidenziazione di numeri uguali, niente ombreggiatura riga/colonna/box, niente evidenziazione automatica dei conflitti, niente auto-cancellazione delle note a matita nelle celle vicine, niente tasto `HINT` o contatore `LEFT`.
- **Nessun cursore da tasti fisici** sulla griglia.
- **Nessun livello Facile/Medio** nel menu (rimossi su richiesta dell'utente).
- **Nessuno scroll nel Menu:** tutto entra comodamente nei `480×800` fissi sopra la fascia Home (14%).

---

## 2. Layout 480×800 & Design System Toybox (1-Bit)

> Prototipo cliccabile di riferimento: `my_mod/prototypes/sudoku.html`.

### 2.1 Geometria Verticale Schermata di Gioco
| Zona | Posizione Y (su 800 px) | Altezza | Funzione & Note Hardware |
| :--- | :--- | :--- | :--- |
| Micro-barra superiore | `8 – 52 px` | `44 px` | Menu (`≡ DIFF.`) a sinistra; Orologino (`◷` / `MM:SS`) a destra |
| **Griglia Sudoku 9×9** | `58 – 508 px` | `450 × 450 px` | `50 × 50 px` per cella, centrata in X (`15 px` margine laterale) |
| Fascia neutra | `508 – 530 px` | `22 px` | Aria + area deselezione |
| **Tasto Matita** | `530 – 578 px` | `48 px` | Larghezza `450 px`, bordo `kRule` (3 px); nero invertito quando attivo |
| **Tastierino `1–9` + `⌫`** | `590 – 734 px` | `144 px` | 2 righe × 5 tasti (`84 × 68 px`, gap `8 px`), zona pollice |
| Margine inferiore | `734 – 800 px` | `66 px` | Sopra la fascia dello swipe Home sullo Sticky |

### 2.2 Regole Visive 1-Bit (`GfxRenderer::BW` & `Toybox.h`)
- **Spessori tratti:** interne `kHairline` (`1 px`), box 3×3 `kBoxRule` (`5 px` / `3 px`), cornice esterna e selezione `kFrame` (`4 px`).
- **Selezione in passaggio separato:** la doppia cornice della cella selezionata (`4 px` nero + filetto bianco interno) è disegnata dopo le 81 celle e le linee.
- **Indizi fissi vs numeri utente:**
  - *Indizi fissi:* sfondo `LightGray` (dither 25%) — non ridipingono mai → zero ghosting (*Toybox One Rule*).
  - *Numeri utente:* sfondo bianco puro + cifra centrata con `toybox::inkCentred(box, toybox::kDisplayCut)`.
- **Note a matita:** micro-griglia 3×3 fissa con `toybox::kTileCut` su sfondo bianco puro.

---

## 3. Controlli Fisici & Gesture Globali (`docs/buttons.md`)

- **`UP` (`GPIO5` → `Button::Up`):** toggle `MATITA` ON/OFF (duplicato dal pulsante touch a schermo).
- **`DOWN` (`GPIO6` → `Button::Down`):** `Undo` dell'ultima mossa (non altera `solvedFlag` una volta completato o lo riapre se si torna indietro).
- **`CONFIRM / POWER` (`GPIO4`):** click breve (`Button::Confirm`) = **`FULL_REFRESH`** manuale di pulizia schermo; pressione lunga = sleep; risveglio 3s silenzioso anti-tasca gestito dal Core.
- **Gesture Globali:**
  - `Back` (swipe sinistro 120 px): letto in testa a `loop()` prima di ogni `return` anticipato (`host-tests/backgesture/`). Dalla griglia torna al Menu (salvando e fermando il tempo); dal Menu esce allo scaffale.
  - `Home` (swipe dal basso): salva via `onExit()` e torna alla Home.
  - `Centro di Controllo` (swipe dall'alto): sempre accessibile.

---

## 4. Budget di Refresh & Salvataggio su MicroSD

- **Frequent actions** (tap cella, numero, matita, undo, tick 1s dell'orologio quando visibile): `HalDisplay::FAST_REFRESH`.
- **Full Refresh** (`HalDisplay::FULL_REFRESH`): apertura app, cambio schermata Menu/Board/Result, nuova partita, vittoria, ogni `12` `FAST_REFRESH` consecutivi, click manuale `CONFIRM`.
- **Persistenza:** `/.crosspoint/sudoku.sav` (versione 2) salvato con stato partita (difficoltà, `extremeIndex`, 81 indizi, 81 cifre utente, 81 maschere note, tempo `elapsedMs`, `pencilMode`), statistiche `Record` sulle 3 difficoltà e ultimi 100 tempi per difficoltà per il percentile personale reale. Per gli schemi `ESTREMO`, la soluzione è recuperata da `SudokuExtremePack.h` senza dipendere dal solver limitato.
