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
2. Nel pannello c'è già un timer, «Intervento», da 5 minuti. Doppio clic per cambiarne nome e durata.
3. Il timer selezionato ha il pallino arancione: è **pronto**.
4. Premi **TAKE**: il timer entra con la transizione di OBS, parte, e il pallino diventa rosso (**in onda**).
5. Premi **Clear** per toglierlo dall'onda.

## 4. Il pannello

Il pannello resta aperto durante tutto lo spettacolo.

- **In alto a destra**: Informazioni, Stili (l'editor), Nuovo timer, Modifica, Elimina.
- **L'elenco dei timer**: pallino rosso su quello in onda, arancione su quello pronto. Un timer partito ha un triangolo verde se corre e due barre arancioni se è in pausa. A destra il tempo, nel suo colore. Si trascina per riordinare; doppio clic per modificare; clic destro per modificare, duplicare, spostare o eliminare.
- **Il tempo grande** è quello del timer selezionato.
- **I comandi** agiscono sul timer selezionato:
  - **Riporta all'inizio**;
  - **−1** e **+1**: un minuto in meno o in più (anche prima di partire, e anche mentre corre);
  - **Avvia / Pausa**.
- **TAKE** (anche ⌘+Invio su Mac, Ctrl+Invio su Windows) manda in onda il timer selezionato e lo avvia; **Clear** (la croce) lo toglie dall'onda. TAKE è spento quando il timer selezionato è già in onda così com'è.
- **Messaggio al relatore**: in fondo al pannello (sezione 8).

**Pronto e in onda.** Selezionare un altro timer non cambia la sorgente: lo prepari mentre quello in onda continua, e lo mandi in onda con TAKE. Il timer tolto dall'onda continua a contare finché non lo metti in pausa.

**TAKE sul timer in onda.** Se cambi lo stile del timer in onda, TAKE lo rimanda in onda nel nuovo stile, con una transizione e senza farlo ripartire.

## 5. I timer

Nuovo timer (**+**) o Modifica: una finestra con le impostazioni del timer.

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

## 6. La sorgente TimeManager

C'è un solo tipo di sorgente, **TimeManager**, senza impostazioni: mostra il timer in onda, nel suo stile. Mettila in tutte le scene dove serve; tutte mostrano lo stesso timer.

È grande quanto la tela. Per un monitor del relatore la scena con la sorgente TimeManager va su quel monitor: con un proiettore di OBS (clic destro sulla scena → Proiettore a schermo intero) o con un'uscita di EasyMatrix.

## 7. Gli stili e il loro editor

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

## 8. Il messaggio al relatore

In fondo al pannello scrivi il messaggio e premi **Invio** o **Mostra**: compare con una dissolvenza dove lo stile del timer in onda mette il messaggio. Il pulsante diventa rosso, **Nascondi**, e un clic lo fa sparire. Un messaggio vuoto non si mostra.

Il messaggio è uno solo per tutti i timer e resta anche cambiando timer.

## 9. Transizioni, FlyingLayers ed EasyMatrix

La transizione di TAKE e Clear è una copia privata di quella **scelta nelle transizioni di OBS** (Dissolvenza, Taglio, FlyingLayers…), con le sue impostazioni e la sua **durata**. Se in OBS scegli un'altra transizione o ne cambi le impostazioni, TimeManager la segue. Se una transizione non si può copiare, usa una Dissolvenza.

Con **FlyingLayers**, tra due timer con lo **stesso stile** il messaggio e l'orologio restano fermi, mentre nome e tempo escono ed entrano con gli effetti di FlyingLayers. Tra stili diversi tutti gli elementi escono ed entrano.

Con **EasyMatrix** il timer va solo sulle uscite la cui scena contiene la sorgente TimeManager: per esempio sul monitor del relatore, ma non sul LED wall.

## 10. Hotkey

In **Impostazioni → Tasti di scelta rapida** trovi «TimeManager: TAKE», «Clear», «avvia o pausa», «riporta all'inizio», «+1 minuto», «-1 minuto», «timer successivo», «timer precedente» e «mostra o nascondi il messaggio». Tutte tranne TAKE e Clear agiscono sul timer selezionato. Si salvano con la collezione di scene; con uno Stream Deck si usano attraverso le hotkey di OBS.

## 11. Dove sono i dati

Timer, stili, messaggio, timer in onda e hotkey sono salvati **nella collezione di scene di OBS**, subito dopo ogni modifica. Un timer che corre è salvato come l'ora in cui è partito: se OBS si chiude o si blocca, alla riapertura il timer è ancora in corso e mostra il tempo giusto. Per fare un backup esporta la collezione (Collezione di scene → Esporta).

Le azioni (TAKE, Clear, avvio, pausa, ±1 minuto, messaggio) sono scritte nel log di OBS con il prefisso `[time-manager]`.

## 12. Disinstallazione

Chiudi OBS e cancella `time-manager.plugin` (macOS) o la cartella `time-manager` in `plugins` (Windows). I dati restano nella collezione di scene e tornano se reinstalli il plugin.

## 13. Limiti della versione 0.1.0

- Un solo timer in onda alla volta.
- Tra due stili diversi gli elementi non volano da una posizione all'altra: escono ed entrano.
- Nessun comando via obs-websocket né controllo dal telefono: si usano pannello e hotkey.
- Nessun collegamento con EasyMatrix (un preset che avvia un timer) né con MultiMonitor.
- Le durate arrivano a 23:59:59; «Fino a un orario» usa solo l'ora del giorno, non la data.
- I testi sono disegnati da TimeManager con i caratteri installati nel sistema: lo stesso carattere può apparire leggermente diverso tra macOS e Windows.

## 14. Supporto

Scrivi a info@yearnorth.com, allegando il log di OBS (Aiuto → File di log → Carica il file di log attuale) e la versione di TimeManager.

YearNorth non è affiliato a OBS Studio. OBS e i relativi marchi appartengono ai rispettivi titolari.
