# Changelog

## 1.2.2 — 15 dicembre 2026 · Correzioni / Fixes

- **Un comando da remoto che risponde `busy` non viene più eseguito dopo.** Se l'interfaccia di OBS restava occupata più di 2 secondi (per esempio mentre carica una collezione di scene), la richiesta rispondeva `busy`, «non è stato fatto niente», ma il comando partiva lo stesso appena OBS si liberava: ripremuto il pulsante in Companion, partiva due volte. Con `Adjust` +1 minuto si aggiungevano 2 minuti. Ora un comando che ha risposto `busy` o `not-available` non viene mai eseguito, come dice `docs/INTEGRATION.md`.
- Provato con un programma di prova sul codice stesso (OBS occupato 3 secondi: risposta `busy` e nessun comando eseguito; OBS libero: eseguito una volta); il caso `busy` non è provato in OBS.

---

- **A remote command that answers `busy` is no longer carried out afterwards.** When OBS's interface stayed busy for more than 2 seconds (for example while loading a scene collection), the request answered `busy`, "nothing was done", but the command still ran as soon as OBS was free: pressed again in Companion, it ran twice. With `Adjust` +1 minute, 2 minutes were added. Now a command that answered `busy` or `not-available` never runs, as `docs/INTEGRATION.md` says.
- Tried with a test program on the code itself (OBS busy for 3 seconds: `busy` and no command run; OBS free: run once); the `busy` case is not tried in OBS.

## 1.2.1 — 15 dicembre 2026 · Correzioni / Fixes

- **Una collezione di scene nuova parte vuota**: prima ereditava i timer, i messaggi e le hotkey della collezione aperta prima, con lo stesso timer in onda. Per una collezione nuova OBS non chiede ai plugin di caricare niente, ma la salva subito, e TimeManager ci scriveva i timer che aveva ancora in memoria. Ora, quando OBS chiude una collezione, TimeManager torna al timer predefinito e libera le hotkey; una collezione che ha i suoi timer li ritrova come prima.
- **Meno lavoro a ogni secondo**: un timer ridisegna il suo testo solo mentre è mostrato. Prima, a ogni cambio di secondo, venivano ridisegnati insieme anche i timer pronti e non in onda di ogni canale; a 4K costava fino a 1,5 ms per testo nello stesso fotogramma.
- Il fumetto **Push Message** e l'occhio nella sua finestra sono rossi solo quando il messaggio è davvero in onda. Prima erano pulsanti a due stati, e uno strumento di accessibilità (per esempio VoiceOver) poteva farli diventare rossi senza mandare in onda il messaggio.
- Provato in OBS sul Mac: TAKE fluidi con Dissolvenza da 1,5 s, nessun fotogramma saltato, comandi da remoto 42 controlli su 42. I pacchetti Windows hanno solo la verifica statica. Le collezioni esistenti restano valide.

---

- **A new scene collection starts empty**: before, it inherited the timers, message and hotkeys of the collection open before, with the same timer on air. For a new collection OBS asks the plugins to load nothing, but saves it at once, and TimeManager wrote into it the timers it still had in memory. Now, when OBS closes a collection, TimeManager goes back to the default timer and frees the hotkeys; a collection with timers of its own gets them back as before.
- **Less work every second**: a timer draws its text only while it is shown. Before, at every new second, the ready timers not on air of every channel were drawn as well, all together; at 4K that cost up to 1.5 ms per text in the same frame.
- The **Push Message** bubble and the eye in its window are red only when the message is really on air. Before, they were two-state buttons, and an accessibility tool (VoiceOver, for example) could turn them red without putting the message on air.
- Tried in OBS on the Mac: smooth TAKEs with a 1.5 s Fade, no frame skipped, remote commands 42 checks out of 42. The Windows packages have only the static check. Existing collections stay valid.

## 1.2.0 — 4 dicembre 2026 · Stile nella sorgente / Style in the source

- **Stile nelle proprietà della sorgente**: «Follow Rundown» (predefinito, come prima) oppure uno degli stili. Una sorgente con uno stile mostra ogni timer in quello stile: lo stesso timer può essere grande sul monitor del relatore e piccolo nello streaming, con un solo TAKE. Ogni stile scelto da una sorgente ha un suo canale, mosso dallo stesso TAKE e dallo stesso Clear; se lo stile viene eliminato la sorgente torna allo stile di ogni timer.
- In inglese la tabella dei timer si chiama **Rundown** (prima «Scaletta»), come in QuickOverlay. L'italiano non cambia.
- Provato in OBS sul Mac; i pacchetti Windows hanno solo la verifica statica, non sono ancora provati su un PC.

---

- **Style in the source's properties**: "Follow Rundown" (default, as before) or one of the styles. A source with a style shows every timer in that style: the same timer can be large on the speaker's monitor and small in the stream, with one TAKE. Each style chosen by a source has a channel of its own, moved by the same TAKE and the same Clear; if the style is deleted the source goes back to each timer's own style.
- In English the timers' table is called **Rundown** (before, "Scaletta"), as in QuickOverlay. Italian does not change.
- Tried in OBS on the Mac; the Windows packages have only the static check, they are not tried on a PC yet.

## 1.1.1 — 3 dicembre 2026 · Correzione / Fix

- **Testi giusti in ogni installazione**: le parole del pannello, in italiano e in inglese, sono dentro il plugin, come in EasyMatrix. Prima OBS le leggeva dalla cartella `data` del plugin e, quando non la trovava accanto alla DLL che aveva caricato, il pannello mostrava le chiavi («TimeManager.DockTitle», «Dock.Take», «Timer.DefaultName») al posto dei testi. Con una lingua di OBS diversa dall'italiano e dall'inglese il pannello è in inglese, e ogni testo mancante in una lingua compare in inglese.

---

- **Right words in every install**: the panel's words, in Italian and English, are built into the plugin, as in EasyMatrix. Before, OBS read them from the plugin's `data` folder and, when it did not find it beside the DLL it had loaded, the panel showed the keys ("TimeManager.DockTitle", "Dock.Take", "Timer.DefaultName") instead of the words. With an OBS language other than Italian and English the panel is in English, and any word missing in a language shows in English.

## 1.1.0 — 3 dicembre 2026 · Comandi da remoto / Remote commands

- **Comandi da remoto via obs-websocket** (quello di OBS, nessuna porta nuova): il vendor `TimeManager` offre `GetVersion`, `GetState`, `Prepare`, `Take`, `Clear`, `Start`, `Pause`, `Reset`, `Adjust`, `SetRate` e `SetMessage`, e l'evento `StateChanged` con lo stato completo, al massimo uno ogni 100 ms. Ogni richiesta fa quello che fa il clic nel pannello. Dettagli in `docs/INTEGRATION.md`. Chi ha la password di obs-websocket può mandare in onda i timer.
- Lo stato (`time_manager_state`, `GetState`, `StateChanged`) porta anche il tempo di ogni timer (velocità, durata, tempo passato, ora di partenza della corsa, soglie), il messaggio e l'ora di OBS: un pannello remoto mostra il tempo senza chiedere di continuo. Interfaccia sempre alla versione 1.
- Senza obs-websocket, o con il suo server spento, TimeManager funziona come prima.
- Provato su un PC Windows x64 con OBS 33.0.1 (pannello e sorgente); i comandi da remoto non sono ancora provati su Windows, e il pacchetto Windows ARM64 non è provato su un PC.

---

- **Remote commands through obs-websocket** (OBS's own, no new port): the vendor `TimeManager` offers `GetVersion`, `GetState`, `Prepare`, `Take`, `Clear`, `Start`, `Pause`, `Reset`, `Adjust`, `SetRate` and `SetMessage`, and the event `StateChanged` with the whole state, at most one every 100 ms. Every request does what the click in the panel does. Details in `docs/INTEGRATION.md`. Whoever has the obs-websocket password can put timers on air.
- The state (`time_manager_state`, `GetState`, `StateChanged`) also carries each timer's time (speed, duration, time gone, start of the run, thresholds), the message and OBS's clock: a remote panel shows the time without asking all the time. The interface is still version 1.
- Without obs-websocket, or with its server off, TimeManager works as before.
- Tried on a Windows x64 PC with OBS 33.0.1 (panel and source); remote commands are not tried on Windows yet, and the Windows ARM64 package is not tried on a PC.

## 1.0.0 — 1 dicembre 2026 · Versione stabile / Stable release

- **Versione stabile**: le funzioni della 0.2.1, senza cambiamenti nel comportamento.
- Con **EasyMatrix 2.2.0** o successivo, un preset di EasyMatrix può includere un timer: il suo TAKE lo manda in onda e lo avvia, insieme alle uscite (`docs/INTEGRATION.md`).

---

- **Stable release**: the features of 0.2.1, with no change in behaviour.
- With **EasyMatrix 2.2.0** or later, an EasyMatrix preset can include a timer: its TAKE puts it on air and starts it, together with the outputs (`docs/INTEGRATION.md`).

## 0.2.1 — 1 dicembre 2026 · Correzione / Fix

- Si può eliminare anche l'ultimo timer: la scaletta può restare vuota. Prima il plugin teneva sempre almeno un timer, e una collezione salvata senza timer ne riceveva uno nuovo alla riapertura.
- Menu del clic destro sull'elenco del pannello riordinato come in QuickOverlay: Modifica…, Duplica, Sposta su, Sposta giù, Nuovo elemento…, Apri nella Scaletta; poi Elimina…; per ultima la Velocità.

---

- The last timer can be deleted too: the list may stay empty. Before, the plugin always kept at least one timer, and a collection saved without timers got a new one when opened again.
- The right-click menu of the panel's list reordered as in QuickOverlay: Edit…, Duplicate, Move up, Move down, New item…, Open in the Scaletta; then Delete…; the Speed last.

## 0.2.0 — 1 dicembre 2026 · Velocità / Speed

- **Velocità**: un intervento che sfora torna nel suo tempo senza scatti per il relatore. Clic destro su un conto alla rovescia o un cronometro → Velocità, da −20% a +25% a passi del 5%. La velocità si vede solo nel pannello, in arancione accanto al tempo; resta dopo una modifica e un riavvio di OBS, torna normale con il reset. Tre nuove hotkey sul timer in onda: più veloce, più lento, velocità normale. Il log di OBS scrive il tempo mostrato e quello reale. I progetti della 0.1.0 si leggono come prima.

---

- **Speed**: a talk running late goes back into its slot with no jump for the speaker. Right click on a countdown or a stopwatch → Speed, from −20% to +25% in steps of 5%. The speed shows only in the panel, in orange beside the time; it stays after an edit and a restart of OBS, and goes back to normal at reset. Three new hotkeys on the timer on air: faster, slower, normal speed. The OBS log writes the time shown and the real time run. Projects from 0.1.0 read as before.

## 0.1.0 — 30 novembre 2026 · Prima versione / First release

**TimeManager è gratuito e open source**, come EasyMatrix, FlyingLayers e QuickOverlay: i pacchetti si scaricano dalle release di [github.com/YearNorth/time-manager](https://github.com/YearNorth/time-manager), senza account né attivazione. Sostegno facoltativo su yearnorth.com o con Buy Me a Coffee.

- **Timer**: conto alla rovescia, cronometro, fino a un orario e orologio; avviso ambra, fine rossa, oltre il tempo (-00:12) o stop a 00:00; tre formati.
- **TAKE e Clear** con la riga del TAKE della suite: transizione del TAKE (Follow Program o una di OBS, solo il tipo; la durata è quella di OBS), TAKE, avvio e pausa del timer in onda, Clear e una barra che segue la transizione. Il timer selezionato è pronto, TAKE lo manda in onda e lo avvia (si può togliere per ogni timer).
- **Interfaccia per EasyMatrix** tramite il proc handler di OBS (`docs/INTEGRATION.md`): stato, prepara, manda in onda e togli per ID stabile, come QuickOverlay.
- **Una sola sorgente**, grande quanto la tela, che mostra il timer in onda nel suo stile.
- **Stili** con quattro elementi (tempo, nome del timer, messaggio, orologio), uno per timer; due pronti, Relatore e Angolo. **Editor** non modale con anteprima disegnata da OBS.
- **Scaletta** a tabella: una riga per intervento, modifiche sul posto, selezione multipla, righe da aggiungere, riordinare ed eliminare.
- **Push Message** al relatore, dal fumetto in alto nel pannello, che compare e scompare con una dissolvenza.
- Tempo dall'orologio di sistema monotono; timer, stili e timer in onda salvati nella collezione di scene, così un timer in corso riprende dal punto giusto dopo un riavvio di OBS.
- Hotkey di OBS; interfaccia in italiano e inglese.
- **Informazioni** (il pulsante «i» del pannello), come in tutti i plugin YearNorth: versione, licenza, versione provata di OBS, link ai sorgenti, Offrimi un caffè e Pagina del plugin.
- Prima di eliminare un timer o uno stile chiede conferma: il pulsante dice cosa fa (**Elimina**) e **Annulla** è quello predefinito.
- Aspetto della suite, come EasyMatrix e QuickOverlay: stessi colori, spazi, pulsanti e righe delle liste; il tema di OBS non cambia il pannello.

---

- **Timers**: countdown, stopwatch, until a time of day and clock; amber warning, red end, over time (-00:12) or stop at 00:00; three formats.
- **TAKE and Clear** with the suite's TAKE row: the TAKE's transition (Follow Program or one of OBS's, the kind only; the duration is OBS's), TAKE, start and pause of the timer on air, Clear and a bar following the transition. The selected timer is ready, TAKE puts it on air and starts it (this can be turned off per timer).
- **Interface for EasyMatrix** through OBS's proc handler (`docs/INTEGRATION.md`): state, prepare, take and clear by stable id, as QuickOverlay's.
- **One source**, as large as the canvas, showing the timer on air in its style.
- **Styles** with four elements (time, timer name, message, clock), one per timer; two presets, Speaker and Corner. Non-modal **editor** with a preview drawn by OBS.
- **Scaletta** as a table: one row per talk, edited in place, multiple selection, rows to add, reorder and delete.
- **Push Message** to the speaker, from the bubble at the top of the panel, fading in and out.
- Time from the system's monotonic clock; timers, styles and the timer on air saved in the scene collection, so a running timer picks up at the right time after OBS restarts.
- OBS hotkeys; Italian and English interface.
- **About** (the panel's "i" button), as in every YearNorth plugin: version, licence, tested OBS version, source link, Buy me a coffee and Plugin page.
- Deleting a timer or a style asks first: the button says what it does (**Delete**) and **Cancel** is the default.
- The suite's look, as EasyMatrix and QuickOverlay: the same colours, spacing, buttons and list rows; the OBS theme does not change the panel.
