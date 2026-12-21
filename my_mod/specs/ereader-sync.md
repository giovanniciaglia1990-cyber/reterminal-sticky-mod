# Specifica UX & Architettura — Modulo E-Reader & Sync (`reTerminal Sticky Mod`)

- **Progetto:** `reterminal-sticky-mod` (fork di CrossPlay `ma-r-s/crossplay`, branch `xteink`)
- **Modulo:** Chat 1 — E-Reader & Sync
- **Stato:** Implementata su `xteink` (UX validata su prototipo `my_mod/prototypes/ereader-ux.html`)
- **Target Hardware:** Seeed Studio reTerminal Sticky (`[env:sticky]` in `platformio.ini`, ESP32-S3, 32 MB Flash, 8 MB Octal PSRAM, schermo E-Ink 3,97" **800×480 @ 235 PPI** 4 grigi, NO frontlight, controller **SSD1677/SSD2677**, touch **GT911**, IMU **LSM6DS3TR-C**, batteria 750 mAh, Wi-Fi 2.4 GHz).
- **Riferimenti:** `my_mod/README.md` (Costituzione UX), `USER_GUIDE.md`.

---

## 1. Perimetro e Obiettivi

### Cosa FA nella v1
1. **Lettura tascabile in orizzontale (800×480 px)** su 3,97" ad alta densità (235 PPI), con massima area dedicata al testo (~94% dello schermo) e controlli a una mano.
2. **Sincronizzazione automatica e bidirezionale** della posizione di lettura (e delle evidenziazioni) tramite **CrossPoint Sync** (`https://sync.crosspointreader.com`, gratuito, 100% compatibile KOSync, `Server Type: CrossPoint`, `Smart Sync: ON`, `Sync Clippings: ON`) verso **Tolino (KOReader)** e consultazione su **Galaxy S23+ / Tab S11 Ultra**.
3. **Auto-Sync on Sleep** con **timeout Wi-Fi breve (4–5 s)** verso l'ultimo SSID 2.4 GHz noto (abort silenzioso fuori casa senza bloccare lo sleep).
4. **Selezione testo stile Android** con pressione prolungata sulla parola, 2 pin a scatto parola-per-parola, barra azioni persistente (più alta e comoda per il pollice) con **`✎ Sottolinea` / `✕ Rimuovi`**, **`📖 Dizionario IT`** (offline StarDict), **`⇄ Traduci EN→IT`** (offline StarDict per parola singola) e **`✦ Invia a Gemini`** (coda offline `/gemini_queue.jsonl` pronta per Fase 2).
5. **Doppio Sleep Screen differenziato**: spegnimento manuale (`POWER/OK`) → **Immagine personalizzata**; standby automatico per inattività → **Copertina del libro**.
6. **Ribaltamento rapido 180° (Mano DX ↔ Mano SX)** tramite IMU `LSM6DS3TR-C` con inversione automatica dei tasti laterali `UP/DOWN` e toggle di blocco rotazione nel Centro di Controllo.

### Cosa NON fa (Scartato intenzionalmente)
- Nessun server domestico 24/7 (niente NAS/Docker).
- Nessuna dimensione font per-libro: si usa il **font globale** nativo di CrossPlay (zero patch di cache extra, massima compatibilità upstream).
- Nessun salto capitoli su pressione lunga dei tasti laterali (`Page turn long press = Off`).
- Nessuno spostamento automatico dei libri finiti (`Move Finished Books to Read Folder = OFF`): l'utente gestisce manualmente in elenco i libri *Letti* e *Da leggere*.
- Nessun supporto PDF/fumetti né Auto Page Turn.
- Invio EPUB da smartphone rimandato a dopo l'arrivo del Tolino (per verificare prima la Regola del File Gemello con Calibre).

---

## 2. Specifiche UX Bloccate (800×480 Orizzontale)

> Prototipo cliccabile di riferimento: `my_mod/prototypes/ereader-ux.html`.

### 2.1 Layout di Lettura & Barra di Stato
- **Orientamento:** `Landscape CW` / `Landscape CCW` (800×480 px) **solo in Reading Mode**; Launcher, Menu di sistema e App/Giochi restano in `Portrait` (480×800).
- **Nessuna barra titolo/capitolo superiore** (`STATUS_BAR_TITLE::HIDE_TITLE`): il testo riempie quasi tutto lo schermo fino al margine superiore (~12–14 px).
- **Font:** globale (`Settings → Reader → Reader Font Family / Size`), consigliati Bookerly/Literata o Atkinson Hyperlegible su MicroSD (`/fonts/`), `Text Anti-Aliasing = ON`, `Full Refresh` ogni 10–15 pagine.
- **Barra inferiore ultra-sottile (~26 px su 480 px = 5,4%)**:
  1. Linea di progresso sottile (3 px) riferita all'**INTERO LIBRO** (non al singolo capitolo), con tacche leggere dei capitoli.
  2. Riga compatta con:
     - **Percentuale e pagine dell'intero libro** (es. `34.2%  164 / 480`).
     - **Micro-indicatore stato Sync** (`✓ Sync` se aggiornato, `• In attesa` se ci sono pagine nuove non ancora sincronizzate).
     - **Badge `🔒 BLOCCATO`** (visibile solo quando `Reader Touch Lock` è attivo).
     - **Icona batteria + percentuale numerica sempre visibile** (`Hide Battery % = Never`).

### 2.2 Controlli Fisici & Zone Touch (Coerenti con la Costituzione)
- **`POWER / OK` (`GPIO4`)**:
  - **Click breve in lettura:** apre / chiude il **Menu Lettore** (Font globale, stato manuale *Letto / Da leggere*, libreria, Sync manuale 1-tap, spegnimento).
  - **Pressione prolungata da acceso:** esegue **Auto-Sync on Sleep** (max 4–5 s) e va in Deep Sleep mostrando l'**Immagine Personalizzata**.
  - **Pressione prolungata 3s silenziosa da Deep Sleep:** Wake Guard anti-tasca (nessun bip buzzer, risveglio da touch disattivato).
- **`UP` (`GPIO5`) / `DOWN` (`GPIO6`)**:
  - Cambio pagina sempre attivo (anche con `Reader Touch Lock` attivo).
  - `Orient Side Buttons = ON`: si invertono automaticamente al ribaltamento 180°.
- **Zone Touch in Lettura**:
  - **Fascia Sinistra (25%) / Destra (25%):** Pagina precedente / successiva (ignorate se `Reader Touch Lock` è attivo).
  - **Zona Centrale (50%):** **Tap centrale = Toggle `Reader Touch Lock`** (blocca/sblocca i tap laterali di cambio pagina).
  - **Gesture Globali intatte:** swipe SX→DX = Indietro, swipe basso→alto = Home, swipe alto→basso = Centro di Controllo (sempre accessibile anche a touch bloccato).

### 2.3 Selezione Testo stile Android & Barra Azioni Persistente
- **Attivazione:** pressione prolungata su una parola (solo a touch sbloccato).
- **Ri-selezione su parola già sottolineata:** seleziona **solo quella singola parola** (non l'intera frase), così l'utente può rimuovere facilmente anche una sola parola presa per errore o spostare i pin.
- **Pin di selezione (Word-Snapping):** 2 maniglie/pin SX e DX che scattano **parola per parola** con *partial refresh* rapido; la barra di selezione ha **altezza maggiorata** con pulsanti comodi per il pollice (`Pin SX: ◀ -1 / +1 ▶`, `Pin DX: ◀ -1 / +1 ▶`, `✕ Chiudi`).
- **4 Azioni nella barra inferiore (NON chiudono il menu dopo il click!):**
  1. **`✎ Sottolinea` ↔ `✕ Rimuovi`** (toggle dinamico): se tutta la selezione corrente è già sottolineata mostra **`✕ Rimuovi`** in stile invertito (toglie la sottolineatura solo dalle parole selezionate); altrimenti mostra **`✎ Sottolinea`** (salva in `My Clippings.txt` + `ClippingStore` + sync verso CrossPoint Sync). Dopo il click il menu resta aperto per poter concatenare altre azioni o correggere subito i pin.
  2. **`📖 Dizionario IT`**: interroga offline il dizionario StarDict Italiano→Italiano in `/dictionaries/` su MicroSD e mostra un popup compatto sopra la barra.
  3. **`⇄ Traduci EN→IT`**: per una **parola singola** interroga offline il dizionario bilingue StarDict Inglese→Italiano in `/dictionaries/`; per una **frase intera** suggerisce l'invio a Gemini (Fase 2).
  4. **`✦ Invia a Gemini`**: salva il passaggio selezionato (con titolo libro, capitolo, pagina e timestamp) in `/gemini_queue.jsonl` sulla MicroSD con feedback breve `✦ Salvato per Gemini`, lasciando aperta la barra.

### 2.4 Doppio Sleep Screen & Ribaltamento 180° (IMU)
- **Sleep Manuale (tasto `POWER/OK`)** → **Immagine Personalizzata** (`SLEEP_SCREEN_MODE::CUSTOM` da MicroSD).
- **Standby Automatico per Inattività (timeout)** → **Copertina del libro corrente** (`SLEEP_SCREEN_MODE::COVER`, `Fit`/`Crop`, 4 grigi).
- **Ribaltamento 180° (Mano DX ↔ Mano SX):** lettura accelerometro **LSM6DS3TR-C** con isteresi anti-sfarfallio; ruota il display di 180° in orizzontale (`Landscape CW` ↔ `Landscape CCW`) e inverte i tasti `UP/DOWN`. Toggle **`IMU Auto / IMU Blocc.`** nel Centro di Controllo per bloccare la rotazione quando si legge sdraiati.

---

## 3. Mappa dei File Reali in CrossPlay (`reterminal-sticky-mod`)

Analisi verificata direttamente sul codice sorgente del branch `xteink`:

| Requisito | File Reali nel Repository | Stato Attuale & Modifica Richiesta |
| :--- | :--- | :--- |
| **Build target Sticky & SSD2677** | `platformio.ini` (`[env:sticky]`, `[sticky_common]`) | Già presente con PSRAM abilitata e auto-detect SSD1677/SSD2677. |
| **Barra di stato (Intero Libro + Batteria % + Sync + Lucchetto)** | `src/activities/reader/EpubReaderActivity.cpp`, `src/CrossPointSettings.h` | `STATUS_BAR_PROGRESS_BAR`, `HIDE_TITLE` e `Hide Battery %` esistono già; aggiungere micro-indicatore stato sync (`✓` / `•`) e badge `🔒` compatto quando `Reader Touch Lock` è attivo, verificando che barra e `%` usino sempre il totale libro. |
| **Tap Centrale = Blocca Touch + Click GPIO4 = Menu** | `src/activities/reader/EpubReaderActivity.cpp`, `src/activities/reader/ReaderToolbarUi.cpp` | Rimappare il tap centrale in Reading Mode su toggle `Reader Touch Lock`; mantenere click breve `GPIO4` su `EpubReaderMenuActivity` e tap laterali filtrati quando bloccato. |
| **Selezione Android, Barra Persistente, Toggle Rimuovi, 4 Azioni** | `src/activities/reader/ClipSelectionActivity.h/.cpp`, `src/ClippingStore.h/.cpp`, `src/activities/reader/DictionaryDefinitionActivity.cpp` | `ClipSelectionActivity` ha già `WordBox`, `handleRect`, `dragWordAt` e `renderIncremental()`; estendere la barra inferiore (più alta con tasti `±1` parola), renderla **persistente** dopo le azioni, aggiungere toggle `Sottolinea / Rimuovi` su `ClippingStore`, doppio lookup StarDict (`IT→IT` e `EN→IT`) e append JSONL su `/gemini_queue.jsonl` per `Invia a Gemini`. |
| **Doppio Sleep Screen (Manuale Custom vs Timeout Cover)** | `src/activities/boot_sleep/SleepActivity.cpp`, `src/CrossPointSettings.h` | `SleepActivity.cpp` distingue già lo sleep da timeout (`QUICK_RESUME_AFTER_TIMEOUT`); estendere la logica affinché `isTimeout == true` usi `SLEEP_SCREEN_MODE::COVER` mentre lo sleep manuale usi `SLEEP_SCREEN_MODE::CUSTOM`. |
| **Auto-Sync on Sleep (timeout Wi-Fi 4–5s)** | `src/activities/reader/KOReaderSyncActivity.h/.cpp`, `src/activities/boot_sleep/SleepActivity.cpp` | `KOReaderSyncActivity` implementa già CrossPoint Sync + Smart Sync; aggiungere hook opzionale pre-sleep con timeout connessione Wi-Fi rigido a 4–5 s e abort silenzioso se fuori casa. |
| **Ribaltamento 180° via IMU (`LSM6DS3TR-C`)** | `lib/hal/` (nuovo driver leggero I2C `LSM6DS3TR-C`), `src/activities/reader/EpubReaderActivity.cpp`, Centro di Controllo | Attualmente in `CrossPointSettings.h` c'è solo il supporto QMI8658 per X3. Aggiungere lettura asse X/Y dell'IMU `LSM6DS3TR-C` dello Sticky (con isteresi ~1s + toggle blocco nel Centro di Controllo) per switch `Landscape CW` ↔ `Landscape CCW`. |
| **Stato manuale libro (Letto / Da leggere)** | `src/activities/reader/EpubReaderMenuActivity.cpp`, `lib/LibraryIndex/` | Mantenere `Move Finished Books to Read Folder = OFF`; esporre toggle rapido *Letto / Da leggere* nel Menu Lettore senza rimuovere il libro dall'elenco. |

---

## 4. Flusso Sync & Libreria (Tolino + Calibre — Quando arriverà il Tolino)

- **Server:** **CrossPoint Sync** (`https://sync.crosspointreader.com`, gratuito, `Server Type: CrossPoint`, `Smart Sync = ON`, `Sync Clippings = ON`).
- **Tolino (KOReader):** `Progress sync → Custom sync server = https://sync.crosspointreader.com`, `Document matching method = Binary`, `Auto sync = ON`, più plugin **`crosspoint.koplugin`** per sincronizzare anche evidenziazioni e statistiche (visibili su Galaxy S23+ e Tab S11 Ultra).
- **Regola del File Gemello (Calibre su Dell G15):** pulire/incorporare metadati dell'EPUB una sola volta in Calibre (*Polish Books / Rifinisci libri*), poi inviare **lo stesso identico file bit-per-bit** sia al Tolino sia allo Sticky (plugin `crosspoint_reader` via Wi-Fi), mantenendo **EPUB Optimizer SPENTO** sullo Sticky per non alterare l'hash MD5 `Binary`.

---

## 5. Criteri di Verifica (Sviluppo su Antigravity)

1. Testare tutte le modifiche UX (barra intero libro + sync + lucchetto, tap centrale Blocca-Touch, barra selezione persistente con toggle `Sottolinea/Rimuovi` e `Pin ±1`, doppio Sleep Screen) prima nel **simulatore CrossPlay** (`platformio.sim.ini`).
2. Compilare con `pio run -e sticky` verificando zero errori, compatibilità `SSD2677` e rispetto assoluto della Costituzione UX (`GPIO4` Wake Guard 3s silenzioso + gesture globali).
3. Validare su hardware reale: timeout Wi-Fi 4–5 s fuori casa, ribaltamento 180° IMU `LSM6DS3TR-C` con blocco da sdraiato, e lookup offline StarDict `IT→IT` + `EN→IT`.
