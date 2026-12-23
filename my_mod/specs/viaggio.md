# Specifica UX & Architettura — Modulo **`VIAGGIATORE`** (Checklist Viaggio)

- **Progetto:** `reterminal-sticky-mod` (fork di CrossPlay `ma-r-s/crossplay`, branch `xteink`)
- **Modulo:** Tool personale **`VIAGGIATORE`** (generatore dinamico checklist viaggio)
- **Collocazione nel Launcher:** sotto-menu **`Applicazioni`** (`src/apps_local/Shelf.cpp` / `ShelfScreen.cpp`)
- **Stato:** Definitiva v1 (UX validata su prototipo `my_mod/prototypes/viaggio.html`)
- **Target Hardware:** Seeed Studio reTerminal Sticky (`[env:sticky]` in `platformio.ini`, ESP32-S3, 32 MB Flash, 8 MB Octal PSRAM, MicroSD 32 GB, schermo E-Ink 3,97" **480×800 verticale @ 235 PPI**, 1-bit `GfxRenderer::BW` / 4 grigi, **NO frontlight**, controller **`SSD2677`**, touch `GT911`, 3 tasti fisici `GPIO4/5/6`).
- **Riferimenti vincolanti:** `my_mod/README.md` (Costituzione UX), `my_mod/specs/core-system.md`, `my_mod/specs/chitarra.md`.

---

## 1. Perimetro e Obiettivi

### Cosa FA nella v1
1. **Flusso rapido in 2 schermate verticali `480×800`**, senza scrivere testo su tastiera e-ink:
   - **Schermata 1 (`Variabili`):** pagina unica fissa (nessuno scroll) con tutte le variabili del viaggio e un pulsante "porta" in basso che calcola in tempo reale il numero totale di voci da preparare (`[ Apri Checklist (N voci) › ]`).
   - **Schermata 2 (`Checklist`):** elenco dinamico **paginato** (nessuno scroll fluido su e-ink) con quantità `×N` calcolate automaticamente, spunta a 1 tap (*partial refresh*), sottolista **`Beauty & Salute`** espandibile inline, filtro **`Solo mancanti`**, **`Reset`** a scelta (`Solo spunte` / `Nuovo viaggio`), blocco **`Prima di uscire di casa`** e blocco **`Esclusi dalla formula`** con recupero/rimozione manuale bidirezionale.
2. **Motore di regole dichiarativo su MicroSD:** tutto il catalogo e le formule di inclusione/quantità vivono in un file JSON leggibile e modificabile comodamente da PC o telefono (`/viaggiatore/viaggiatore_catalog.json`), mai sovrascritto dallo stato d'uso.
3. **Zero-friction pause:** salvataggio istantaneo su MicroSD (`/.crosspoint/viaggiatore_state.json`) a ogni tap, toggle o cambio variabile.
4. **Standby automatico specifico (`5 min`):** schermata pulita **`VIAGGIATORE — Standby`** con una riga discreta di stato (es. `12 / 34 spuntate` da Schermata 2 oppure riepilogo variabili da Schermata 1).
5. **Nessun preset hardcoded:** la Schermata 1 espone direttamente le variabili pure; ogni variabile scatena automaticamente formule, inclusioni, esclusioni e avvisi ingombro/liquidi.

### Cosa NON fa (Scartato intenzionalmente nella v1)
- **Esclusioni esplicite dal catalogo** (non devono comparire in `viaggiatore_catalog.json`):
  - **NO** sciarpa
  - **NO** profumo
  - **NO** burrocacao
  - **NO** crema mani
  - **NO** pellicole o altri accessori foto/video (solo `Videocamera` e `Fotocamera istantanea`)
- Nessun preset rapido nella Schermata 1.
- Nessun editing testuale del catalogo dallo Sticky (si modifica il JSON da PC/telefono).
- Nessuna sincronizzazione cloud automatica o meteo online nella v1.
- Nessun orientamento orizzontale (`800×480`): esclusivamente verticale `480×800`.

---

## 2. Vincoli di Sistema, Tasti Fisici & Gesture Globali

| Controllo / Evento | Schermata 1 (`Variabili`) | Schermata 2 (`Checklist`) |
| :--- | :--- | :--- |
| **`UP` (`GPIO5` → `Button::Up`)** | Nessuna funzione | **Pagina precedente** della checklist |
| **`DOWN` (`GPIO6` → `Button::Down`)** | Nessuna funzione | **Pagina successiva** della checklist |
| **`POWER / OK` (`GPIO4`) click breve** | **Reset variabili** (con conferma 1-tap `Annulla` / `Conferma`) | **`FULL_REFRESH` manuale** (pulizia ghosting e-ink) |
| **`POWER / OK` (`GPIO4`) pressione lunga** | Spegnimento manuale con **Immagine Custom globale** (`/sleep.bmp`) | Spegnimento manuale con **Immagine Custom globale** (`/sleep.bmp`) |
| **Wake Guard (`GPIO4`) da Deep Sleep** | **3 secondi consecutivi, completamente silenzioso** (buzzer spento, touch wake disattivato) | Come Schermata 1 |
| **Swipe Indietro (SX→DX, `0–120 px`)** | Torna al sotto-menu **`Applicazioni`** | Torna a **Schermata 1 (`Variabili`)** |
| **Swipe Home (bordo inferiore ↑)** | Salva stato e torna alla Home di sistema *(margine sicuro `60 px`: `y: 740–800 px`)* | Come Schermata 1 |
| **Swipe Centro di Controllo (bordo sup. ↓)** | Sempre accessibile (`Notte`, `Pulisci`, `Wi-Fi / Sync`, `IMU`, `Spegni`) | Sempre accessibile |
| **Standby Automatico (`5 min`)** | Mostra **`VIAGGIATORE — Standby`** + riepilogo sintetico variabili (es. `3 gg · Verona · Treno`) | Mostra **`VIAGGIATORE — Standby`** + riga stato (es. `12 / 34 spuntate`) |

---

## 3. Specifiche UX delle 2 Schermate (`480×800` Verticale)

> Prototipo cliccabile di riferimento: `my_mod/prototypes/viaggio.html`.

### 3.1 Schermata 1 — `VIAGGIATORE` (Variabili del Viaggio — Pagina Unica)
Layout 1-bit ad alto contrasto, margini laterali `12 px` (`456 px` utili), **senza scroll**, pulito da micro-testi illeggibili su display reale **`3,97"` (`52×86 mm` @ `235 PPI`, `1 px = 0,108 mm`)**:

| Fascia verticale | Contenuto & Regole UX |
| :--- | :--- |
| **Header scuro** (`58 px`) | Sinistra: **`VIAGGIATORE`** in grassetto (`24 px` ≈ `2,6 mm`). Destra: micro-stato `AUTO-SAVE SD` / `LAV: SÌ/NO`. Nessun bottone sul bordo superiore (zero conflitto con Centro di Controllo). |
| **Blocco Numerico** (`Giorni` + `T min/T max`) | • Riga 1: **`Giorni`** `[ − ]  N  [ + ]` (`1–30`, step `1`, pulito senza riquadro *Intimo ×N / Giorni + 2* accanto).<br>• Riga 2: **`T min`** `[ − ]  X°  [ + ]` e **`T max`** `[ − ]  Y°  [ + ]` (step `5°C`, vincolo coerente `T min ≤ T max`). |
| **`Luogo`** | Solo titolo `LUOGO` + 3 pill grandi (`48 px` ≈ `5,2 mm`): **`Verona`** · **`Reggio Cal.`** · **`Altro`**. **Nessun sottotitolo né nota piccola sotto** (mantenere massima leggibilità fisica). Al cambio luogo, `Lavatrice` eredita comunque il default (`Sì` per Verona/Reggio, `No` per Altro) azzerando eventuale override manuale precedente. |
| **`Mezzo`** | 4 pill ampie (`46 px` ≈ `5,0 mm`): **`Auto`** · **`Treno`** · **`Aereo mano`** · **`Aereo stiva`**. *(Se `Aereo mano`, breve badge ad alto contrasto nell'intestazione: `Liquidi ≤100 ml`.)* |
| **`Opzioni viaggio`** | Solo titolo `OPZIONI VIAGGIO` + griglia simmetrica `2 colonne × 3 righe` di chip grandi (`48 px` ≈ `5,2 mm`):<br>• **`Lavatrice`** *(mostra tag `[auto]` o `[man.]`)* | **`Estero`**<br>• **`Evento lavoro`** | **`Lavoro al PC`**<br>• **`Mare / Sport`** *(larghezza piena 2 colonne, senza riquadro riassuntivo)* |
| **`Meteo previsto`** | 3 toggle multipli indipendenti (`46 px` ≈ `5,0 mm`): **`Sole`** · **`Pioggia`** · **`Vento/Freddo`**. |
| **Pulsante Porta** (`64 px`) | Bottone primario nero 1-bit a tutta larghezza (`20 px` bold): **`[ Apri Checklist (N voci) › ]`** *(conteggia tutte le voci da mettere in valigia attualmente incluse, comprese quelle dentro `Beauty & Salute` e gli `Extra` manuali)*. Se presenti spunte già fatte, aggiunge `· M da fare`. |
| **Zona Sicura Home** (`60 px`) | Completamente libera per lo swipe globale **Home** (`y: 740–800 px`). |

> **Scala fisica reale (`235 PPI`):** evitare sempre testo sotto `12–13 px` (`1,3–1,4 mm`); usare **`15–16 px` (`1,6–1,7 mm`)** per voci lista/bottoni e **`≥ 44–48 px` (`4,8–5,2 mm`)** per tutti i target touch.

### 3.2 Schermata 2 — Checklist Generata (Paginata, Partial Refresh)
- **Header compatto (`60 px`):** pulsante `‹ Vars` (ritorno a Schermata 1 oltre allo swipe SX→DX), stato **`X / N spuntate`** e micro-barra progresso 1-bit.
- **Barra comandi (`48 px`):**
  - Toggle **`Solo mancanti`**: filtra in tempo reale mostrando solo le voci non spuntate (incluso `Beauty & Salute` se contiene almeno una voce mancante; nasconde le categorie già completate).
  - Pulsante **`Reset`**: apre il dialogo 1-tap con **3 scelte**: **`Solo spunte`** (azzera solo le checkbox mantenendo variabili e override), **`Nuovo viaggio (tutto)`** (azzera spunte, override e variabili e torna a Schermata 1), **`Annulla`**.
  - **Avviso `Aereo mano`:** se `Mezzo = Aereo mano`, compare una fascia sottile 1-bit (`Liquidi ≤ 100 ml · Controlla [Ingombro]`).
- **Corpo Lista Paginato:**
  - Righe touch ampie (**`44–46 px`**), **no scroll continuo**: ogni cambio pagina ricalcola e ridisegna in modo netto.
  - Ordine fisso delle sezioni:
    1. **Categorie da mettere in valigia** (`Documenti & Tasca`, `Abbigliamento`, `Elegante / Lavoro`, `Beauty & Salute` *(sottolista espandibile)*, `Salute / Comfort`, `Tech & Foto/Video`).
       - Quantità allineata a destra in grassetto (**`×N`**). Eccezione esplicita: **`Camicia elegante`** è senza numero (scelta manuale dell'utente).
       - Tag discreti in cornice 1-bit: **`[Ingombro]`** (su `Stirella a vapore` e `Cuscino reflusso` quando `Mezzo = Aereo mano`) e **`[Extra]`** (sulle voci recuperate manualmente da `Esclusi`).
       - **Sottolista `Beauty & Salute`:** mostrata chiusa come riga riepilogativa **`▸ Beauty & Salute (X/Y)`**; 1 tap la espande/richiude inline (**`▾ Beauty & Salute (X/Y)`**).
       - **Interazione sulle voci:** **tap breve** = spunta/despunta (*partial refresh* della sola riga + salvataggio immediato su SD); **pressione lunga (`~600 ms`)** = rimuove temporaneamente la voce spostandola in **`Esclusi dalla formula`** marcata **`Rimosso`**.
    2. **`Prima di uscire di casa`:** spazzatura, finestre chiuse, gas/acqua/riscaldamento, frigo, caricabatterie staccati (spuntabili con 1 tap, conteggiati separatamente dalla valigia).
    3. **`Esclusi dalla formula (K)`:** elenco compatto **su una sola riga per voce** (**senza** sottotitolo col motivo dell'esclusione, troppo piccolo per risultare leggibile sul pannello reale da `3,97"`). Restano visibili solo il nome voce (`16 px`), icona **`+`** e l'eventuale badge **`[Rimosso]`** se tolta a mano. **1 tap** riporta subito la voce nella checklist marcata **`[Extra]`** (override bidirezionale).
- **Barra Paginazione (`46 px`):** controlli **`◄  P / T  ►`** allineati con i tasti fisici `UP` / `DOWN`.
- **Zona Sicura Home (`60 px`):** `60 px` liberi per la gesture globale Home (`y: 740–800 px`).

---

## 4. Motore di Regole & Formule Esatte (`ceil` sempre per eccesso)

### 4.1 Soglie Temperatura, Luogo, Mezzo e Lavatrice
- **Arrotondamento:** sempre per eccesso (`ceil`).
- **Tetto `Lavatrice = Sì`:** massimo **`8`** per `calze`, `mutande`, `canottiera`, `canottiera_lana`, `maglie_tshirt`, `camicie_ml`.
- **Default `Lavatrice` per `Luogo`:** `Verona = Sì`, `Reggio Cal. = Sì`, `Altro = No` (sempre sovrascrivibile manualmente con il chip `Lavatrice`).
- **Effetti automatici `Luogo`:**
  - `Verona` *(Casa dei miei)*: aggiunge `Chiavi casa Verona`; esclude `Asciugamano / telo`; `Ciabatte` solo in estate (`T max ≥ 25°C`).
  - `Reggio Cal.` *(Casa compagna al mare)*: esclude `Asciugamano / telo`; `Ciabatte` solo in estate (`T max ≥ 25°C`); attiva `Crema solare` se `T max ≥ 25°C`.
  - `Altro`: include `Asciugamano / telo` e `Ciabatte`.
- **Mezzo `Aereo mano`:** aggiunge `Sacchetto zip liquidi ≤ 100 ml` in `Beauty & Salute` e applica il tag **`[Ingombro]`** a `Stirella a vapore` e `Cuscino reflusso` (senza escluderli automaticamente).

### 4.2 Tabella Completa Catalogo e Condizioni
| Categoria | Voce (`id`) | Condizione di Inclusione | Quantità | Cap Lavatrice | Tag / Note |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Documenti & Tasca | Documenti (CI, patente, TS) (`documenti`) | Sempre | `×1` | — | — |
| Documenti & Tasca | Passaporto / doc. extra (`passaporto`) | `abroad = true` | `×1` | — | — |
| Documenti & Tasca | Portafoglio (`portafoglio`) | Sempre | `×1` | — | — |
| Documenti & Tasca | Chiavi casa Milano (`chiavi_milano`) | Sempre | `×1` | — | — |
| Documenti & Tasca | Chiavi casa Verona (`chiavi_verona`) | `place == "verona"` | `×1` | — | — |
| Documenti & Tasca | Occhiali da vista / sole (`occhiali`) | Sempre | `×1` | — | — |
| Documenti & Tasca | Borraccia (`borraccia`) | Sempre | `×1` | — | — |
| Documenti & Tasca | Tappi orecchie / mascherina (`tappi_mascherina`) | Sempre | `×1` | — | — |
| Abbigliamento | Calze (`calze`) | Sempre | `days + 2` | `8` | — |
| Abbigliamento | Mutande (`mutande`) | Sempre | `days + 2` | `8` | — |
| Abbigliamento | Canottiera (`canottiera`) | `15 <= tMax <= 25` | `days + 2` | `8` | Mezze stagioni |
| Abbigliamento | Canottiera di lana (`canottiera_lana`) | `tMax < 15` | `days + 2` | `8` | Sostituisce la normale |
| Abbigliamento | Pantaloni / jeans (`pantaloni`) | Sempre | `min(3, ceil(days / 3))` | `3` | Max `3` |
| Abbigliamento | Maglie / t-shirt (`maglie_tshirt`) | `tMax > 20` | `ceil(days * 1.5)` | `8` | Estate / fine estate |
| Abbigliamento | Camicie manica lunga (`camicie_ml`) | `tMax <= 20` | `ceil(days * 1.3)` | `8` | Resto dell'anno |
| Abbigliamento | Felpa / maglione (`felpa`) | `tMin < 20` | `min(4, ceil(days / 2.5))` | `4` | Obbligatoria se `T min < 20°`, max `4` |
| Abbigliamento | Piumino (`piumino`) | `tMax < 15` | `×1` | — | — |
| Abbigliamento | Giacca leggera / guscio (`giacca_guscio`) | `rain \|\| windCold \|\| (15 <= tMax < 25)` | `×1` | — | — |
| Abbigliamento | Ombrello pieghevole (`ombrello`) | `rain` | `×1` | — | — |
| Abbigliamento | Pigiama (`pigiama`) | Sempre | `×1` | — | — |
| Abbigliamento | Cappello (`cappello`) | `tMin <= 10 \|\| (sun && tMax >= 25)` | `×1` | — | Etichetta dinamica `(invernale)` / `(estivo)` |
| Abbigliamento | Guanti (`guanti`) | `tMin <= 10` | `×1` | — | — |
| Abbigliamento | Ciabatte casa / doccia (`ciabatte`) | `place == "altro" \|\| tMax >= 25` | `×1` | — | A Verona/Reggio solo estate |
| Abbigliamento | Scarpe normali (`scarpe_normali`) | Sempre | `×1` | — | — |
| Abbigliamento | Scarpe pioggia (`scarpe_pioggia`) | `rain` | `×1` | — | — |
| Abbigliamento | Scarpe comode / sportive (`scarpe_sportive`) | `beachSport` | `×1` | — | — |
| Abbigliamento | Costumi (`costumi`) | `beachSport` | `days >= 3 ? 2 : 1` | — | — |
| Abbigliamento | Asciugamano / telo (`asciugamano`) | `place == "altro"` | `×1` | — | Escluso a Verona e Reggio Cal. |
| Abbigliamento | Sacchetto biancheria sporca (`sacchetto_biancheria`) | Sempre | `×1` | — | — |
| Abbigliamento | Sacca scarpe (`sacca_scarpe`) | Sempre | `×1` | — | — |
| Elegante / Lavoro | Completo cene aziendali (`completo`) | `workEvent` | `×1` | — | — |
| Elegante / Lavoro | Camicia elegante (`camicia_elegante`) | `workEvent` | *(nessun numero)* | — | Scelta manuale |
| Elegante / Lavoro | Cintura elegante (`cintura_elegante`) | `workEvent` | `×1` | — | — |
| Elegante / Lavoro | Calze eleganti (`calze_eleganti`) | `workEvent` | `×1` | — | — |
| Elegante / Lavoro | Scarpe eleganti (`scarpe_eleganti`) | `workEvent` | `×1` | — | — |
| Elegante / Lavoro | Cravatta / gruccia / pochette (`cravatta_gruccia`) | `workEvent` | `×1` | — | — |
| Elegante / Lavoro | Stirella a vapore (`stirella`) | `workEvent` | `×1` | — | `bulky_carryon: true` |
| Beauty & Salute | Medicine / farmaci abituali (`medicine`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Olio capelli (`olio_capelli`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Spazzolino + dentifricio (`spazzolino`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Deodorante (`deodorante`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Rasoio / regolabarba (`rasoio`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Tagliaunghie (`tagliaunghie`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Antidolorifico (`antidolorifico`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Cerotti (`cerotti`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Fazzoletti (`fazzoletti`) | Sempre | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Crema solare (`crema_solare`) | `beachSport \|\| (sun && tMax >= 25) \|\| (place == "reggio" && tMax >= 25)` | `×1` | — | Sottolista espandibile |
| Beauty & Salute | Sacchetto zip liquidi ≤ 100 ml (`sacchetto_liquidi`) | `transport == "aereo_mano"` | `×1` | — | Avviso sicurezza aeroporto |
| Salute / Comfort | Cuscino per il reflusso (`cuscino_reflusso`) | `(place == "verona" \|\| place == "reggio") && days >= 5` | `×1` | — | `bulky_carryon: true` |
| Salute / Comfort | Cuscino da collo (`cuscino_collo`) | Sempre | `×1` | — | — |
| Tech & Foto/Video | Caricabatterie multiplo (`caricatore_multiplo`) | `days >= 3 \|\| workPc` | `×1` | — | Sostituisce il singolo |
| Tech & Foto/Video | Caricabatteria singolo (`caricatore_singolo`) | `days < 3 && !workPc` | `×1` | — | Solo soggiorni brevi senza PC |
| Tech & Foto/Video | Cavi (USB-C, ecc.) (`cavi_usb`) | Sempre | `×1` | — | Separati dal caricatore |
| Tech & Foto/Video | Carica orologio (`carica_orologio`) | Sempre | `×1` | — | — |
| Tech & Foto/Video | Powerbank (`powerbank`) | Sempre | `×1` | — | — |
| Tech & Foto/Video | Cuffie / auricolari (`cuffie`) | Sempre | `×1` | — | — |
| Tech & Foto/Video | Adattatore presa (`adattatore_presa`) | `abroad` | `×1` | — | — |
| Tech & Foto/Video | E-reader / reTerminal Sticky (+ cavo) (`ereader_sticky`) | Sempre | `×1` | — | — |
| Tech & Foto/Video | Dell + alimentatore + mouse (`dell_kit`) | `workPc` | `×1` | — | Attiva anche caricatore multiplo |
| Tech & Foto/Video | Videocamera (`videocamera`) | Sempre | `×1` | — | Principale uso mare |
| Tech & Foto/Video | Fotocamera istantanea (`fotocamera_istantanea`) | Sempre | `×1` | — | Senza pellicole |

**Sezione finale `Prima di uscire di casa` (sempre presente):**
1. Spazzatura buttata (`exit_spazzatura`)
2. Finestre chiuse (`exit_finestre`)
3. Gas / acqua / riscaldamento controllati (`exit_utenze`)
4. Frigo controllato (`exit_frigo`)
5. Caricabatterie staccati (`exit_caricatori`)

---

## 5. Formato Dati su MicroSD (Separazione Catalogo / Stato)

### 5.1 Catalogo Editabile: `/viaggiatore/viaggiatore_catalog.json`
```json
{
  "version": 1,
  "places": {
    "verona": { "label": "Verona", "defaultWasher": true },
    "reggio": { "label": "Reggio Cal.", "defaultWasher": true },
    "altro":  { "label": "Altro", "defaultWasher": false }
  },
  "items": [
    {
      "id": "calze",
      "category": "abbigliamento",
      "label": "Calze",
      "qty": { "type": "days_plus", "value": 2, "washerCap": 8 },
      "rule": { "always": true }
    },
    {
      "id": "maglie_tshirt",
      "category": "abbigliamento",
      "label": "Maglie / t-shirt",
      "qty": { "type": "days_mul", "factor": 1.5, "round": "ceil", "washerCap": 8 },
      "rule": { "tMaxGt": 20 }
    },
    {
      "id": "camicia_elegante",
      "category": "elegante",
      "label": "Camicia elegante",
      "qty": { "type": "none" },
      "rule": { "workEvent": true }
    },
    {
      "id": "cuscino_reflusso",
      "category": "comfort",
      "label": "Cuscino per il reflusso",
      "qty": { "type": "fixed", "value": 1 },
      "bulkyCarryOn": true,
      "rule": { "placeIn": ["verona", "reggio"], "daysGte": 5 }
    }
  ],
  "exitChecklist": [
    { "id": "exit_spazzatura", "label": "Spazzatura buttata" },
    { "id": "exit_finestre", "label": "Finestre chiuse" },
    { "id": "exit_utenze", "label": "Gas / acqua / riscaldamento" },
    { "id": "exit_frigo", "label": "Frigo controllato" },
    { "id": "exit_caricatori", "label": "Caricabatterie staccati" }
  ]
}
```

### 5.2 Stato Persistente del Viaggio: `/.crosspoint/viaggiatore_state.json`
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
    "beachSport": false,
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

- **Nota sicurezza memoria ESP32:** in C++ caricare il JSON con buffer allocato via `makeUniqueNoThrow<uint8_t[]>()` (mai `new` nudo), leggere/scrivere sempre tramite `HalStorage` / `HalFile` (mutex `storageMutex`), evitando `std::string` negli hot path di rendering.

---

## 6. Budget di Refresh E-Ink (`SSD2677`) & Mappa File Reali

### Strategia Refresh
- **Tap checkbox / toggle singolo / cambio numero (`−/+`):** `FAST_REFRESH` mirato sulla sola riga/controllo aggiornato (il pulsante porta in Schermata 1 può aggiornarsi insieme al numero).
- **Cambio schermata (`Schermata 1 ↔ 2`), espansione `Beauty`, `Solo mancanti`, conferma `Reset` e click breve `POWER` in Schermata 2:** `FULL_REFRESH` pulito per azzerare ghosting.
- **Soglia automatica anti-ghosting:** `FULL_REFRESH` dopo `12` `FAST_REFRESH` consecutivi.

### Mappa File Reali per l'Implementazione C++ (futura fase PC locale)
| Componente | File Reali nel Repository | Azione Prevista (Agente Locale) |
| :--- | :--- | :--- |
| **Nuovo modulo app** | `src/apps_local/viaggiatore/` (`ViaggiatoreActivity.h/.cpp`, `ViaggiatoreCore.h`, `ViaggiatoreCatalog.h`, `ViaggiatoreState.h`) | Nuova Activity registrata in **`Applicazioni`**. Logica pura delle formule/condizioni separata dalla UI per test host. |
| **Registrazione nel menu `Applicazioni`** | `src/apps_local/Shelf.cpp`, `src/apps_local/ShelfScreen.cpp` | Esporre **`VIAGGIATORE`** solo nel sotto-menu `Applicazioni`. |
| **Standby 5 min dedicato** | `src/activities/boot_sleep/SleepActivity.cpp` | Delegare al renderer dell'Activity attiva la schermata **`VIAGGIATORE — Standby`** con riga di stato discreta (spegnimento manuale resta sempre `/sleep.bmp`). |
| **Dati su MicroSD** | `/viaggiatore/viaggiatore_catalog.json` + `/.crosspoint/viaggiatore_state.json` | Lettura/scrittura serializzata tramite `HalStorage` / `HalFile`. In assenza del file catalogo su SD, creare fallback minimo iniziale da `constexpr` o avviso chiaro a schermo. |

---

## 7. Criteri di Verifica

1. **Prototipo HTML (`my_mod/prototypes/viaggio.html`):**
   - Verificare che tutta la Schermata 1 entri nitidamente in `480×800` senza overflow né invasione dei `60 px` inferiori.
   - Verificare tutti i 4 scenari automatici:
     - `3 gg · Verona · 20–30° · Sole · Treno`: `Lavatrice=Sì`, `Chiavi Verona`, no `Asciugamano`, `Ciabatte=Sì`, `Maglie ×5`, `Calze ×5`, `Mutande ×5`, `Caricabatterie multiplo`, no `Cuscino reflusso`.
     - `7 gg · Reggio Cal. · 25–35° · Sole · Aereo mano · Mare`: cap lavatrice `8`, `Sacchetto liquidi`, `Crema solare`, `Costumi ×2`, `Cuscino reflusso [Ingombro]`, no `Canottiera`, no `Asciugamano`, `Ciabatte=Sì`.
     - `2 gg · Altro · 0–10° · Pioggia · Treno · Evento + PC · Estero`: `Canottiera di lana`, `Piumino`, `Guanti`, `Cappello (invernale)`, `Scarpe pioggia`, `Ombrello`, `Completo`, `Camicia elegante` *(senza numero)*, `Stirella a vapore`, `Dell + alimentatore + mouse`, `Caricabatterie multiplo` (forzato da PC anche con `2 gg`!), `Passaporto`, `Adattatore presa`, `Asciugamano=Sì`.
     - Assenza assoluta di `sciarpa`, `profumo`, `burrocacao`, `crema mani`, `pellicole`.
   - Verificare pressione lunga (`~600 ms`) → sposta in `Esclusi` come `Rimosso`; 1 tap in `Esclusi` → recupera come `Extra`.
   - Verificare `POWER` breve su Schermata 1 (Reset variabili con conferma 1-tap), `POWER` breve su Schermata 2 (`FULL_REFRESH`), `UP/DOWN` (inattivi su Schermata 1, paginazione su Schermata 2), `Reset` Schermata 2 (`Solo spunte` vs `Nuovo viaggio`) e `Standby 5 min` (`VIAGGIATORE — Standby`).
2. **Implementazione C++ (`pio run -e sticky` su PC locale):**
   - Unit test host delle formule e del parser JSON su tutti gli scenari sopra.
   - Test hardware reale `SSD2677` (nitidezza 1-bit senza frontlight, `FAST_REFRESH` su tap checkbox, pressione lunga `GT911` senza conflitto con tap/swipe, Wake Guard `GPIO4` 3s silenzioso, Standby 5 min e persistenza `viaggiatore_state.json`).
