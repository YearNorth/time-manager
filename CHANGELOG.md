# Changelog

## Non pubblicato / Unreleased

- **Informazioni** uguale in tutti i plugin YearNorth: marchio Y→N↑ e «by YearNorth», «Sviluppato da Giordano Fiacchini», licenza e versione provata di OBS, link ai sorgenti, pulsanti Offrimi un caffè, Pagina del plugin e Chiudi. Copyright di YearNorth.
- **Conferme** come in EasyMatrix: il pulsante dice cosa fa (**Elimina**) e **Annulla** è quello predefinito; le voci di menu che chiedono conferma finiscono con «…».
- Spazi e pulsanti come nel resto della suite: editor degli stili e finestra del timer con margini di 10 px; il pulsante con il focus non cambia aspetto con il tema di OBS.

---

- **About** is the same in every YearNorth plugin: Y→N↑ mark and "by YearNorth", "Developed by Giordano Fiacchini", licence and tested OBS version, source link, Buy me a coffee, Plugin page and Close buttons. Copyright YearNorth.
- **Confirmations** as in EasyMatrix: the button says what it does (**Delete**) and **Cancel** is the default; menu items that ask first end in "…".
- Spacing and buttons as in the rest of the suite: the style editor and the timer window with 10 px margins; the focused button no longer changes look with the OBS theme.

## 0.1.0 — 27 novembre 2026 · Prima versione / First release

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
