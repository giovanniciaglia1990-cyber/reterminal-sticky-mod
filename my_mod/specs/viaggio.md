# Specifica UX & Architettura — Modulo **`VIAGGIATORE`** (Checklist Viaggio)

- **Progetto:** `reterminal-sticky-mod` (fork di CrossPlay `ma-r-s/crossplay`, branch `xteink`)
- **Modulo:** Tool personale **`VIAGGIATORE`** (generatore dinamico checklist viaggio)
- **Collocazione nel Launcher:** sotto-menu **`Applicazioni`** (`src/apps_local/Shelf.cpp` / `ShelfScreen.cpp`)
- **Stato:** **Definitiva v1 — 100% allineata a prototipo e riferimenti PNG 1:1**
- **Prototipo interattivo:** `my_mod/prototypes/viaggio.html`
- **Riferimenti visivi `480×800` 1:1 (OBBLIGATORI per parità grafica):** `my_mod/prototypes/viaggio-refs/` (indice completo: `sheet_overview.png`, schermate singole `01`…`11`).
- **Target Hardware:** Seeed Studio reTerminal Sticky (`[env:sticky]` in `platformio.ini`, ESP32-S3, 32 MB Flash, 8 MB Octal PSRAM, MicroSD 32 GB, schermo E-Ink 3,97" **480×800 verticale @ 235 PPI**, `52×86 mm` reali, `1 px = 0,108 mm`, 1-bit `GfxRenderer::BW` / 4 grigi, **NO frontlight**, controller **`SSD2677`**, touch `GT911`, 3 tasti fisici `GPIO4/5/6`).
- **Riferimenti vincolanti:** `my_mod/README.md` (Costituzione UX), `my_mod/specs/core-system.md`, `my_mod/specs/chitarra.md`.

---

## 1. Perimetro e Obiettivi

### Cosa FA nella v1
1. **Flusso rapido in 2 schermate verticali `480×800` a piena altezza** (senza fascia vuota inferiore, perché la gesture Home è uno **swipe** dal basso verso l'alto e non un semplice tap):
   - **Schermata 1 (`Variabili`):** pagina unica fissa (nessuno scroll) con tutte le variabili del viaggio e il pulsante "porta" in basso che calcola in tempo reale il numero totale di voci da preparare (`Apri Checklist (N voci) ›`).
   - **Schermata 2 (`Checklist`):** elenco dinamico **paginato** (nessuno scroll fluido su e-ink) con quantità `×N` calcolate automaticamente, spunta a 1 tap (*partial refresh*), sottolista **`Beauty & Salute`** espandibile inline, filtro **`Solo mancanti`**, **`Reset`** a scelta (`Solo spunte` / `Nuovo viaggio`), blocco **`Prima di uscire di casa`** e blocco **`Esclusi dalla formula`** (riga singola pulita, senza motivo sotto) con recupero/rimozione manuale bidirezionale.
2. **Motore di regole dichiarativo su MicroSD:** tutto il catalogo e le formule vivono in `/viaggiatore/viaggiatore_catalog.json` (modificabile da PC/telefono senza scrivere testo sulla tastiera e-ink).
3. **Zero-friction pause:** salvataggio istantaneo su MicroSD (`/.crosspoint/viaggiatore_state.json`) a ogni tap, toggle o cambio variabile.
4. **Standby automatico specifico (`5 min`):** schermata **`VIAGGIATORE — Standby`** su una sola riga + riga discreta di stato (`12 / 41 spuntate` da Schermata 2 oppure `3 gg · Verona · Treno` da Schermata 1).
5. **Nessun preset hardcoded:** la Schermata 1 espone solo le variabili pure.

### Esclusioni Esplicite dal Catalogo (NON inserire)
- **NO** sciarpa
- **NO** profumo
- **NO** burrocacao
- **NO** crema mani
- **NO** pellicole o altri accessori foto/video (solo `Videocamera` e `Fotocamera istantanea`)
- **NO** borraccia
- **NO** tappi per le orecchie
- **NO** occhiali da vista (solo `Occhiali da sole`)
- **NO** vecchie voci generiche sostituite (`Medicine / farmaci abituali`, `Cerotti`, `Fazzoletti`)

---

## 2. Vincoli di Sistema, Tasti Fisici & Gesture Globali

| Controllo / Evento | Schermata 1 (`Variabili`) | Schermata 2 (`Checklist`) |
| :--- | :--- | :--- |
| **`UP` (`GPIO5` → `Button::Up`)** | Nessuna funzione | **Pagina precedente** della checklist |
| **`DOWN` (`GPIO6` → `Button::Down`)** | Nessuna funzione | **Pagina successiva** della checklist |
| **`POWER / OK` (`GPIO4`) click breve** | **Reset variabili** (dialog 1-tap `Conferma` / `Annulla`) | **`FULL_REFRESH` manuale** (pulizia ghosting e-ink) |
| **`POWER / OK` (`GPIO4`) pressione lunga** | Spegnimento manuale con **Immagine Custom globale** (`/sleep.bmp`) | Spegnimento manuale con **Immagine Custom globale** (`/sleep.bmp`) |
| **Wake Guard (`GPIO4`) da Deep Sleep** | **3 secondi consecutivi, completamente silenzioso** (buzzer spento, touch wake disattivato) | Come Schermata 1 |
| **Swipe Indietro (SX→DX, `0–120 px`)** | Torna al sotto-menu **`Applicazioni`** | Torna a **Schermata 1 (`Variabili`)** |
| **Swipe Home (dal bordo inferiore ↑)** | **Sempre attivo a livello di sistema** (non è un semplice tap: l'app occupa tutti gli **`800 px`** verticali) | Sempre attivo a livello di sistema |
| **Swipe Centro di Controllo (bordo sup. ↓)** | Sempre accessibile (`Notte`, `Pulisci`, `Wi-Fi / Sync`, `IMU`, `Spegni`) | Sempre accessibile |
| **Standby Automatico (`5 min`)** | **`VIAGGIATORE — Standby`** + riepilogo variabili (es. `3 gg · Verona · Treno`) | **`VIAGGIATORE — Standby`** + riga stato (es. `12 / 41 spuntate`) |

---

## 3. Geometria Esatta `480×800` e Stile Visivo (Parità 1:1 con `viaggio-refs/`)

> **Regola per l'agente locale C++:** confronta ogni schermata renderizzata dal simulatore/device con le immagini `480×800` in `my_mod/prototypes/viaggio-refs/`. Non inventare varianti cromatiche, margini, sottotitoli o righe extra.

### Palette & Contrasto (`SSD2677` 1-bit / 4 grigi senza frontlight)
- **Sfondo chiaro (`--white`):** bianco puro / carta e-ink (`#f2f1eb` nel simulatore → bianco `1-bit` sul pannello).
- **Inchiostro (`--black`):** nero pieno (`#141412` nel simulatore → nero `1-bit` sul pannello).
- **Grigio lieve (`--gray-bg`):** sfondo dei valori stepper, barra toolbar, header `Beauty & Salute` e `Prima di uscire` (rendibile su 1-bit come bianco + bordo netto o leggero pattern dither se in modalità 4 grigi; evitare grigi pesanti che abbassano la leggibilità).
- **Spessori tratti:** cornici box e pulsanti **`2 px`**, pulsante porta primario **`3 px`**, divisori riga lista **`1 px` punteggiato/sottile**, checkbox **`24×24 px`** bordo `2,5 px`.

### 3.1 Schermata 1 — `VIAGGIATORE` (`01_s1_default.png`, `02_s1_reggio_aereo_mano.png`)
Coordinate reali estratte dal prototipo renderizzato (`480×800 px`, margine laterale `12 px` → larghezza interna **`456 px`**):

| Elemento | Bounding Box `(x, y, w, h)` | Contenuto Esatto |
| :--- | :--- | :--- |
| **Header scuro** | `(0, 0, 480, 58)` | Sinistra: **`VIAGGIATORE`** (`24 px` bold). Destra: **`AUTO-SAVE SD`** / **`LAV: SÌ/NO (AUTO\|MAN)`** (`11 px` bold, 2 righe). |
| **Area body** | `(0, 58, 480, 742)` | Padding `12 px`, gap `9 px` tra i 6 blocchi verticali (nessuna fascia vuota inferiore). |
| **Box 1: `Giorni + Temp`** | `(12, 70, 456, 130)` | • Riga 1 centrata: label `Giorni` (`18 px` bold) + stepper **`(182, 81, 190, 46)`** `[ − ]  N  [ + ]` (bottoni `56 px`, valore `74 px` `24 px` bold). **Nessun badge Intimo accanto.**<br>• Riga 2 separata da linea punteggiata: `T MIN` + stepper compatto **`140×44 px`** (`[ − ] 10° [ + ]`) e `T MAX` + stepper compatto **`140×44 px`** (`[ − ] 20° [ + ]`), step `5°C`, vincolo `T min ≤ T max`. |
| **Box 2: `LUOGO`** | `(12, 210, 456, 91)` | Solo label **`LUOGO`** (`12,5 px` bold maiuscolo, **nessun sottotitolo né nota sotto**). 3 pill **`139×49 px`** (`gap 7 px`): **`Verona`** · **`Reggio Cal.`** · **`Altro`**. |
| **Box 3: `MEZZO DI TRASPORTO`** | `(12, 310, 456, 90)` | Label **`MEZZO DI TRASPORTO`** (se `Aereo mano`, a destra: `Liquidi ≤100 ml · [Ingombro]`). 4 pill **`103×48 px`** (`14 px` bold): **`Auto`** · **`Treno`** · **`Aereo mano`** (2 righe) · **`Aereo stiva`** (2 righe). |
| **Box 4: `OPZIONI VIAGGIO`** | `(12, 409, 456, 203)` | Solo label **`OPZIONI VIAGGIO`** (**nessun sottotitolo, nessun box riassuntivo vestiti**). Griglia simmetrica **`2 colonne × 3 righe`**, pill altezza **`49 px`** (`15,5 px` bold):<br>• **`Lavatrice: Sì/No [AUTO\|MAN]`** \| **`Estero: Sì/No`**<br>• **`Evento lavoro: Sì/No`** \| **`Lavoro al PC: Sì/No`**<br>• **`Mare / Piscina: Sì/No`** \| **`Sport: Sì/No`** |
| **Box 5: `METEO PREVISTO`** | `(12, 622, 456, 91)` | Label **`METEO PREVISTO`** + `scelta multipla` a destra. 3 pill altezza **`49 px`**: **`Sole`** · **`Pioggia`** · **`Vento/Freddo`** (toggle multipli indipendenti). |
| **Pulsante Porta** | `(12, 722, 456, 66)` | Fondo nero pieno, testo bianco **`20 px` bold**: **`Apri Checklist (N voci) ›`** *(se `done > 0`, aggiunge `· M da fare` in corpo `13 px`)*. Conteggia tutte le voci incluse in valigia (incluse quelle dentro `Beauty & Salute` e gli `Extra` manuali). |

### 3.2 Schermata 2 — Checklist Generata (`03`…`08` in `viaggio-refs/`)
Coordinate reali estratte dal prototipo renderizzato (`480×800 px`, **zero scroll fluido**, paginazione netta):

| Elemento | Bounding Box `(x, y, w, h)` | Contenuto Esatto |
| :--- | :--- | :--- |
| **Header scuro** | `(0, 0, 480, 60)` | Sinistra: bottone **`‹ Vars`** `(12, 12, 67, 36)` bordo bianco `1,5 px`. Destra: **`X / N spuntate`** + `%` + barra progresso `7 px` alta con bordo bianco `1,5 px`. |
| **Toolbar** | `(0, 60, 480, 48)` | Sinistra: toggle **`○/● Solo mancanti (M)`** (`h = 34 px`). Destra: **`↻ Reset`** (`h = 34 px`). |
| **Avviso `Aereo mano`** *(condizionale)* | `(0, 108, 480, 28)` | Visibile **solo** se `Mezzo = Aereo mano`. Testo `11,5 px` bold: `✈ Aereo mano: liquidi ≤ 100 ml in Beauty` \| `Controlla [INGOMBRO]`. |
| **Area lista paginata** | `(0, 136, 480, 618)` *(con alert)*<br>`(0, 108, 480, 646)` *(senza alert)* | Padding `4 px 12 px`. Altezza utile per calcolo paginazione: **`maxH = 608 px`** (con `Aereo mano`) / **`636 px`** (senza). **Mai tagliare una riga a metà** né lasciare un header orfano a fondo pagina. |
| **Header categoria** | `w = 456, h = 26` | Maiuscolo `11 px` bold, linea inferiore `2 px`, conteggio a destra. Per `Prima di uscire`: sfondo `gray-bg`, `h = 32 px`. Per `Esclusi`: bordo inferiore tratteggiato, `h = 32 px`. Se una pagina nuova riparte dentro `Esclusi` o `Prima di uscire`, inserire **`(continua)`** **dentro** il loop di paginazione (conteggiandone i `32 px` in `curH`!). |
| **Riga voce inclusa** | `w = 456, h = 44` | Checkbox **`24×24 px`** a sinistra + nome (`15,5 px` semibold, barrato/attenuato se spuntata) + eventuali badge (`[INGOMBRO]` nero su bianco se `bulkyCarryOn && Aereo mano`; `[EXTRA]` contorno se aggiunta a mano) + quantità **`×N`** a destra (`16 px` bold, oppure **`MAN.`** per `Camicia elegante`).<br>• **Tap breve:** spunta/despunta (*partial refresh* + salvataggio SD).<br>• **Pressione lunga (`~600 ms`):** sposta la voce in `Esclusi dalla formula` marcata **`[RIMOSSO]`**. |
| **Toggle `Beauty & Salute`** | `w = 456, h = 46` | Box con bordo `2 px` e sfondo `gray-bg`: `▸ Beauty & Salute (X/Y)` (chiuso) / `▾ Beauty & Salute (X/Y)` (espanso inline con indentazione sinistra `20 px` per le sottovoci). |
| **Riga `Esclusi dalla formula`** | `w = 456, h = 42` | **RIGOROSAMENTE UNA SOLA RIGA** (nessun motivo scritto sotto!). Box tratteggiato **`+`** (`24×24 px`) + nome voce (`15,5 px`) + eventuale badge `[RIMOSSO]` se tolta a mano. **1 tap** recupera la voce nella checklist marcata `[EXTRA]`. |
| **Barra Paginazione** | `(0, 754, 480, 46)` | `◄ Prec.` `(12, 761, 112, 34)` · **`P / T`** (`14 px` bold centrato) · `Succ. ►` `(356, 761, 112, 34)`. Allineata con `UP` / `DOWN`. |

### 3.3 Overlay & Standby (`09`…`11` in `viaggio-refs/`)
- **`09_overlay_reset_s2.png` — `Reset checklist`:** dialog centrato con bordo `3 px` e 3 pulsanti (`h = 48 px`): **`Solo spunte (mantieni variabili)`** (primario nero), **`Nuovo viaggio (azzera tutto)`**, **`Annulla`**.
- **`10_overlay_reset_s1.png` — `Reset variabili?` (`POWER` breve su S1):** **`Conferma reset variabili`** (primario nero), **`Annulla`**.
- **`11_overlay_standby.png` — `Standby 5 min`:** schermo pulito centrato con **`VIAGGIATORE — Standby`** su **una sola riga** (`22 px` bold, `nowrap`), riga orizzontale `140×2 px`, stato (`X / N spuntate` da S2 oppure `G gg · Luogo · Mezzo` da S1), hint in basso (`Tieni POWER (GPIO4) 3s silenzioso per riprendere`).

### Catalogo dei File di Riferimento in `my_mod/prototypes/viaggio-refs/`
| File | Cosa Mostra |
| :--- | :--- |
| `sheet_overview.png` | Griglia riepilogativa di tutte le 11 schermate (scala 50%). |
| `01_s1_default.png` | Schermata 1 default (`Altro`, `3 gg`, `10–20°`, `Treno`, `Sole` → `40 voci`). |
| `02_s1_reggio_aereo_mano.png` | Schermata 1 attiva (`Reggio Cal.`, `8 gg`, `25–35°`, `Aereo mano`, `Mare=Sì`, `Lav=Sì` → `43 voci`). |
| `03_s2_p1_reggio_aereo.png` | Schermata 2 pag. 1 con fascia `Aereo mano`, `Calze/Mutande/Maglie ×9`, `Scarpe normali ×2`. |
| `04_s2_beauty_collapsed_comfort.png` | `Beauty & Salute` chiuso `(1/17)`, `Salute / Comfort` con `Cuscino reflusso [INGOMBRO]`, `Cuscino da collo`, `Mascherina`. |
| `05_s2_beauty_expanded.png` | `Beauty & Salute` espanso inline con voce spuntata (`Ryaltris ✓`). |
| `06_s2_elegante_bulky.png` | Scenario lavoro inverno + `Aereo mano` (pag. `2/5`): `Cappello (invernale)`, `Scarpe pioggia`, `Completo`, **`Camicia elegante MAN.`**. *(Per il badge `[INGOMBRO]` vedi anche `04_s2_beauty_collapsed_comfort.png`.)* |
| `07_s2_exit_and_excluded.png` | Sezione `Prima di uscire di casa (2/5)` con spunte + inizio `Esclusi dalla formula`. |
| `08_s2_excluded_singleline.png` | `Esclusi dalla formula (continua)` su riga singola con badge **`[RIMOSSO]`** (es. `Powerbank`). |
| `09_overlay_reset_s2.png` | Dialog Reset in Schermata 2 (3 opzioni). |
| `10_overlay_reset_s1.png` | Dialog Reset variabili in Schermata 1 (`POWER` breve). |
| `11_overlay_standby.png` | Schermata dedicata **`VIAGGIATORE — Standby`**. |

---

## 4. Motore di Regole & Formule Esatte (v1 Finale)

- **Arrotondamento:** sempre per eccesso (`ceil`).
- **Tetto `Lavatrice = Sì`:** massimo **`9`** per `calze`, `mutande`, `canottiera`, `maglie_tshirt`, `camicie_ml`.
- **Default `Lavatrice` per `Luogo`:** `Verona = Sì`, `Reggio Cal. = Sì`, `Altro = No` (override manuale sul chip `Lavatrice`).
- **Effetti automatici `Luogo`:**
  - `Verona`: aggiunge **`Chiavi casa Verona`** e **`Tuta da casa`**; esclude **`Asciugamano / telo`**; `Ciabatte` solo estate (`T max ≥ 25°C`).
  - `Reggio Cal.`: esclude **`Asciugamano / telo`**; `Ciabatte` solo estate (`T max ≥ 25°C`); attiva `Crema solare` se `T max ≥ 25°C`; insieme ad `Auto` attiva **`Cuscino da collo`** e **`Mascherina occhi / sonno`**.
  - `Altro`: include `Asciugamano / telo` e `Ciabatte`.
- **Mezzo `Aereo mano`:** aggiunge `Sacchetto zip liquidi ≤100 ml` in `Beauty & Salute`, mostra avviso in Schermata 1 e strip in Schermata 2, applica **`[INGOMBRO]`** a `Stirella a vapore` e `Cuscino per il reflusso` (senza escluderli).

### Tabella Completa del Catalogo (`/viaggiatore/viaggiatore_catalog.json`)

| Categoria | Voce (`id`) | Condizione di Inclusione | Quantità | Cap Lavatrice | Note / Tag |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Documenti & Tasca | Documenti (CI, patente, TS) (`documenti`) | Sempre | `×1` | — | — |
| Documenti & Tasca | Passaporto / doc. extra (`passaporto`) | `abroad` | `×1` | — | — |
| Documenti & Tasca | Portafoglio (`portafoglio`) | Sempre | `×1` | — | — |
| Documenti & Tasca | Chiavi casa Milano (`chiavi_milano`) | Sempre | `×1` | — | — |
| Documenti & Tasca | Chiavi casa Verona (`chiavi_verona`) | `place == "verona"` | `×1` | — | — |
| Documenti & Tasca | Occhiali da sole (`occhiali_sole`) | Sempre | `×1` | — | Solo sole (no vista) |
| Abbigliamento | Calze (`calze`) | Sempre | `days + 2` | **`9`** | — |
| Abbigliamento | Mutande (`mutande`) | Sempre | `days + 2` | **`9`** | — |
| Abbigliamento | Canottiera (`canottiera`) | `15 <= tMax <= 25` | `days + 2` | **`9`** | Mezze stagioni |
| Abbigliamento | Canottiera di lana (`canottiera_lana`) | `tMax < 15` | `ceil(days / 7)` | — | 1 ogni 7 gg |
| Abbigliamento | Pantaloni / jeans (`pantaloni`) | Sempre | `min(3, ceil(days / 3))` | `3` | Max `3` |
| Abbigliamento | Maglie / t-shirt (`maglie_tshirt`) | `tMax > 20` | `ceil(days * 1.5)` | **`9`** | Estate / fine estate |
| Abbigliamento | Camicie manica lunga (`camicie_ml`) | `tMax <= 20` | `ceil(days * 1.3)` | **`9`** | Resto dell'anno |
| Abbigliamento | Felpa / maglione (`felpa`) | `tMin < 20` | `min(4, ceil(days / 2.5))` | `4` | Max `4` |
| Abbigliamento | Piumino (`piumino`) | `tMax < 15` | `×1` | — | — |
| Abbigliamento | Giacca leggera / guscio (`giacca_guscio`) | `rain \|\| windCold \|\| (15 <= tMax < 25)` | `×1` | — | — |
| Abbigliamento | Ombrello pieghevole (`ombrello`) | `rain` | `×1` | — | — |
| Abbigliamento | Pigiama (`pigiama`) | Sempre | `×1` | — | — |
| Abbigliamento | Tuta da casa (`tuta_casa`) | `place == "verona"` | `×1` | — | Solo Verona |
| Abbigliamento | Cappello (`cappello`) | `tMin <= 10 \|\| (sun && tMax >= 25)` | `×1` | — | Etichetta `(invernale)` / `(estivo)` |
| Abbigliamento | Guanti (`guanti`) | `tMin <= 10` | `×1` | — | — |
| Abbigliamento | Ciabatte casa / doccia (`ciabatte`) | `place == "altro" \|\| tMax >= 25` | `×1` | — | Verona/Reggio solo estate |
| Abbigliamento | Scarpe normali (`scarpe_normali`) | Sempre | `min(3, ceil(days / 4))` | `3` | 1 ogni 4 gg, max `3` |
| Abbigliamento | Scarpe pioggia (`scarpe_pioggia`) | `rain` | `×1` | — | Escluse dal conto normali |
| Abbigliamento | Scarpe da sport (`scarpe_sportive`) | `sport` | `×1` | — | Separata da Mare/Piscina |
| Abbigliamento | Costumi (`costumi`) | `beach` | `days >= 3 ? 2 : 1` | — | Separata da Sport |
| Abbigliamento | Asciugamano / telo (`asciugamano`) | `place == "altro"` | `×1` | — | Escluso Verona/Reggio |
| Abbigliamento | Sacchetto biancheria sporca (`sacchetto_biancheria`) | Sempre | `×1` | — | — |
| Abbigliamento | Sacca scarpe (`sacca_scarpe`) | Sempre | `×1` | — | — |
| Elegante / Lavoro | Completo cene aziendali (`completo`) | `workEvent` | `×1` | — | — |
| Elegante / Lavoro | Camicia elegante (`camicia_elegante`) | `workEvent` | **`MAN.`** *(nessun numero)* | — | Scelta manuale |
| Elegante / Lavoro | Cintura elegante (`cintura_elegante`) | `workEvent` | `×1` | — | — |
| Elegante / Lavoro | Calze eleganti (`calze_eleganti`) | `workEvent` | `×1` | — | — |
| Elegante / Lavoro | Scarpe eleganti (`scarpe_eleganti`) | `workEvent` | `×1` | — | — |
| Elegante / Lavoro | Cravatta / gruccia / pochette (`cravatta_gruccia`) | `workEvent` | `×1` | — | — |
| Elegante / Lavoro | Stirella a vapore (`stirella`) | `workEvent` | `×1` | — | `bulkyCarryOn: true` |
| Beauty & Salute | Ryaltris (`ryaltris`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Olio capelli (`olio_capelli`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Deodorante (`deodorante`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Deodorante crema (`deodorante_crema`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Spazzolino e dentifricio (`spazzolino`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Antidolorifico (`antidolorifico`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Antistaminico (`antistaminico`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Tachipirina (`tachipirina`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Diprosalic (`diprosalic`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Spasmomen (`spasmomen`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Levopraid (`levopraid`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Imodium (`imodium`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Maalox (`maalox`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Rasoio (`rasoio`) | `(place == "verona" \|\| place == "reggio") && days >= 8` | `×1` | — | > 1 settimana |
| Beauty & Salute | Tagliaunghie (`tagliaunghie`) | `(place == "verona" \|\| place == "reggio") && days >= 8` | `×1` | — | > 1 settimana |
| Beauty & Salute | Crema solare (`crema_solare`) | `beach \|\| (sun && tMax >= 25) \|\| (place == "reggio" && tMax >= 25)` | `×1` | — | — |
| Beauty & Salute | Sacchetto zip liquidi ≤100 ml (`sacchetto_liquidi`) | `transport == "aereo_mano"` | `×1` | — | Avviso aeroporto |
| Salute / Comfort | Cuscino per il reflusso (`cuscino_reflusso`) | `(place == "verona" \|\| place == "reggio") && days >= 5` | `×1` | — | `bulkyCarryOn: true` |
| Salute / Comfort | Cuscino da collo (`cuscino_collo`) | `aereo_* \|\| (auto && place == "reggio")` | `×1` | — | — |
| Salute / Comfort | Mascherina occhi / sonno (`mascherina`) | `aereo_* \|\| (auto && place == "reggio")` | `×1` | — | — |
| Tech & Foto/Video | Caricabatterie multiplo (`caricatore_multiplo`) | `days >= 3 \|\| workPc` | `×1` | — | Sostituisce il singolo |
| Tech & Foto/Video | Caricabatteria singolo (`caricatore_singolo`) | `days < 3 && !workPc` | `×1` | — | Solo <3 gg senza PC |
| Tech & Foto/Video | Cavi (USB-C, ecc.) (`cavi_usb`) | Sempre | `×1` | — | Separati dal caricatore |
| Tech & Foto/Video | Carica orologio (`carica_orologio`) | Sempre | `×1` | — | — |
| Tech & Foto/Video | Powerbank (`powerbank`) | Sempre | `×1` | — | — |
| Tech & Foto/Video | Cuffie / auricolari (`cuffie`) | Sempre | `×1` | — | — |
| Tech & Foto/Video | Adattatore presa (`adattatore_presa`) | `abroad` | `×1` | — | — |
| Tech & Foto/Video | E-reader / reTerminal Sticky (`ereader_sticky`) | Sempre | `×1` | — | — |
| Tech & Foto/Video | Dell + alimentatore + mouse (`dell_kit`) | `workPc` | `×1` | — | Forza multiplo |
| Tech & Foto/Video | Videocamera (`videocamera`) | Sempre | `×1` | — | Principale uso mare |
| Tech & Foto/Video | Fotocamera istantanea (`fotocamera_istantanea`) | Sempre | `×1` | — | Senza pellicole |

**Sezione finale `Prima di uscire di casa` (sempre presente, conteggio separato):**
1. Spazzatura buttata (`exit_spazzatura`)
2. Finestre chiuse (`exit_finestre`)
3. Gas / acqua / riscaldamento (`exit_utenze`)
4. Frigo controllato (`exit_frigo`)
5. Caricabatterie staccati (`exit_caricatori`)

---

## 5. Formato Dati su MicroSD

- **`/viaggiatore/viaggiatore_catalog.json`** (read-only sullo Sticky, editabile da PC/telefono; al primo avvio, se mancante su SD, l'app dovrebbe creare automaticamente il catalogo di default dal `constexpr` in Flash oppure mostrare un fallback identico alla tabella sopra).
- **`/.crosspoint/viaggiatore_state.json`** (salvato istantaneamente a ogni tap/toggle tramite `HalStorage` / `HalFile`, mai sovrascritto dal catalogo):

```json
{
  "version": 1,
  "screen": 1,
  "page": 0,
  "vars": {
    "days": 3,
    "tMin": 10,
    "tMax": 20,
    "place": "altro",
    "transport": "treno",
    "washer": false,
    "washerOverride": false,
    "workEvent": false,
    "workPc": false,
    "beach": false,
    "sport": false,
    "weather": { "sun": true, "rain": false, "windCold": false },
    "abroad": false
  },
  "beautyExpanded": false,
  "onlyMissing": false,
  "checkedIds": [],
  "exitCheckedIds": [],
  "forceIncludeIds": [],
  "forceExcludeIds": []
}
```

> **Sicurezza memoria ESP32-S3 / CrossPlay:** usa `makeUniqueNoThrow<uint8_t[]>()` da `lib/Memory/Memory.h` (mai `new` nudo), accedi a SD **solo** tramite `HalStorage` / `HalFile` (mutex `storageMutex`), niente `std::string` negli hot path di rendering, mantieni `const`/`constexpr` in Flash.

---

## 6. Mappa File Reali & Checklist Implementazione C++ (`pio run -e sticky`)

| Componente | File Reali nel Repository | Azione Prevista (Agente Locale) |
| :--- | :--- | :--- |
| **Nuovo modulo app** | `src/apps_local/viaggiatore/` (`ViaggiatoreActivity.h/.cpp`, `ViaggiatoreCore.h`, `ViaggiatoreCatalog.h`, `ViaggiatoreState.h`) | Nuova Activity registrata in **`Applicazioni`**. Separare logica pura (`ViaggiatoreCore`) dal rendering per unit test host. |
| **Registrazione nel menu `Applicazioni`** | `src/apps_local/Shelf.cpp`, `src/apps_local/ShelfScreen.cpp` | Esporre **`VIAGGIATORE`** solo nel sotto-menu `Applicazioni`. |
| **Standby 5 min dedicato** | `src/activities/boot_sleep/SleepActivity.cpp` | Mostrare **`VIAGGIATORE — Standby`** su 1 riga + riga stato (`X / N spuntate` o riepilogo variabili). Lo spegnimento manuale resta sempre `/sleep.bmp`. |
| **Refresh `SSD2677`** | `ViaggiatoreActivity.cpp` | `FAST_REFRESH` su tap checkbox/stepper/toggle; `FULL_REFRESH` su cambio schermata (`1↔2`), `Beauty`, `Solo mancanti`, `Reset`, `POWER` breve su S2 e ogni `12` partial consecutivi. |

---

## 7. Criteri di Verifica Obbligatori (Simulatore + Hardware)

1. **Parità visiva obbligatoria (confronto diretto con `my_mod/prototypes/viaggio-refs/`):**
   - Rendere nel simulatore CrossPlay (`sim-shot.sh`) almeno le schermate equivalenti a `01`, `02`, `03`, `04`, `05`, `06`, `07`, `08`, `09`, `10`, `11` e confrontarle affiancate con `viaggio-refs/` prima di dichiarare chiusa la UI.
   - Verificare esplicitamente: **nessuno spazio vuoto da 60 px in fondo**, **nessun sottotitolo rimosso** (`Intimo ×5`, `eredita default lavatrice`, `calcolo live automatico`, box vestiti, motivi in `Esclusi`), `Mare / Piscina` e `Sport` separati, `VIAGGIATORE — Standby` su una sola riga.
2. **Test automatici logica (`ViaggiatoreCore`):**
   - Default (`Altro`, 3 gg, 10–20°, Treno, Sole) = **`40 voci`**.
   - `Reggio Cal.`, 8 gg, 25–35°, Aereo mano, Mare=Sì, Lav=Sì = **`43 voci`** (`Rasoio` e `Tagliaunghie` inclusi; a `7 gg` esclusi = **`41 voci`**; `Calze/Mutande/Maglie ×9`; `Scarpe normali ×2`; `Cuscino reflusso [INGOMBRO]`, `Cuscino da collo`, `Mascherina`).
   - `Verona`: `Chiavi casa Verona`, `Tuta da casa`, no `Asciugamano`, `Auto+Verona` senza `Cuscino collo`/`Mascherina`.
   - `Canottiera lana`: `1–7 gg → ×1`, `8–14 gg → ×2`. `Scarpe normali`: `1–4 gg → ×1`, `5–8 gg → ×2`, `9+ gg → ×3`.
   - `Lavoro inverno` (`Altro`, 2 gg, 0–10°, Aereo mano, Evento + PC + Pioggia + Vento + Estero) = **`56 voci`** (`Camicia elegante MAN.`, `Stirella [INGOMBRO]`, `Dell`, `Multiplo`, `Passaporto`, `Adattatore`).
   - Override bidirezionale: long-press (`~600 ms`) → `Esclusi` con badge `[RIMOSSO]`; tap in `Esclusi` → checklist con badge `[EXTRA]`.
3. **Test hardware reale (`pio run -e sticky`):**
   - Verificare nitidezza 1-bit senza frontlight su **`SSD2677`**, tap rapido senza falsi swipe Home su **`GT911`**, **Wake Guard `GPIO4` 3s silenzioso**, `UP/DOWN` inattivi su S1 / paginazione su S2, `POWER` breve S1 (Reset con conferma) / S2 (`FULL_REFRESH`), persistenza `viaggiatore_state.json` dopo sleep/wake.
