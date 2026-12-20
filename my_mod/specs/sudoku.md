# Specifica UX & Architettura — Modulo Sudoku (`reTerminal Sticky Mod`)

- **Progetto:** `reterminal-sticky-mod` (fork di CrossPlay `ma-r-s/crossplay`, branch `xteink`)
- **Modulo:** Chat 2 — Sudoku (Pilota UX E-Ink)
- **Stato:** In Iterazione (UX Minimal v2 validata, prototipo in `my_mod/prototypes/sudoku.html`)
- **Target Hardware:** Seeed Studio reTerminal Sticky (`[env:sticky]` in `platformio.ini`, ESP32-S3, 32 MB Flash, 8 MB Octal PSRAM, schermo E-Ink 3,97" **480×800 verticale @ 235 PPI**, 1-bit `GfxRenderer::BW` / 4 grigi, NO frontlight, controller **SSD2677**, touch **GT911**, 3 tasti fisici `GPIO4/5/6`, MicroSD su bus SPI condiviso col display).
- **Riferimenti vincolanti:** `my_mod/README.md` (Costituzione UX), `docs/design-language.md` (Toybox), `docs/buttons.md`, codice base `src/apps_local/sudoku/`.

---

## 1. Perimetro e Filosofia ("Carta e Penna Pura")

### Cosa FA nella v1
1. **Esperienza carta e penna essenziale** su schermo verticale `480×800` usabile comodamente **a una mano** col pollice nella metà inferiore.
2. **Solo 3 elementi sullo schermo di gioco:**
   - Campo di gioco **9×9** pulito.
   - **Un solo tasto** per attivare/disattivare la modalità **Matita** (`✎ MATITA`).
   - Tastierino con i **9 numeri (`1–9`) + tasto cancella (`⌫`)**.
3. **Doppio flusso di inserimento ibrido automatico** (senza dover cambiare impostazioni):
   - **Casella → Numero:** selezioni una casella, poi tocchi un numero (o `⌫`).
   - **Numero → Caselle:** senza nessuna casella selezionata, tocchi un numero (o `⌫`) per bloccarlo e poi tocchi in sequenza tutte le caselle in cui inserirlo.
   - **Matita → Numero → Caselle:** tocchi `✎ MATITA`, poi un numero, e ogni casella toccata dopo riceve quel numero come nota a matita (ritoccandola lo toglie).
   - **Toccare fuori dal campo di gioco** deseleziona immediatamente sia la casella sia il numero attivo.
4. **Salvataggio istantaneo su MicroSD** a ogni singola mossa (*zero-friction pause* da tasca) rispettando il bus SPI condiviso col display.
5. **Riutilizzo del motore logico esistente** in `src/apps_local/sudoku/SudokuCore.*` (generatore/validatore), personalizzando schermate e interazione in `SudokuScreens.cpp` e `SudokuActivity.cpp`.

### Cosa NON fa (Scartato intenzionalmente)
- **Nessun aiuto visivo automatico:** niente evidenziazione di tutti i numeri uguali quando ne tocchi uno, niente ombreggiatura di riga/colonna/riquadro 3×3, niente evidenziazione automatica degli errori/conflitti, niente auto-cancellazione delle note a matita nelle altre celle.
- **Nessuna barra informativa superflua in partita:** niente timer visibile (evita refresh inutili ogni secondo), niente contatori di cifre rimanenti sui tasti, niente badge di sistema o etichette dei tasti fisici disegnate sullo schermo (`docs/buttons.md` §5: *"The affordance is moulded into the case"*).
- **Nessun cursore da tasti fisici** sulla griglia (`docs/design-language.md`: *"Pointing is fingers. Stepping is buttons. There is no cursor."*).

---

## 2. Layout 480×800 & Design System Toybox (1-Bit)

> Prototipo cliccabile di riferimento: `my_mod/prototypes/sudoku.html`.

### 2.1 Geometria Verticale (Ancorata, con Margini Sicuri)
In accordo con `docs/design-language.md` (*"Layouts are anchored, not centred"*, *"Give the content a margin"*) e `docs/buttons.md` §4 (fascia superiore 14% = Centro di Controllo, fascia inferiore 14% = gesto Home sullo Sticky privo di tasto Home fisico):

| Zona | Posizione Y (su 800 px) | Altezza | Funzione & Note Hardware |
| :--- | :--- | :--- | :--- |
| Margine superiore | `0 – 28 px` | `28 px` | Aria dal bordo + area sicura per deselezione toccando fuori |
| **Griglia Sudoku 9×9** | `28 – 478 px` | `450 × 450 px` | `50 × 50 px` per cella, centrata in X (`15 px` di `kMargin` per lato) |
| Fascia neutra | `478 – 526 px` | `48 px` | Spazio di respiro + area comoda per toccare fuori e deselezionare |
| **Tasto Matita** | `526 – 574 px` | `48 px` | Larghezza `450 px`, bordo `kRule` (3 px); sfondo nero invertito quando attivo |
| **Tastierino `1–9` + `⌫`** | `588 – 744 px` | `156 px` | 2 righe × 5 tasti (`84 × 72 px` con gap `8 px`), zona pollice |
| Margine inferiore | `744 – 800 px` | `56 px` | Distanzia l'ultima riga dal bordo inferiore per non interferire con lo swipe Home |

### 2.2 Regole Visive 1-Bit (`GfxRenderer::BW` & `Toybox.h`)
Poiché `GfxRendererTarget::text()` disegna testo solo in 1-bit puro (nero o bianco, nessun testo grigio) con font **Jersey 25** a peso singolo:
- **Spessori tratti Toybox:**
  - Linee interne celle: `kHairline` (`1 px`).
  - Separatori blocchi 3×3: `kRule` (`3 px`).
  - Bordo esterno griglia e cornice cella selezionata: `kFrame` (`4 px`).
- **Passaggio separato per la selezione:** come prescritto da `docs/design-language.md`, la cornice di selezione (`4 px` + filetto bianco interno) viene disegnata in un **passaggio dedicato dopo tutte le 81 celle**, così le celle adiacenti non la sovrascrivono.
- **Distinzione Indizi Fissi vs Numeri Utente (The One Rule):**
  - *Regola Toybox:* *"The black you can afford is inversely proportional to how often it changes."*
  - Gli **indizi fissi** non cambiano mai durante la partita: usano uno sfondo **`LightGray` (dither 25%)** che non accumula mai ghosting, con numero centrato tramite `toybox::inkCentred(cellRect, toybox_30)` (evitando il bug di clamping della line-box da 63 px su celle da 50 px documentato in `docs/design-language.md`).
  - I **numeri inseriti dall'utente** stanno su **sfondo bianco puro**, rendendo immediata la differenza anche con font 1-bit a peso singolo.
- **Note a Matita:** micro-griglia 3×3 fissa all'interno della cella (`1–3` in alto, `4–6` al centro, `7–9` in basso) usando il taglio piccolo (`toybox_10`, ink `13 px`) su sfondo bianco puro.

---

## 3. Macchina a Stati dell'Input (Touch + 3 Tasti Fisici)

### 3.1 Stato Minimo in RAM
- `selectedCell`: `-1` (nessuna) oppure `0..80`.
- `activeNum`: `-1` (nessuno), `1..9` oppure `0` (gomma/cancella).
- `pencilMode`: `bool` (`false` = penna, `true` = matita).

### 3.2 Transizioni Touch
| Azione utente | Condizione | Risultato |
| :--- | :--- | :--- |
| Tocca una casella `i` | `activeNum != -1` | Se `i` non è fissa, applica subito `activeNum` (in penna, matita o cancella). `selectedCell` resta `-1` per continuare su altre caselle. |
| Tocca una casella `i` | `activeNum == -1` | Seleziona `i` (`selectedCell = i`). Se `i` era già selezionata, deseleziona (`selectedCell = -1`). |
| Tocca un numero `n` o `⌫` | `selectedCell != -1` | Scrive/toglie subito `n` (o cancella) nella casella `selectedCell` (in penna o matita). |
| Tocca un numero `n` o `⌫` | `selectedCell == -1` | Attiva/disattiva `activeNum = n` (tasto invertito nero) per applicarlo alle caselle toccate dopo. |
| Tocca `✎ MATITA` | Qualsiasi | Inverte `pencilMode`. Quando diventa `true`, imposta `selectedCell = -1` così toccando subito un numero si entra direttamente in "timbro matita" su più caselle. |
| Tocca fuori dalla griglia | Qualsiasi | Imposta `selectedCell = -1` e `activeNum = -1` (reset pulito della selezione). |

### 3.3 Mappatura dei 3 Tasti Fisici & Gesture Globali (`docs/buttons.md`)
Nel pieno rispetto della regola *"A button may only do something that has no 'where'"* e *"Never only a button"*:
- **`UP` (`GPIO5` → `Button::Up`):** alias fisico del tasto `✎ MATITA` (toggle Penna ↔ Matita senza spostare lo sguardo dalla griglia).
- **`DOWN` (`GPIO6` → `Button::Down`):** **Undo** dell'ultima mossa (stack in RAM + salvato su SD).
- **`CONFIRM / POWER` (`GPIO4` → `InputStyle::DigitalConfirmPowerHold`):**
  - Click breve (`Button::Confirm`): **Full Refresh manuale** di pulizia schermo (in partita) / Conferma (nei menu).
  - Pressione lunga: sleep di sistema.
  - Risveglio da deep sleep: **Regola Ferro 3 secondi continui silenziosi** (gestita a livello Core).
- **Gesture Globali (intoccabili):**
  - **Indietro (`Button::Back`):** swipe sx→dx dal quarto sinistro (`120 px`). **Vincolo critico (`host-tests/backgesture/`):** va letto nel `loop()` *prima* di qualsiasi `return` anticipato in assenza di tap.
  - **Home:** swipe dal 14% inferiore verso l'alto (salva automaticamente prima di uscire).
  - **Centro di Controllo:** swipe dal 14% superiore verso il basso.

---

## 4. Budget di Refresh & Salvataggio Istantaneo (SPI Condiviso)

### 4.1 Budget di Refresh E-Ink (SSD2677)
- **Ogni singola interazione** (selezione cella, inserimento cifra/matita, toggle matita, deselezione): **Partial Refresh** mirato solo alle zone cambiate (*dirty rectangles*: 1–2 celle o il singolo tasto toccato).
- **Full Refresh automatico:**
  - All'apertura di una nuova partita o al completamento della griglia (*"The refresh flash as punctuation"*).
  - Ogni **N = 12 partial refresh** consecutivi (contatore interno azzerato a ogni full refresh, inclusi quelli manuali via `CONFIRM/POWER` o Centro di Controllo).

### 4.2 Salvataggio Istantaneo su MicroSD (Bus SPI Condiviso)
Su reTerminal Sticky il display E-Ink e la MicroSD condividono lo stesso bus SPI:
1. Alla mossa dell'utente si aggiorna **prima il display** via partial refresh (feedback visivo immediato sotto il pollice).
2. **Subito dopo il rilascio del bus SPI** (~5–10 ms), si salva lo stato compatto in binario su MicroSD (`/sudoku/current.sav.tmp` → `rename` atomico in `/sudoku/current.sav`, dimensione ~220 byte: seed/difficoltà, 81 celle utente, 81 bitmask `uint16_t` per le note a matita, ultimi 32 step di undo).
3. In questo modo il dispositivo può essere messo in tasca o spento in qualsiasi momento senza mai perdere una mossa né corrompere il file.

---

## 5. Piano di Traduzione in C++ (CrossPlay `src/apps_local/sudoku/`)

Quando si passerà al codice:
1. Mantenere `SudokuCore.h/.cpp` per la generazione/validazione dei puzzle offline.
2. Aggiornare `SudokuScreens.cpp` usando `Toybox.h` (`kHairline`, `kRule`, `kFrame`, `kMargin`, `toybox::inkCentred`, `LightGray` dither solo sugli indizi fissi) e rimuovendo aiuti/evidenziazioni/chrome superfluo.
3. Aggiornare `SudokuActivity.cpp` con la macchina a stati ibrida (`selectedCell` / `activeNum` / `pencilMode`), la lettura `Button::Back` in testa al `loop()`, la mappatura `Up`/`Down`/`Confirm` e il salvataggio atomico post-refresh su MicroSD.
4. Verificare con `host-tests/backgesture/` e nel simulatore desktop/browser di CrossPlay prima del flash USB-C (`[env:sticky]`).
