# reTerminal Sticky Mod — Spazio di Progettazione e Modding Personale

Questa cartella (`my_mod/`) contiene tutte le specifiche UX, i prototipi interattivi HTML (480×800 e-ink) e gli asset 3D personali del progetto **reTerminal Sticky Mod**, basato su questo fork di **CrossPlay** (`ma-r-s/crossplay`).

Tenere tutto dentro `my_mod/` garantisce zero conflitti con i file upstream di CrossPlay e permette a ogni conversazione del progetto (e al PC locale Windows 11 collegato via USB-C) di condividere al 100% lo stesso riferimento.

## Struttura delle Cartelle

- `my_mod/specs/` — Specifiche UX e funzionali in Markdown (es. `ereader-sync.md`, `sudoku.md`, `wordle-spellingbee.md`, `core-wake-guard.md`, `ai-gemini.md`).
- `my_mod/prototypes/` — Prototipi HTML auto-contenuti cliccabili 480×800 in stile e-ink (es. `sudoku.html`, `wordle.html`, `home-sleep.html`) da testare su smartphone/browser prima di tradurli in C++.
- `my_mod/hardware_3d/` — Note CAD, riferimenti dimensionali e file per la stampa 3D in PLA/PETG su Bambu Lab A1 mini (cover protettiva da tasca, dock, ecc.).
- `src/apps_local/` — Cartella standard di CrossPlay dove andrà il codice C++ finale dei tool/giochi personalizzati.

## Costituzione UX & Regole Vincolanti (da rispettare in ogni chat)

1. **Hardware target**: Seeed Studio reTerminal Sticky (ESP32-S3, 32 MB Flash, 8 MB PSRAM, MicroSD 32 GB, schermo e-ink 3,97" `480×800` verticale, 4 livelli di grigio, **senza frontlight**, controller **`SSD2677`** — unità dicembre 2026).
2. **Accensione Anti-Tasca**: risveglio dal *deep sleep* **solo** tramite pressione continua del tasto `POWER` (`GPIO4`) per **3 secondi consecutivi**, **completamente silenzioso** (nessun bip del buzzer). Risveglio da touchscreen disattivato.
3. **Gesture Globali**:
   - *Indietro*: swipe da sinistra verso destra dal quarto sinistro dello schermo.
   - *Home*: swipe dal bordo inferiore verso l'alto.
   - *Centro di Controllo*: swipe dal bordo superiore verso il basso.
4. **E-Ink & Tasca**:
   - Uso a una mano (controlli principali nella metà inferiore per il pollice).
   - *Partial refresh* per interazioni frequenti; *full refresh* periodico per eliminare il ghosting.
   - Salvataggio automatico su MicroSD a ogni singola mossa/interazione (*zero-friction pause*).
5. **Workflow Git per gli Agenti**:
   - Prima di iniziare: eseguire `git pull` sul branch `xteink`.
   - Al termine di ogni sessione UX o prototipo: salvare/aggiornare i file in `my_mod/specs/` e `my_mod/prototypes/`, poi fare `git add`, `git commit` e `git push` su `origin xteink`.
   - Per il documento strategico completo vedi anche il Google Doc Master collegato al progetto (`INCUBATORE - reTerminal Sticky Mod (Master)`).
