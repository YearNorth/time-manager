# TimeManager per OBS Studio

[English](README.md)

Timer, countdown e orologi per gli eventi live, dentro OBS Studio: il tempo del relatore sul monitor di palco, un countdown sullo streaming, l'ora, e i messaggi al relatore, mandati in onda con **TAKE**.

- **Timer**: conto alla rovescia, cronometro, conto alla rovescia fino a un orario («fino alle 14:30») e orologio. Ambra all'avviso, rosso alla fine, e se vuoi continua a contare oltre il tempo (-00:12).
- **TAKE e Clear**: il timer selezionato è pronto; TAKE lo manda in onda con la transizione scelta in OBS, [FlyingLayers](https://github.com/YearNorth/flying-layers) compresa, e lo avvia. Cambiare la selezione non cambia mai ciò che è in onda.
- **Stili**: dove e come la sorgente mostra il tempo, il nome del timer, il messaggio e l'orologio, posizionati con il mouse in un editor con anteprima disegnata da OBS. Uno stile per timer; due pronti, *Relatore* (a tutto schermo, per il monitor di palco) e *Angolo* (piccolo, per lo streaming).
- **Messaggio al relatore**: si scrive nel pannello, compare e scompare con una dissolvenza.
- **Tempo stabile**: i timer usano l'orologio di sistema monotono e sono salvati con la collezione di scene, quindi dopo un riavvio di OBS un timer continua dal punto giusto.
- **Hotkey di OBS** per TAKE, Clear, avvia/pausa, riporta all'inizio, ±1 minuto, timer successivo e precedente, e messaggio.
- Funziona da solo; con [EasyMatrix](https://github.com/YearNorth/easy-matrix) il monitor del relatore è semplicemente una delle sue uscite.

Richiede OBS Studio 33.0.1 su macOS (Apple Silicon) o Windows (x64, oppure ARM64 con OBS ARM64 nativo).

TimeManager è **gratuito e open source** (GPL-2.0-or-later), senza account né attivazione. Se ti è utile puoi sostenerne lo sviluppo con un pagamento facoltativo su [yearnorth.com](https://yearnorth.com/it/time-manager#get-plugin) o con [Buy Me a Coffee](https://buymeacoffee.com/yearnorth): nel plugin non cambia niente.

## Download

Scarica l'ultima versione dalle [Release](https://github.com/YearNorth/time-manager/releases/latest):

| Sistema | File |
| --- | --- |
| macOS, Apple Silicon | `TimeManager-<versione>-macOS-arm64.zip` |
| Windows x64 (anche Windows ARM con OBS x64) | `TimeManager-<versione>-Windows-x64.zip` |
| Windows ARM con OBS ARM64 nativo | `TimeManager-<versione>-Windows-arm64.zip` |

`SHA256SUMS.txt` contiene i checksum dei download; non è una firma digitale. Non c'è un pacchetto per Mac Intel né per Linux.

## Installazione

**macOS.** Chiudi OBS e copia `time-manager.plugin` in `~/Library/Application Support/obs-studio/plugins/`. Il pacchetto ha una firma ad hoc e non è notarizzato: se macOS lo blocca, apri **Impostazioni di Sistema → Privacy e sicurezza** e scegli **Apri comunque**, oppure esegui `xattr -cr` su `time-manager.plugin`.

**Windows.** Chiudi OBS e copia la cartella `time-manager` in `C:\ProgramData\obs-studio\plugins\`, in modo che esista `C:\ProgramData\obs-studio\plugins\time-manager\bin\64bit\time-manager.dll`. Per OBS portable usa la cartella `plugins` nella sua radice. La DLL non ha firma Authenticode.

Riavvia OBS e apri **Pannelli → TimeManager**.

## Uso

1. Aggiungi la sorgente **TimeManager** (Fonti → + → TimeManager) nelle scene dove serve il timer: il monitor del relatore, lo streaming. È grande quanto la tela e trasparente dove non disegna niente.
2. Nel pannello aggiungi i timer con **+**: nome, tipo, stile, durata, tempi di avviso.
3. Seleziona un timer: è pronto (pallino arancione). Premi **TAKE**: va in onda (pallino rosso) e parte. **Clear** lo toglie dall'onda.
4. Scrivi un messaggio per il relatore e premi Invio o **Mostra**; **Nascondi** lo toglie.
5. Cambia dove stanno le cose nell'**editor degli stili** (icona dei livelli).

La guida completa è in [italiano](docs/GUIDA_IT.md) e in [inglese](docs/GUIDE_EN.md).

| Pannello | Cosa fa |
| --- | --- |
| Elenco dei timer | Pallino rosso in onda, arancione pronto; un segno di play o pausa quando un timer è partito. Trascina per riordinare, doppio clic per modificare |
| Tempo grande | Il timer selezionato, nel suo colore |
| Riporta all'inizio, −1, +1 | All'inizio, un minuto in meno o in più, sul timer selezionato |
| Avvia / Pausa | Avvia o mette in pausa il timer selezionato |
| **TAKE** | Manda in onda il timer selezionato con la transizione di OBS e lo avvia (⌘/Ctrl+Invio) |
| Clear | Toglie dall'onda il timer |
| Messaggio | Mostra o nasconde il messaggio al relatore |

## Compilazione

I pacchetti delle release sono compilati e controllati dal maintainer e pubblicati nelle [Release](https://github.com/YearNorth/time-manager/releases) con i checksum. Il repository non ha build automatiche.

Si compila tutto da un Mac con i Command Line Tools (senza Xcode): macOS con l'OBS 33.0.1 installato in `/Applications/OBS.app`, Windows con una build incrociata (clang-cl, lld e gli SDK Microsoft scaricati da xwin). Gli hash delle dipendenze sono fissati negli script. I comandi sono nel [README inglese](README.md#build-from-source); come funziona il codice: [docs/DEVELOPMENT_IT.md](docs/DEVELOPMENT_IT.md).

## Licenza

GPL-2.0-or-later, vedi [LICENSE](LICENSE) e [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). TimeManager è un prodotto di YearNorth, progetto indipendente non affiliato a OBS Studio. OBS e i relativi marchi appartengono ai rispettivi titolari.
