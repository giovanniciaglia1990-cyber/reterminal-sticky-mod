# Specifica UX & Architettura — Modulo Core & Funzionalità Generali (`reTerminal Sticky Mod`)

- **Progetto:** `reterminal-sticky-mod` (fork di CrossPlay `ma-r-s/crossplay`, branch `xteink`)
- **Modulo:** Chat 0 — Core, Launcher, Centro di Controllo, Standby & Wake Guard
- **Stato:** Definitiva (UX validata su prototipo `my_mod/prototypes/core-system.html`)
- **Target Hardware:** Seeed Studio reTerminal Sticky (`[env:sticky]` in `platformio.ini`, ESP32-S3, 32 MB Flash, 8 MB Octal PSRAM, MicroSD 32 GB, schermo E-Ink 3,97" **480×800 verticale @ 235 PPI** 4 grigi / 1-bit `GfxRenderer::BW`, NO frontlight, controller **SSD1677/SSD2677**, touch **GT911**, IMU **LSM6DS3TR-C**, RTC **PCF8563**, batteria 750 mAh, Wi-Fi 2.4 GHz, buzzer PWM).
- **Riferimenti:** `my_mod/README.md` (Costituzione UX), `my_mod/specs/ereader-sync.md`, `my_mod/specs/sudoku.md`, `docs/design-language.md`, `docs/buttons.md`.

---

## 1. Perimetro e Principi di Sistema

Questo modulo definisce il "guscio" operativo che governa l'intero reTerminal Sticky: accensione anti-tasca, Pagina Principale (Home), sotto-menu (`Giochi` / `Applicazioni`), Centro di Controllo globale e gestione differenziata di **Standby automatico** vs **Spegnimento manuale**.

### Decisioni Vincolanti (Valide su Tutto il Dispositivo)
1. **Wake Guard Anti-Tasca (Regola Ferro):**
   - Risveglio dal *deep sleep* **esclusivamente** tramite pressione continua del tasto **`POWER / OK` (`GPIO4`) per 3 secondi consecutivi**.
   - **Completamente silenzioso** (buzzer disattivato durante il risveglio e lo spegnimento).
   - **Risveglio da touchscreen (`GPIO21`) disattivato** per evitare accensioni involontarie in tasca.
   - Se `GPIO4` viene premuto per meno di 3 secondi, l'ESP32-S3 torna immediatamente in deep sleep senza accendere né aggiornare il pannello E-Ink.
2. **Gesture Globali Intoccabili (CrossPlay):**
   - **Indietro:** swipe SX→DX dal quarto sinistro (`0–120 px`).
   - **Home:** swipe dal bordo inferiore verso l'alto (da qualsiasi app/gioco).
   - **Centro di Controllo:** swipe dal bordo superiore verso il basso (accessibile da qualsiasi schermata, incluso a touch di lettura bloccato).
3. **Coerenza del Tasto `POWER / OK` (`GPIO4`) da Acceso:**
   - **Pressione lunga:** Spegnimento manuale (esegue Auto-Sync Wi-Fi 4–5 s se si proviene dalla lettura, poi entra in Deep Sleep con **Immagine Personalizzata globale**).
   - **Click breve:** azione contestuale del modulo attivo (Conferma nella Home/Menu, Menu Lettore in E-Reader, Full Refresh manuale nei Giochi).
4. **Timeout di Standby Automatico:** **5 minuti** di inattività.
5. **Nessun dato temperatura sulla Home:** il sensore `SHT40` in tasca è falsato dal calore corporeo; verrà esposto eventualmente solo in un tool dedicato dentro `Applicazioni`.

---

## 2. Pagina Principale (Home — `480×800` Verticale)

> Prototipo interattivo di riferimento: `my_mod/prototypes/core-system.html`.

Layout ancorato a **3 fasce verticali 20% / 60% / 20%** con margini puliti (`kMargin = 16 px` laterali):

| Fascia | Altezza (su 800 px) | Contenuto & Regole UX |
| :--- | :--- | :--- |
| **Zona Sopra (20%)** | `0 – 160 px` (`160 px`) | Puramente informativa (nessun tasto cliccabile → zero conflitto con lo swipe del Centro di Controllo):<br>• **Sinistra in alto:** Ora grande da RTC `PCF8563` (es. `12:53`), aggiornata al cambio minuto con **partial refresh** mirato.<br>• **Destra in alto:** Batteria (`84%` + icona sempre visibile) e stato connessione a 3 stati: `Offline` (radio spenta, stato normale in tasca), `Wi-Fi ✓` (connesso), `Sync...` (sincronizzazione in corso).<br>• **Riga inferiore:** Data (es. `Lun 21 Dic 2026`) a sinistra + numero settimana ISO 8601 (es. **`W52`**) **senza riquadro/bordo**, allineato a destra sulla stessa identica linea verticale e con lo stesso font della data. |
| **Zona Centrale (60%)** | `160 – 640 px` (`480 px`) | **4 pulsanti in elenco verticale** (solo testo grande pulito, stile 1-bit minimal, ~`100 px` ciascuno + gap `14–16 px`, navigabili sia con tap diretto sia con `UP/DOWN` + `OK`):<br>1. **`E-Reader`** (apre la Libreria)<br>2. **`Applicazioni`** (apre il sotto-menu Applicazioni)<br>3. **`Giochi`** (apre il sotto-menu Giochi)<br>4. **`Impostazioni`** (apre le Impostazioni di sistema)<br>• **Regola selezione neutra (importante):** all'avvio e **ogni volta che si ritorna sulla Home** da qualsiasi schermata (E-Reader, Giochi, Applicazioni, Impostazioni), **nessun pulsante deve rimanere evidenziato in nero** (stato neutro/tutti bianchi). L'evidenziazione scura compare solo se l'utente naviga esplicitamente con i tasti fisici `UP/DOWN` (e si azzera al rientro sulla Home). |
| **Fascia Sotto (20%)** | `640 – 800 px` (`160 px`) | **Card "Riprendi Lettura"** nella zona pollice:<br>• **Con libro in corso:** copertina mini (dither/4 grigi) + titolo + barra di progresso intero libro + `%` + micro-stato sync (`✓ Sync` / `• In attesa`). Un tap apre subito il libro all'ultima pagina.<br>• **Senza libri aperti:** stato pulito **`Nessun libro aperto`** con sottotitolo *"Tocca per aprire la Libreria"*. |

---

## 3. Sotto-Menu (`Giochi` e `Applicazioni`)

Quando si tocca **`Giochi`** o **`Applicazioni`** nella Home, si apre una schermata con lo stesso identico linguaggio visivo 1-bit:
- **Header in alto:** titolo (`GIOCHI` o `APPLICAZIONI`) + freccia/ritorno (oltre allo swipe globale SX→DX).
- **Elenco verticale di pulsanti grandi** con **solo i tool personali visibili** (tutti gli altri giochi/app nativi di CrossPlay restano nascosti tramite `ShelfHidden` o filtro dedicato):
  - **`Giochi`**: `Sudoku`, `Wordle` *(in sviluppo)*, `Spelling Bee` *(in sviluppo)*.
  - **`Applicazioni`**: spazio pulito per i tool futuri (es. `Termometro SHT40`, `Gemini AI` in Fase 2).

---

## 4. Centro di Controllo Globale (Swipe dall'Alto)

Accessibile da qualsiasi schermata (Home, E-Reader, Giochi, Impostazioni) con uno swipe dall'alto verso il basso (`0–112 px`). Non include slider luminosità/calore perché il reTerminal Sticky è privo di frontlight.

Contiene **5 azioni rapide** ben distanziate per il pollice:
1. **`☾ Notte`** — Toggle inversione bianco/nero.
2. **`↻ Pulisci`** — Forza un Full Refresh immediato per rimuovere eventuale ghosting.
3. **`⇄ Wi-Fi / Sync`** — Attiva Wi-Fi / lancia sincronizzazione manuale `kosync` o Wi-Fi Transfer.
4. **`⟲ IMU Auto / Blocc.`** — Blocca/sblocca il ribaltamento 180° dell'accelerometro `LSM6DS3TR-C` (usato in Reading Mode, coerente con `ereader-sync.md`).
5. **`⏻ Spegni`** — Alternativa touch alla pressione lunga di `POWER` (esegue spegnimento con Immagine Personalizzata globale).

---

## 5. Matrice Standby Automatico (5 min) vs Spegnimento Manuale

Regola fondamentale per distinguere a colpo d'occhio lo stato del dispositivo e preservare l'integrità dei timer di gioco:

| Evento | Da Dove | Schermata Mostrata a Riposo | Comportamento al Risveglio (`POWER` 3s silenzioso) |
| :--- | :--- | :--- | :--- |
| **Spegnimento Manuale** (`POWER` lungo o `⏻ Spegni`) | Qualsiasi schermata | **Immagine Personalizzata globale** (da MicroSD, uguale per tutto il dispositivo) | Torna alla Home (o riprende l'ultima attività se previsto, senza spoiler sui giochi). *(Se da E-Reader: esegue Auto-Sync Wi-Fi max 4–5 s prima dello sleep.)* |
| **Standby Automatico** (timeout **5 min**) | **Home** | Schermata minimale pulita con la sola scritta **`STANDBY`** (distinguibile subito dallo spegnimento) | Torna alla Home aggiornando l'ora RTC. |
| **Standby Automatico** (timeout **5 min**) | **E-Reader** | **Copertina del libro corrente** (4 grigi, `Fit`/`Crop`, coerente con `ereader-sync.md`) | Riapre direttamente la pagina corrente del libro. |
| **Standby Automatico** (timeout **5 min**) | **Giochi** (`Sudoku`, `Wordle`, `Spelling Bee`) | **Schermata "IN PAUSA" specifica del gioco** (nasconde completamente la griglia/lettere per non dare vantaggio sul cronometro delle statistiche!) | Riprende la partita salvata su SD e riavvia il cronometro di gioco. |

---

## 6. Menu Impostazioni (Base CrossPlay + Ritocchi Chirurgici)

Si mantiene il **menu Impostazioni nativo di CrossPlay** (`SettingsActivity.cpp` / `SettingsSection.h`), già suddiviso in 6 sezioni pulite (`Generali`, `Schermo`, `Lettore`, `Controlli`, `Libreria`, `Rete`) e già filtrato per l'hardware dello Sticky (nessun frontlight, nessun tasto frontale).

### Voci da Rimuovere / Semplificare
- **Rimuovere `Controlla aggiornamenti (OTA)`** (`SettingAction::CheckForUpdates`): evita di scaricare per errore il firmware CrossPlay upstream sovrascrivendo le mod personali. Restano invece attivi **`Aggiornamento da SD`** e **`Developer Mode`**.
- **Semplificare le opzioni Sleep/Quick Resume** in `Schermo`: lasciare solo **Timeout standby** (default `5 min`) e **Scelta immagine di spegnimento**, poiché la logica *Manuale = Immagine globale* vs *Timeout = per-tool* è gestita a livello Core.
- *(Opzionale)* Nascondere in `Rete` eventuali voci inutilizzate (`Bluetooth Page Turner`, `OPDS Servers`, `Plugin SD`).

### Voci da Aggiungere
- **In `Rete` → `Trasferimento Wi-Fi`**: scorciatoia comoda (rimossa dalla Home 20/60/20) per inviare EPUB, dizionari e immagini custom via browser.
- **In `Controlli` → `Wake Guard`**: configurazione della durata di pressione anti-tasca (default `3s silenzioso`, modificabile es. `2s` / `3s` senza ricompilare).
- **In `Lettore` → `Auto-Sync allo spegnimento`** (`ON`, timeout `4–5 s`) e **`Ribaltamento 180° IMU`** (`ON`).
- *(Fase 2)* **In `Rete` / `Generali` → `Gemini AI`**: stato e svuotamento coda `/gemini_queue.jsonl`.

---

## 7. Mappa dei File Reali in CrossPlay (`reterminal-sticky-mod`)

| Requisito Core | File Reali nel Repository | Modifica Richiesta |
| :--- | :--- | :--- |
| **Wake Guard 3s silenzioso (`GPIO4`)** | `src/activities/boot_sleep/SleepActivity.cpp`, `lib/hal/` (power/sleep Sticky) | Disabilitare wake su `GPIO21` (GT911); al risveglio su `GPIO4` verificare pressione continua per `3000 ms` prima di inizializzare il display, senza emettere suoni dal buzzer; se rilasciato prima, rientrare subito in deep sleep. |
| **Home 20% / 60% / 20%** | `src/activities/home/HomeActivity.h/.cpp` | Implementare il layout a 3 fasce (`20%` header RTC + `Wxx` + batteria + 3 stati Wi-Fi con partial refresh al minuto; `60%` 4 pulsanti verticali; `20%` card Riprendi Lettura / stato "Nessun libro aperto"). |
| **Sotto-menu `Giochi` e `Applicazioni`** | `src/apps_local/Shelf.cpp`, `ShelfScreen.cpp`, `ShelfHidden.cpp` | Esporre solo i tool personali (nascondendo di default i giochi/app upstream non usati) con stile coerente 1-bit. |
| **Centro di Controllo 5 azioni** | Componenti Control Center in `src/components/` / `src/activities/` | Rimuovere controlli frontlight; esporre i 5 toggle (`Notte`, `Pulisci`, `Wi-Fi / Sync`, `IMU Auto/Blocc.`, `Spegni`). |
| **Standby per-tool (5 min) vs Spegnimento Custom** | `src/activities/boot_sleep/SleepActivity.cpp`, `src/CrossPointSettings.h` | Default auto-sleep = `5 min`. Distinguere `SleepTrigger::MANUAL` (sempre Immagine Custom globale) da `SleepTrigger::TIMEOUT` con renderer delegato per contesto (`Home → STANDBY`, `Reader → Cover`, `Game → Schermata PAUSA senza griglia`). |
| **Menu Impostazioni (ritocchi)** | `src/activities/settings/SettingsActivity.cpp`, `SettingsSection.h` | Rimuovere `CheckForUpdates` (OTA upstream); semplificare voci Sleep in `Display`; aggiungere `Trasferimento Wi-Fi` in `Network`, `Wake Guard` in `Controls`, `Auto-Sync on Sleep` + `IMU 180°` in `Reader`. |

---

## 8. Criteri di Verifica

1. **Simulatore CrossPlay:** verificare layout 20/60/20 su `480×800`, stato *"Nessun libro aperto"*, navigazione `UP/DOWN` + touch, apertura tendina Centro di Controllo e tutte le 4 schermate di riposo (`STANDBY`, `Copertina`, `IN PAUSA`, `Immagine Custom`).
2. **Hardware Reale (`pio run -e sticky`):**
   - Premere `POWER` per 1–2 secondi in deep sleep → schermo immobile, nessun bip, ritorno immediato in sleep.
   - Premere `POWER` per 3 secondi continui → risveglio silenzioso pulito.
   - Verificare aggiornamento minuto sull'orologio Home via partial refresh senza flash completo.
   - Verificare timeout 5 minuti da Home (`STANDBY`), da E-Reader (Copertina) e da Sudoku (`IN PAUSA` con griglia nascosta e timer fermo).
