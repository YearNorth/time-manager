# TimeManager · guida utente

TimeManager mette in OBS Studio i timer di un evento: il tempo del relatore sul monitor di palco, un countdown sullo streaming, l'ora, e i messaggi al relatore. Si preparano i **timer**, si sceglie l'aspetto con gli **stili**, e in diretta si va in onda con **TAKE** e **Clear**. Tutto avviene dentro OBS: niente browser source, niente applicazioni esterne, niente connessione necessaria.

TimeManager è gratuito e open source (GPL-2.0-or-later). Sostegno facoltativo su [yearnorth.com](https://yearnorth.com/it/time-manager#get-plugin) o [Buy Me a Coffee](https://buymeacoffee.com/yearnorth).

## 1. Requisiti

- OBS Studio **33.0.1**.
- macOS 13 o successivo su **Apple Silicon**, con OBS arm64.
- Windows 10/11 **x64**, oppure Windows ARM con OBS ARM64 nativo (pacchetto `Windows-arm64`) o con OBS x64 in emulazione (pacchetto `Windows-x64`).

## 2. Installazione e aggiornamento

Chiudi OBS prima di installare o aggiornare.

**macOS**: estrai `TimeManager-<versione>-macOS-arm64.zip` e copia `time-manager.plugin` in `~/Library/Application Support/obs-studio/plugins/` (nel Finder: Vai → Vai alla cartella…). Il pacchetto non è notarizzato da Apple: se macOS lo blocca, in **Impostazioni di Sistema → Privacy e sicurezza** scegli **Apri comunque**, oppure nel Terminale `xattr -cr ~/Library/Application\ Support/obs-studio/plugins/time-manager.plugin`.

**Windows**: estrai lo zip e copia la cartella `time-manager` in `C:\ProgramData\obs-studio\plugins\`. Deve esistere `C:\ProgramData\obs-studio\plugins\time-manager\bin\64bit\time-manager.dll`. Con OBS portable usa la cartella `plugins` nella radice di OBS.

Per aggiornare sostituisci il plugin con la nuova versione. Timer, stili e messaggio sono salvati nella collezione di scene e restano.

Riavvia OBS: in **Pannelli → TimeManager** trovi il pannello. Il pulsante **i** mostra la versione.

## 3. Il primo timer in due minuti

1. Nella scena del monitor del relatore (o dello streaming) aggiungi la sorgente **TimeManager** (Fonti → + → TimeManager). Mettila sopra le altre fonti: è grande quanto la tela ed è trasparente dove non disegna niente.
2. Nel pannello c'è già un timer, «Intervento», da 5 minuti. Doppio clic per aprirlo nella **Scaletta** e cambiarne nome e durata.
3. Il timer selezionato ha il pallino arancione: è **pronto**.
4. Premi **TAKE**: il timer entra con la transizione di OBS, parte, e il pallino diventa rosso (**in onda**).
5. Premi **Clear** per toglierlo dall'onda.

## 4. Il pannello

Il pannello resta aperto durante tutto lo spettacolo.

![Il pannello TimeManager: il timer in onda (rosso), il prossimo pronto (arancione) e la riga del TAKE](images/timemanager-panel.png)

- **In alto a sinistra**, sul timer selezionato: **riporta all'inizio**, **−1** e **+1** (un minuto in meno o in più, anche prima di partire e mentre corre); poi il **fumetto** del Push Message (sezione 8).
- **In alto a destra**: Informazioni, **Scaletta** (i timer in una tabella, sezione 5) e **Stili** (l'editor, sezione 7).
- **L'elenco dei timer**: pallino rosso su quello in onda, arancione su quello pronto. Un timer partito ha un triangolo verde se corre e due barre arancioni se è in pausa. A destra il tempo, nel suo colore. Si trascina per riordinare; doppio clic apre la sua riga nella Scaletta; clic destro per modificarlo, duplicarlo o spostarlo, aggiungere un nuovo elemento, aprirlo nella Scaletta, eliminarlo o cambiarne la velocità (sezione 5). L'elenco può restare vuoto: allora il TAKE non ha niente da mandare in onda. Accanto al tempo, in arancione, la velocità quando non è quella normale (+10%).
- **La riga del TAKE**, l'ultima, serve solo a mandare in onda, ed è uguale in tutti i plugin YearNorth:
  - la **transizione del TAKE** (sezione 9);
  - **TAKE** (anche ⌘+Invio su Mac, Ctrl+Invio su Windows) manda in onda il timer selezionato e lo avvia; è spento quando il timer selezionato è già in onda così com'è;
  - **Avvia / Pausa** (triangolo o due barre), subito a destra del TAKE: avvia o ferma il tempo del timer **in onda**, come Continue in QuickOverlay agisce su ciò che è in onda; se niente è in onda, il timer selezionato;
  - **Clear** (la croce) lo toglie dall'onda;
  - sotto, una barra rossa sottile segue la transizione in corso.

**Pronto e in onda.** Selezionare un altro timer non cambia la sorgente: lo prepari mentre quello in onda continua, e lo mandi in onda con TAKE. Il timer tolto dall'onda continua a contare finché non lo metti in pausa.

**TAKE sul timer in onda.** Se cambi lo stile del timer in onda, TAKE lo rimanda in onda nel nuovo stile, con una transizione e senza farlo ripartire.

## 5. I timer e la Scaletta

**La Scaletta** (icona dell'elenco nel pannello) è la tabella dei timer dell'evento, una riga per intervento, come la Scaletta di QuickOverlay. Resta sopra OBS e si può tenere aperta durante lo spettacolo.

![La Scaletta dei timer](images/timemanager-rundown.png)

- Il **numero** si trascina per riordinare le righe.
- La **casella** seleziona la riga; quella nel titolo della colonna seleziona tutte le righe, o nessuna. Un valore dato a una riga selezionata (tipo, stile, durata, soglie, caselle, formato) vale per tutte le selezionate; il nome resta di ogni riga.
- Le celle si modificano sul posto: doppio clic e scrivi. La durata si scrive come 5 (minuti), 5:30 o 1:05:00; l'orario di fine come 14:30. Un valore non valido viene rifiutato e la cella torna com'era.
- Le celle che il tipo di timer non usa sono grigie.
- In alto: **nuovo timer** dopo la riga scelta, con il suo stile, ed **elimina** le righe selezionate (con conferma; anche l'ultimo). Clic destro per nuovo, duplica, sposta ed elimina.

Le modifiche valgono subito, anche per il timer in onda.

Le stesse impostazioni sono anche in una finestra, con il clic destro su un timer nel pannello → **Modifica…**:

- **Nome**: appare nella sorgente se lo stile mostra il nome.
- **Tipo**:
  - **Conto alla rovescia**: da una durata fino a zero;
  - **Cronometro**: da zero in avanti;
  - **Fino a un orario**: conto alla rovescia fino a un'ora del giorno, per esempio la fine di una sessione alle 14:30. Corre sempre, non si avvia né si ferma;
  - **Orologio**: l'ora attuale, con o senza secondi.
- **Stile**: come la sorgente mostra questo timer (sezione 7).
- **Durata** (conto alla rovescia): fino a 23:59:59.
- **Orario di fine** (fino a un orario): l'orario più vicino, entro dodici ore prima o dopo.
- **Avviso a** e **Fine a**: il tempo rimasto da cui il timer diventa ambra e rosso. Con 00:00 l'avviso non c'è, e il rosso arriva solo allo zero.
- **Oltre il tempo**: dopo lo zero continua a contare (-00:12), oppure si ferma a 00:00. Allo zero il timer è rosso in ogni caso.
- **Al TAKE**: avvia il timer quando va in onda (conto alla rovescia e cronometro). È attivo per i timer nuovi; toglilo se vuoi mandarlo in onda fermo e avviarlo a mano.
- **Formato**: automatico (05:00, e 1:05:00 da un'ora in su), minuti e secondi (65:00), oppure sempre ore, minuti e secondi.

Un conto alla rovescia mostra 05:00 finché non sono passati del tutto cinque minuti e arriva a 00:00 esattamente allo zero, come un timer da palco.

Cambiare durata, soglie o formato di un timer che corre non lo ferma: la nuova durata vale per il tempo già passato. Cambiare il tipo lo riporta all'inizio.

**Velocità.** Un intervento che sfora si può riportare nel suo tempo senza che il relatore veda scatti: clic destro su un conto alla rovescia o un cronometro → **Velocità**, da −20% a +25% a passi del 5%. A +10% un secondo mostrato dura 0,91 secondi reali: su dieci minuti che restano se ne recuperano circa 55. Quando cambia la velocità il tempo mostrato non salta, e la sorgente non mostra mai la velocità: la vede solo il pannello, in arancione accanto al tempo.

- La velocità torna normale con **Normale (100%)**, con l'hotkey o riportando il timer all'inizio. Un timer la conserva quando lo modifichi e dopo un riavvio di OBS.
- L'orologio e «fino a un orario» seguono sempre l'ora vera: non hanno velocità.
- Un cronometro accelerato non misura più la durata reale dell'intervento: il log di OBS scrive, a ogni cambio di velocità e al Clear, il tempo mostrato e quello reale.

## 6. La sorgente TimeManager

C'è un solo tipo di sorgente, **TimeManager**: mostra il timer in onda. Mettila in tutte le scene dove serve; tutte mostrano lo stesso timer, entrano ed escono con lo stesso TAKE e lo stesso Clear.

Nelle proprietà della sorgente (doppio clic) c'è **Stile**:

- **Follow Rundown** (predefinito): lo stile di ogni timer, come nelle versioni precedenti.
- **Uno degli stili**: questa sorgente mostra ogni timer in quello stile, qualunque timer vada in onda. Così lo stesso timer può essere grande sul monitor del relatore e piccolo nello streaming, con un solo TAKE.

Se lo stile scelto viene eliminato, la sorgente torna a mostrare lo stile di ogni timer e nelle proprietà compare «Stile eliminato».

È grande quanto la tela. Per un monitor del relatore la scena con la sorgente TimeManager va su quel monitor: con un proiettore di OBS (clic destro sulla scena → Proiettore a schermo intero) o con un'uscita di EasyMatrix.

## 7. Gli stili e il loro editor

![L'editor degli stili, con l'anteprima](images/timemanager-styles.png)

Uno stile dice **dove e come** la sorgente mostra quattro elementi:

- **Tempo**: il tempo del timer in onda, con il colore della sua fase;
- **Nome del timer**;
- **Messaggio**: il messaggio al relatore, quando è visibile;
- **Orologio**: l'ora attuale.

Ogni timer ha il suo stile. Gli stili pronti sono **Relatore** (tempo grande al centro, nome sopra, messaggio sotto, orologio nell'angolo: per il monitor di palco) e **Angolo** (tempo e nome piccoli in basso a destra, messaggio in basso a sinistra: per lo streaming).

**L'editor** (icona dei livelli nel pannello) non è modale: puoi tenerlo aperto accanto al pannello durante lo spettacolo.

- In alto: lo stile da modificare, **+** per crearne uno nuovo (copia di quello scelto), il cestino per eliminarlo (i timer che lo usano passano al primo stile), e il nome.
- **Elementi**: la casella mostra o nasconde l'elemento. Per l'elemento scelto: posizione, riquadro, carattere, dimensione, grassetto, allineamento e colore; il tempo ha anche i colori dell'avviso, della fine e di oltre il tempo; l'orologio può mostrare i secondi.
- **Anteprima**: disegnata da OBS come la messa in onda, con il timer selezionato e un messaggio d'esempio. Clic per scegliere un elemento, trascina per spostarlo, l'angolo in basso a destra per ridimensionarlo, frecce per 1 pixel (Maiusc: 10).

Le posizioni sono in pixel di uno stile 1920 × 1080 e vengono scalate sulla tela di OBS. Il testo sta nel suo riquadro: centrato in altezza, allineato a sinistra, al centro o a destra, e ridotto se è più lungo del riquadro, mai ingrandito.

Ogni modifica vale subito, anche per ciò che è in onda.

## 8. Push Message: il messaggio al relatore

Il **fumetto** in alto nel pannello apre un piccolo riquadro con la casella del messaggio e l'**occhio** (lo stesso di OBS per la visibilità delle fonti). Scrivi e premi **Invio** o l'occhio: il messaggio compare con una dissolvenza dove lo stile del timer in onda lo mette. Il riquadro si chiude con Esc o con un clic altrove; il fumetto resta rosso finché il messaggio è in onda, e il suo suggerimento mostra il testo. Per toglierlo riapri il fumetto e premi l'occhio, oppure usa l'hotkey. Un messaggio vuoto non si mostra.

Il messaggio è uno solo per tutti i timer e resta anche cambiando timer.

## 9. Transizioni, FlyingLayers ed EasyMatrix

La transizione di TAKE e Clear si sceglie nell'elenco a sinistra del TAKE, come in QuickOverlay ed EasyMatrix:

- **Follow Program** (il valore iniziale): la stessa del Program, quella scelta nelle transizioni di OBS; se in OBS ne scegli un'altra, TimeManager la segue;
- oppure una delle **transizioni di OBS** (Dissolvenza, Taglio, FlyingLayers…), solo per TimeManager: il Program resta con la sua. Per esempio la scena in taglio e il timer in dissolvenza.

Si sceglie solo il tipo: la **durata** è sempre quella delle transizioni di OBS. TimeManager usa una copia privata della transizione, con le sue impostazioni, e la segue se le cambi. Se in OBS la rinomini la scelta resta; se la elimini, TimeManager torna alla transizione del Program finché non la ricrei. La scelta si salva con la collezione di scene. Se una transizione non si può copiare, usa una Dissolvenza.

Con **FlyingLayers**, tra due timer con lo **stesso stile** il messaggio e l'orologio restano fermi, mentre nome e tempo escono ed entrano con gli effetti di FlyingLayers. Tra stili diversi tutti gli elementi escono ed entrano.

Con **EasyMatrix** il timer va solo sulle uscite la cui scena contiene la sorgente TimeManager: per esempio sul monitor del relatore, ma non sul LED wall. TimeManager offre a EasyMatrix anche un'interfaccia per includere un timer nei suoi preset e mandarlo in onda con il TAKE delle uscite ([INTEGRATION.md](INTEGRATION.md)): la usa EasyMatrix 2.2.0 o successivo. Senza EasyMatrix, TimeManager funziona da solo.

## 10. Hotkey

In **Impostazioni → Tasti di scelta rapida** trovi «TimeManager: TAKE», «Clear», «avvia o pausa», «riporta all'inizio», «+1 minuto», «-1 minuto», «timer successivo», «timer precedente», «mostra o nascondi il messaggio», «più veloce del 5%», «più lento del 5%» e «velocità normale». «Avvia o pausa» e le tre della velocità agiscono sul timer in onda, come il pulsante accanto al TAKE; le altre, tranne TAKE e Clear, sul timer selezionato. Si salvano con la collezione di scene; con uno Stream Deck si usano attraverso le hotkey di OBS.

**Comandi da remoto (obs-websocket).** Bitfocus Companion, uno script o un pannello di controllo possono comandare TimeManager attraverso **obs-websocket**, che arriva con OBS (Strumenti → Impostazioni del server WebSocket): selezionare un timer, TAKE, Clear, avvio, pausa, ritorno all'inizio, minuti, velocità e messaggio, e leggere che cosa è pronto e in onda. Le richieste e l'evento sono in [INTEGRATION.md](INTEGRATION.md). **Chi ha la password di obs-websocket può mandare in onda i timer e inviare messaggi al relatore**: custodisci la password e usa obs-websocket solo su una rete fidata. Con il server WebSocket spento non arriva niente dall'esterno.

## 11. Dove sono i dati

Timer, stili, messaggio, timer in onda e hotkey sono salvati **nella collezione di scene di OBS**, subito dopo ogni modifica. Un timer che corre è salvato con il tempo che mostra, la sua velocità e l'ora: se OBS si chiude o si blocca, alla riapertura il timer è ancora in corso e mostra il tempo giusto. Per fare un backup esporta la collezione (Collezione di scene → Esporta).

Le azioni (TAKE, Clear, avvio, pausa, ±1 minuto, messaggio) sono scritte nel log di OBS con il prefisso `[time-manager]`.

## 12. Disinstallazione

Chiudi OBS e cancella `time-manager.plugin` (macOS) o la cartella `time-manager` in `plugins` (Windows). I dati restano nella collezione di scene e tornano se reinstalli il plugin.

## 13. Limiti della versione 1.2.0

- Un solo timer in onda alla volta.
- Tra due stili diversi gli elementi non volano da una posizione all'altra: escono ed entrano.
- Nessun controllo dal telefono proprio: si usano pannello, hotkey o un comando da remoto via obs-websocket (sezione 10).
- I timer nei preset di EasyMatrix richiedono EasyMatrix 2.2.0 o successivo (sezione 9). Nessun collegamento con MultiMonitor.
- Le durate arrivano a 23:59:59; «Fino a un orario» usa solo l'ora del giorno, non la data.
- I testi sono disegnati da TimeManager con i caratteri installati nel sistema: lo stesso carattere può apparire leggermente diverso tra macOS e Windows.

## 14. Supporto

Scrivi a info@yearnorth.com, allegando il log di OBS (Aiuto → File di log → Carica il file di log attuale) e la versione di TimeManager.

YearNorth non è affiliato a OBS Studio. OBS e i relativi marchi appartengono ai rispettivi titolari.
