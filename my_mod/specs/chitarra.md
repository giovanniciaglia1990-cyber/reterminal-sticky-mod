# Specifica UX & Architettura — Modulo *Il Cantatore* (`reTerminal Sticky Mod`)

- **Progetto:** `reterminal-sticky-mod` (fork di CrossPlay `ma-r-s/crossplay`, branch `xteink`)
- **Modulo:** Tool personale **`IL CANTATORE`** (gestione repertorio chitarra / ukulele)
- **Collocazione nel Launcher:** sotto-menu **`Applicazioni`** (`src/apps_local/Shelf.cpp` / `ShelfScreen.cpp`)
- **Stato:** Definitiva v1 (UX validata su prototipo `my_mod/prototypes/chitarra.html`)
- **Target Hardware:** Seeed Studio reTerminal Sticky (`[env:sticky]` in `platformio.ini`, ESP32-S3, 32 MB Flash, 8 MB Octal PSRAM, MicroSD 32 GB, schermo E-Ink 3,97" **480×800 verticale @ 235 PPI**, 1-bit `GfxRenderer::BW` / 4 grigi, **NO frontlight**, controller **`SSD2677`**, touch `GT911`, 3 tasti fisici `GPIO4/5/6`).
- **Riferimenti vincolanti:** `my_mod/README.md` (Costituzione UX), `my_mod/specs/core-system.md`, `docs/webserver-endpoints.md`, `src/apps_local/ui/ToyboxFonts.h`, `src/apps_local/sudoku/SudokuStickyMod.h`.

---

## 1. Perimetro e Obiettivi

### Cosa FA nella v1
1. **Repertorio personale tascabile** su schermo verticale **`480×800`** (~`52×86 mm` reali), pensato per essere consultato rapidamente con la chitarra (o l'ukulele) in mano.
2. **Solo 3 schermate essenziali:** `HOME` (`IL CANTATORE`), `SONG` (accordi fissi + testo impaginato + colonna schemi), `IMPOSTAZIONI` (impostazioni per singola canzone con anteprime in scala reale).
3. **Sezioni accordi uniche e compatte** (`Strofa`, `Rit`, `Bridge`, ecc.) senza ripetizioni nell'area superiore, con altezza variabile proporzionata alla dimensione font selezionata.
4. **Rientro sporgente (*hanging indent*) di 2 spazi** su ogni riga del testo che va a capo automaticamente per mancanza di spazio, per distinguerla immediatamente da un a capo voluto.
5. **Schemi accordi vettoriali 1-bit** in colonna destra: toggle **`GUI / UKE`** (chitarra 6 corde ↔ ukulele 4 corde), **ciclo fino a 4 diteggiature alternative** al tap sul singolo schema (**senza pallini indicatori**), frecce **`▲ / ▼`** solo quando i diagrammi superano l'altezza disponibile.
6. **Impostazioni persistenti per singola canzone:** dimensione testo (che scala proporzionalmente *anche* l'area accordi superiore e l'interlinea), font (4 scelte), trasposizione in semitoni (`-6 ... +6`), strumento (`GUI/UKE`) e diteggiatura scelta per ciascun accordo.
7. **Notazione anglosassone** (`C, D, E, F, G, A, B`) e **dizionario accordi offline "livello avanzato" (non esperto)** in Flash (`constexpr`), senza accordi di nona, `sus2/sus4`, `aug`, `11`, `13`, `alt`.
8. **Separazione netta tra contenuto e preferenze:** file testo semplici stile ChordPro in `/chitarra/` (sincronizzati da PC, read-only sullo Sticky) + file preferenze locali `/.crosspoint/chitarra_prefs.json` mai sovrascritto dal sync.
9. **Sincronizzazione Wi-Fi locale (Opzione A):** il pulsante `SINCRONIZZA` in `HOME` attiva il web server integrato già presente in CrossPlay (`POST /upload?path=/chitarra&overwrite=1`) per inviare i brani dal PC Windows 11 senza server esterni né costi.
10. **Standby automatico specifico di 10 minuti** (override locale del timeout globale da 5 min), con schermata **`IN PAUSA`** che mostra titolo e artista della canzone aperta.

### Cosa NON fa (Scartato intenzionalmente nella v1)
- Nessun pallino/contatore sotto i diagrammi degli accordi (scelta esplicita dell'utente).
- Nessuna ripetizione delle sezioni (`Strofa 1`, `Strofa 2`, `Rit`, `Rit`...): solo le sezioni uniche.
- Nessun accordo livello *esperto* (`add9`, `9`, `sus2`, `sus4`, `7sus4`, `aug`, `11`, `13`, `alt`).
- Nessun toggle notazione latina (`Do Re Mi`): sola notazione anglosassone (`C D E`).
- Nessuna modifica al testo della canzone dallo Sticky (l'editing avviene comodamente su PC).
- Nessuna sincronizzazione cloud automatica nella v1 (Opzione B — pull 1-tap da GitHub/Gist — rimandata a eventuale v2).
- Nessun metronomo, accordatore o scorrimento automatico del testo.
- Nessun orientamento orizzontale (`800×480`): il modulo lavora esclusivamente in verticale `480×800`.

---

## 2. Vincoli di Sistema, Tasti Fisici & Gesture Globali

| Controllo / Evento | Comportamento in *Il Cantatore* |
| :--- | :--- |
| **`UP` (`GPIO5` → `Button::Up`)** | In `SONG`: **pagina precedente** del testo. In `HOME`: pagina elenco precedente. |
| **`DOWN` (`GPIO6` → `Button::Down`)** | In `SONG`: **pagina successiva** del testo. In `HOME`: pagina elenco successiva. |
| **`POWER / OK` (`GPIO4`) click breve** | **`FULL_REFRESH` manuale** per pulire l'eventuale ghosting e-ink (coerente con `Sudoku`). |
| **`POWER / OK` (`GPIO4`) pressione lunga** | Spegnimento manuale con **Immagine Personalizzata globale** (`/sleep.bmp`). |
| **Wake Guard (`GPIO4`) da Deep Sleep** | **3 secondi consecutivi, completamente silenzioso** (buzzer spento, risveglio touch disattivato). |
| **Swipe Indietro (SX→DX, `0–120 px`)** | `IMPOSTAZIONI` → `SONG` → `HOME` (`IL CANTATORE`) → sotto-menu `Applicazioni`. Letto in testa a `loop()`. |
| **Swipe Home (dal bordo inferiore ↑)** | Salva le preferenze e torna alla Home di sistema. *(Tutti i tasti inferiori mantengono un margine sicuro di ~`56–60 px` dal bordo basso).* |
| **Swipe Centro di Controllo (bordo sup. ↓)** | Sempre accessibile da ogni schermata (`Notte`, `Pulisci`, `Wi-Fi / Sync`, `IMU`, `Spegni`). |
| **Standby Automatico (timeout specifico)** | **`10 minuti`** di inattività (override locale del default globale di `5 min` di `core-system.md`). Mostra schermata pulita **`IN PAUSA`** con **Titolo** e **Artista** del brano aperto (se da `HOME`, schermata `STANDBY` minimale). Al risveglio `POWER` 3s riapre la stessa identica pagina. |

---

## 3. Specifiche UX delle 3 Schermate (`480×800` Verticale)

> Prototipo cliccabile di riferimento: `my_mod/prototypes/chitarra.html`.

### 3.1 Schermata 1 — `HOME` (`IL CANTATORE`)
- **Header scuro superiore (`0 – 76 px`, sfondo nero, testo bianco):**
  - Sinistra: titolo **`IL CANTATORE`** in grassetto.
  - Destra: **icona chitarra** bianca su riquadro scuro — **solo in Home e puramente decorativa** (nessuna azione al tap).
- **Elenco repertorio (`84 – 668 px`):**
  - Raggruppato per **Artista** (in **grassetto** e leggermente più grande rispetto ai titoli dei brani, es. `+2–3 px`).
  - Sotto ogni artista compaiono i **titoli** dei suoi brani (righe ampie, target touch comodo ≥ `44–48 px`).
  - **Paginazione** automatica se i brani superano lo spazio disponibile: quando serve, compare una micro-riga `◄  1 / 2  ►` (navigabile anche con `UP` / `DOWN`).
  - Un tap sul titolo apre direttamente la schermata `SONG` del brano con le sue impostazioni salvate.
- **Footer Sincronizzazione (`680 – 736 px`):**
  - Pulsante centrato con bordo netto 1-bit: **icona rotella/sync (`↻`) + `SINCRONIZZA`**.
  - Lasciati **`64 px` liberi in basso** (`736 – 800 px`) per la gesture globale **Home** senza tocchi accidentali.
- **Stato overlay `SINCRONIZZA` (Opzione A):**
  - Al tap avvia la modalità **Wi-Fi Transfer** già integrata in CrossPlay (`http://crosspoint.local` / IP locale), mostrando:
    - Stato connessione Wi-Fi / SSID
    - Indirizzo e cartella destinazione (`/chitarra/`)
    - Numero brani caricati sulla MicroSD
    - Pulsante **`CHIUDI`** (alla chiusura ricarica l'elenco brani preservando `chitarra_prefs.json`).

### 3.2 Schermata 2 — `SONG` (Vista Esecuzione)
Layout fisso a **2 colonne** con divisore verticale netto:

| Colonna | Larghezza | Contenuto & Regole UX |
| :--- | :--- | :--- |
| **Sinistra (Contenuto)** | **`372 px`** (`x: 0..372`, padding interno `12 px` → area utile **`348 px`**) | Divisa verticalmente in:<br>1. **Area Accordi (in alto, altezza variabile):** `TITOLO DELLA CANZONE` + **sezioni uniche senza ripetizioni** (di norma titolo + `3–4` righe, es. `Strofa: Em - G - D - A`, `Rit: C - G - D - Em`, `Bridge: Am - Em - B7`). **Interlinea stretta** (`~1.12–1.18×`). La dimensione del font e l'interlinea **scalano proporzionalmente** al valore `Dimensione testo` scelto in `IMPOSTAZIONI`. Tetto di sicurezza massimo `44%` dell'altezza utile (`~320 px`) per garantire sempre spazio leggibile al testo sotto.<br>2. **Separatore tratteggiato** (`1–2 px`).<br>3. **Area `TESTO` (in basso, altezza residua fino a `y: 744 px`):** solo il testo della canzone. **Cambiare pagina aggiorna esclusivamente questa zona** (titolo, sequenza accordi e colonna schemi restano fermi!).<br>• **Tap nella zona centrale/destra del testo** (`x ≥ 120 px`, rispettando il quarto sinistro `0–120 px` riservato allo swipe globale Indietro) → **pagina successiva**.<br>• **Tasti fisici:** `UP` = pagina precedente, `DOWN` = pagina successiva.<br>• **Rientro sporgente (*hanging indent*):** quando un verso è troppo lungo e va a capo automaticamente, ogni riga di continuazione inizia **rientrata di 2 spazi** (es. `2 × larghezza spazio` del font attivo) così non si confonde mai con un nuovo verso voluto.<br>• **Indicatore pagina discreto** (es. `1/3`) nell'angolo inferiore destro dell'area testo, sopra il margine di sicurezza `56 px` dal bordo basso. |
| **Destra (Schemi)** | **`108 px`** (`x: 372..480`, bordo sinistro `2 px`) | Tre zone verticali:<br>1. **Alto (`y: 6..52 px`):** pulsante **`GUI` / `UKE`** (mostra lo strumento attivo e al tap alterna tra **chitarra 6 corde** e **ukulele 4 corde**; salvato per singola canzone).<br>2. **Centro (`y: 58..678 px`):** colonna verticale **`SCHEMI DEGLI ACCORDI`** (fino a **4–5 diagrammi** visibili contemporaneamente, ~`112–120 px` ciascuno con nome accordo + diagramma vettoriale 1-bit nitido).<br>• **Tap sul singolo schema:** passa alla diteggiatura alternativa successiva (ciclo **max 4 varianti** `1→2→3→4→1`, salvato per singola canzone). **Nessun pallino o numero sotto il diagramma.**<br>• **Frecce `▲` / `▼`:** compaiono **solo** quando la canzone contiene più accordi di quanti entrino nella colonna (es. `> 5` accordi unici), permettendo di scorrere il gruppo di schemi.<br>3. **Basso (`y: 686..740 px`):** pulsante **rotellina `⚙`** che apre `IMPOSTAZIONI` per la canzone corrente (sopra la fascia di sicurezza `60 px` dello swipe Home). |

### 3.3 Schermata 3 — `IMPOSTAZIONI SONG`
Schermata pulita 1-bit con tutte le impostazioni **legate alla sola canzone aperta**:

1. **Header:** titolo **`IMPOSTAZIONI`** (sottotitolo discreto con titolo canzone).
2. **`Dimensione testo`:** controlli **`[ — ]`**  **`11`**  **`[ + ]`** (range `9 – 18`, step `1`).
   - Aggiorna **in tempo reale** sia la `Preview testo` sia la `Preview sequenza accordi` (con interlinea proporzionata alla dimensione del font).
3. **`Font`:** 4 pulsanti riquadrati affiancati (`Serif`, `Sans`, `Thin`, `Sempl.`).
   - Quello attivo è **evidenziato/evidenziato a tratteggio 1-bit (o inversione netta)** in stile e-ink.
4. **Riquadro `Preview testo`:**
   - **Larghezza utile esatta = `348 px`** (identica alla colonna testo reale su `480 px`), così l'utente vede esattamente dove va a capo la riga e come rende il **rientro di 2 spazi**.
5. **`Tonalità` (Semitoni):** controlli **`[ — ]`**  **`0`**  **`[ + ]`** (range `-6 ... +6` semitoni rispetto alla tonalità originale).
   - Tap sul numero **`0`** riporta istantaneamente la tonalità all'originale (`0`).
   - Micro-etichetta di supporto accanto: es. `Orig: Em → F#m` (e `Capo 2` se definito nel file canzone).
6. **Riquadro `Preview sequenza accordi`:**
   - Mostra le sezioni uniche della canzone corrente **trasposte live** e disegnate con il font, la dimensione e l'interlinea proporzionata attuali.
7. **Pulsante di chiusura `✓ FATTO`:** posizionato nella fascia bassa sopra il margine di sicurezza `60 px` dello swipe Home (salva le modifiche e torna a `SONG`; anche lo swipe globale SX→DX applica e ritorna).

---

## 4. Font Disponibili & Verifica Accenti Italiani

Mappatura proposta sui 4 font già presenti nel firmware (ispirata al picker di Sudoku in `src/apps_local/sudoku/SudokuStickyMod.h` e `src/apps_local/ui/ToyboxFonts.h`):

| Slot UI | Etichetta | Sorgente Firmware Reale | Nota Tecnica per l'Agente C++ |
| :--- | :--- | :--- | :--- |
| `0` | **`Serif`** | `Reading Serif` (`kReadingFontId` / `kReadingBoldFontId`) | Leggibile, caldo, da canzoniere classico. |
| `1` | **`Sans`** | `Noto Sans` (`NOTOSANS_12/14/16/18_FONT_ID`) | Pulito e rotondo, ottimo anche a corpi piccoli. |
| `2` | **`Thin`** | `Instrument Serif` (`kSerifTitleFontId` / `kSerifTileFontId`) | Tratto fine/condensato che fa stare più caratteri in `348 px`. |
| `3` | **`Sempl.`** | `Toybox UI` / `Noto Sans` compatto (o font geometrico completo) | **Attenzione:** `DigitFont::Minimal` in Sudoku disegna solo cifre `1–9` vettoriali. Per i testi italiani serve un font con tutti gli accenti (`à è é ì ò ù`): verificare la copertura con `readingCutsCarry()`. |

---

## 5. Dizionario Accordi Offline (`constexpr` in Flash)

- **Notazione:** esclusivamente **anglosassone** (`C, C#, D, Eb, E, F, F#, G, Ab, A, Bb, B`).
- **Tipologie incluse (livello "Avanzato", NO "Esperto"):**
  - `maj` (es. `C`)
  - `m` (es. `Cm`)
  - `7` (es. `C7`)
  - `maj7` (es. `Cmaj7`)
  - `m7` (es. `Cm7`)
  - `dim` (es. `Cdim`)
  - `m7b5` (es. `Cm7b5`)
  - `6` (es. `C6`)
  - `m6` (es. `Cm6`)
  - `5` (es. `C5`)
- **Escluse intenzionalmente:** `add9`, `9`, `maj9`, `m9`, `sus2`, `sus4`, `7sus4`, `aug`, `11`, `13`, `alt`.
- **Slash chord (es. `G/B`, `C/G`):** se presenti in un brano, vengono trasposti entrambi i nomi (`G/B → A/C#`), mentre il diagramma mostra la forma base dell'accordo principale (`G` / `A`) con l'etichetta `/B` (senza appesantire il dizionario).
- **Strumenti & Alternative:**
  - **Chitarra (`GUI`):** 6 corde (`E A D G B e`), fino a **4 diteggiature** per accordo.
  - **Ukulele (`UKE`):** 4 corde (`G C E A`), fino a **4 diteggiature** per accordo.
- **Impatto Memoria (Flash, 0 RAM fissa):**
  - Ogni voicing occupa `~8 byte` (`baseFret` 1 byte, `frets[6]` 6 byte con `-1 = x / 0 = o`, `barre` 1 byte compresso).
  - `12 radici × 10 qualità × 4 voicing = 480 voci` per strumento → **~7,6 KB totali** in Flash (`static constexpr`) tra chitarra e ukulele, disegnati vettorialmente a 1-bit nitidi sul display `SSD2677`.

---

## 6. Formato Dati & Separazione Contenuto / Preferenze

### 6.1 File Canzone (sincronizzato da PC, Read-Only sullo Sticky)
Percorso su MicroSD: **`/chitarra/<artista>_<titolo>.cho`** (UTF-8, semplice, leggibile da umani e facile da far generare/formattare a Gemini o Antigravity).

```text
{artist: Francesco Guccini}
{title: L'Avvelenata}
{key: Am}
{capo: 0}

{section: Intro}
Am - E7 - Am - G - F - E7

{section: Strofa}
Am - G - F - E7
Am - Dm - E7 - Am

{section: Rit}
C - G - Dm - Am
F - C - E7 - Am

{lyrics}
Qui vanno i versi del brano, una riga per verso.
Una riga particolarmente lunga va a capo automaticamente con rientro di due spazi per restare leggibile.

Riga vuota separa visivamente due strofe.
```

*(Opzionale: override di una diteggiatura rara tramite `{define: Nome fretted}` se mai servisse in futuro).*

### 6.2 Preferenze Locali per Singola Canzone (mai sovrascritte dal Sync!)
Percorso su MicroSD: **`/.crosspoint/chitarra_prefs.json`**

```json
{
  "version": 1,
  "songs": {
    "guccini_lavvelenata": {
      "font": 0,
      "size": 12,
      "transpose": 0,
      "instrument": "GUI",
      "voicings": {
        "Am": 0,
        "E7": 1,
        "F": 2
      }
    }
  }
}
```

- **Vantaggio:** correggendo una parola o una sezione sul PC e ri-sincronizzando il file `.cho`, **non si perdono mai** dimensione font, carattere, tonalità trasposta, strumento (`GUI/UKE`) o diteggiature scelte sullo Sticky.

---

## 7. Flusso di Sincronizzazione (Opzione A — v1)

1. L'utente prepara/modifica i file `.cho` sul **Dell G15 (Windows 11)** dentro una cartella dedicata.
2. Sullo Sticky apre `IL CANTATORE` e preme **`↻ SINCRONIZZA`** in `HOME`.
3. L'app avvia il server Wi-Fi integrato già presente in CrossPlay (`docs/webserver-endpoints.md`) esponendo **`POST /upload?path=/chitarra&overwrite=1`** su `http://crosspoint.local` (o IP locale mostrato a schermo).
4. Dal PC (via browser o script batch/Python gestito dall'agente) si caricano i file `.cho` aggiornati nella cartella `/chitarra/`.
5. Al tap su **`CHIUDI`**, il server si spegne, il Wi-Fi torna `Offline` (risparmio batteria) e la lista brani viene ricaricata immediatamente.

*(Estensione futura Opzione B — v2: pull automatico 1-tap via HTTPS da repo GitHub privata/Gist senza dover aprire il browser dal PC).*

---

## 8. Budget di Refresh & Mappa File Reali per l'Implementazione C++

### Refresh E-Ink (`SSD2677`)
- **Cambio pagina testo (`TESTO`):** `FAST_REFRESH` limitato al solo rettangolo dell'area testo (titolo, accordi e schemi restano immobili).
- **Cambio diteggiatura accordo / toggle `GUI/UKE` / paginazione schemi `▲▼`:** `FAST_REFRESH` sulla sola colonna destra.
- **Cambio schermata (`HOME ↔ SONG ↔ IMPOSTAZIONI`), conferma `✓ FATTO` e click breve `POWER`:** `FULL_REFRESH` (rimuove ghosting).
- **Soglia automatica anti-ghosting:** `FULL_REFRESH` dopo `12` `FAST_REFRESH` consecutivi.

### Mappa File Reali nel Repository (`src/`)
| Componente | File Reali in `reterminal-sticky-mod` | Azione Prevista (Agente Locale) |
| :--- | :--- | :--- |
| **Nuovo modulo app** | `src/apps_local/chitarra/` (`ChitarraActivity.h/.cpp`, `ChitarraCore.h`, `ChordDict.h`, `ChitarraParser.h`, `ChitarraPrefs.h`) | Nuova Activity registrata sotto il sotto-menu **`Applicazioni`**. Logica pura (`ChitarraCore`, trasposizione, dizionario accordi `constexpr`, parser `.cho`, wrapping con hanging indent 2 spazi) separata da UI per test host. |
| **Registrazione nel menu `Applicazioni`** | `src/apps_local/Shelf.cpp`, `src/apps_local/ShelfScreen.cpp` | Aggiungere **`IL CANTATORE`** visibile solo in `Applicazioni` (con `ShelfHidden` invariato per le app upstream non usate). |
| **Standby 10 min per-app** | `src/activities/boot_sleep/SleepActivity.cpp`, `src/CrossPointSettings.h` (o hook Activity attiva) | Consentire all'Activity attiva di esporre un override del timeout auto-sleep (`10 * 60 * 1000 ms` per *Il Cantatore*) e una schermata **`IN PAUSA`** dedicata con titolo + artista (spegnimento manuale resta sempre `/sleep.bmp`). |
| **4 font con accenti** | `src/apps_local/ui/ToyboxFonts.h/.cpp`, `src/fontIds.h` | Riutilizzare i font già in Flash; verificare copertura UTF-8 accenti italiani (`à è é ì ò ù`) con `readingCutsCarry()` prima di assegnare lo slot `Thin` e `Sempl.`. |
| **Sync Wi-Fi (Opzione A)** | Riutilizzo webserver esistente (`docs/webserver-endpoints.md`, `POST /upload?path=/chitarra&overwrite=1`) | Aggiungere schermo di attivazione/chiusura rapida Wi-Fi Transfer dal bottone `SINCRONIZZA` in `HOME` (assicurandosi che `/chitarra/` sia creata se mancante). |

---

## 9. Criteri di Verifica

1. **Prototipo HTML (`my_mod/prototypes/chitarra.html`):**
   - Verificare a occhio su `480×800` la leggibilità reale con font `9–18`, la resa del **rientro sporgente di 2 spazi**, l'assenza di pallini sotto i diagrammi e la comoda distanza dalla fascia Home in basso.
   - Verificare che `Dimensione testo` scali **sia** l'area accordi superiore (interlinea stretta ma proporzionata) **sia** il testo inferiore ricalcolando correttamente le pagine.
   - Verificare **toggle `GUI/UKE`**, **ciclo 4 diteggiature** per accordo, **frecce `▲ / ▼`** sui brani con molti accordi, **trasposizione `-6..+6`**, reset `0`, e persistenza indipendente per brano.
   - Verificare i tasti esterni simulati (`UP/DOWN`, `POWER breve`, `POWER lungo`, `Standby 10 min`, `Swipe Indietro`).
2. **Implementazione C++ (futura fase PC locale, `pio run -e sticky`):**
   - Unit test host su PC per parser `.cho`, trasposizione enarmonica (`C#`/`Db`), filtro accordi livello avanzato e line-wrapping con hanging indent 2 spazi.
   - Test su hardware reale: controller `SSD2677` senza frontlight, `FAST_REFRESH` pulito sulla sola area `TESTO`, **Wake Guard `GPIO4` 3s silenzioso**, **Standby 10 min** con schermata `IN PAUSA` + ripresa pagina esatta, upload Wi-Fi su `/chitarra/` senza sovrascrivere `chitarra_prefs.json`.
