# TimeManager · note di sviluppo

Plugin OBS della suite YearNorth: timer, countdown e orologi per eventi live, con messaggi al relatore, mandati in onda con TAKE. Funziona da solo e si integra con EasyMatrix e FlyingLayers quando ci sono.

Come funziona dentro, per chi legge o modifica il codice. Per installazione e uso: [README](../README.md), [guida italiana](GUIDA_IT.md), [English guide](GUIDE_EN.md).

## Cosa c'è nella 0.1.0

- **Modello** (`src/model/timer.*`, solo QtCore, testato):
  - **timer**: conto alla rovescia, cronometro, fino a un orario, orologio; soglie di avviso e di fine, oltre il tempo, formato, avvio al TAKE, stile;
  - **tempo**: il modello non legge mai un orologio, riceve `Now` (orologio monotono, orologio di sistema, fuso). Conto alla rovescia e cronometro corrono sul monotono; orologio e «fino a un orario» usano l'ora del giorno. Un timer in corso si salva come l'ora di sistema in cui sarebbe partito per mostrare quel tempo, e si rilegge contro il monotono: riprende dal punto giusto dopo un riavvio;
  - **arrotondamento**: un conto alla rovescia arrotonda i secondi per eccesso (05:00 finché non sono passati del tutto cinque minuti, 00:00 esattamente allo zero), il cronometro e il tempo oltre lo zero per difetto; mai «-00:00»;
  - **stili**: quattro elementi (tempo, nome, messaggio, orologio) in pixel di uno stile 1920 × 1080, con carattere, dimensione, allineamento e colori; due predefiniti, Relatore e Angolo;
  - **in onda**: `selectedId` è il timer pronto, `onAirId` e `onAirStyleId` quello in onda e lo stile con cui ci è andato. `take()` lo manda in onda (e lo avvia se deve), `clear()` lo toglie; TAKE sul timer in onda serve solo se il suo stile è cambiato;
  - JSON con versione (2) nella collezione di scene; i progetti della versione 1 ricevono gli stili predefiniti.
- **Stato condiviso** (`src/obs/board.*`): il controller pubblica una copia del progetto a ogni modifica; le sorgenti, sul thread grafico, la leggono a ogni fotogramma e non aspettano mai il thread di Qt.
- **Sorgenti** (`src/obs/`):
  - `element-source`: un elemento di uno stile per un timer, privato e non nella lista di OBS. È grande quanto il riquadro dell'elemento sulla tela; il testo è disegnato con Qt (`QPainter` su `QImage`) e caricato come texture quando cambia, allineato e ridotto se non ci sta. Le fonti di testo di OBS non si usano: quella FreeType su macOS perde i glifi alle dimensioni di un timer da palco (diverse centinaia di pixel), e con Qt il testo è uguale su macOS e Windows;
  - `element-scene`: un timer in uno stile come scena privata di sorgenti elemento, da una cache per chiave (stile, elemento, timer). Messaggio e orologio non dipendono dal timer: sono la stessa sorgente per tutti i timer di uno stile, così con FlyingLayers restano fermi. Il messaggio ha una dissolvenza di 300 ms quando compare e scompare (transizioni di mostra/nascondi dell'elemento di scena);
  - `channel-renderer`: il canale, come in QuickOverlay. Tre scene private (A, B, vuota) e una copia privata di una transizione dell'utente, con le sue impostazioni: quella scelta nel pannello per nome (`Project::transition`), oppure con Follow Program, o se quella scelta non c'è più, quella del Program; segue rinomina e cambi; espone l'avanzamento per la barra del pannello; durata di OBS letta a ogni TAKE; la fine di una transizione privata si legge dal suo tempo. TAKE costruisce la scena libera e ci passa; Clear passa alla vuota; un cambio di stile o del messaggio riposiziona gli elementi in onda senza transizione;
  - `timer-source`: la sorgente «TimeManager», grande quanto la tela, che disegna la transizione del canale. Il suo id è quello della prima sorgente della 0.1.0 (`time_manager_timer`), così le sorgenti già nelle scene restano.
- **Interfaccia per EasyMatrix** (`src/obs/integration.*`, `src/model/integration.*`, testata): `time_manager_api`, `time_manager_state`, `time_manager_prepare`, `time_manager_take`, `time_manager_clear` e il segnale `time_manager_changed` sul proc handler di OBS, come QuickOverlay. Descritta in [INTEGRATION.md](INTEGRATION.md).
- **Controller** (`src/controller/`): sul thread di Qt esegue i comandi di pannello e hotkey, pubblica lo stato e chiede il salvataggio della collezione (250 ms dopo l'ultima modifica).
- **Interfaccia** (`src/ui/`): stile e icone di EasyMatrix (come in QuickOverlay); il pannello (in alto ↺ − + e il fumetto del Push Message, che apre un piccolo riquadro con testo e occhio; Informazioni, Scaletta, Stili; elenco; riga del TAKE con transizione, TAKE, ▶/❚❚ sul timer in onda e Clear, tutti con lo stesso spazio); la **Scaletta** (`timer-table.*`), la tabella dei timer ripresa da quella di QuickOverlay, con selezione multipla (`TimerController::editTimers`) e durate lette da `parseDuration` e `parseTimeOfDay`; la finestra del timer; l'editor degli stili, non modale, con anteprima disegnata da OBS (`surface/render-surface.*` da QuickOverlay) costruita con lo stesso codice della messa in onda.
- **Hotkey di OBS**: TAKE, Clear, avvia/pausa, riporta all'inizio, ±1 minuto, timer successivo e precedente, messaggio; salvate con la collezione.

Le azioni sono scritte nel log di OBS (`[time-manager]`).

## Prossimi passi

1. In EasyMatrix: il timer nei preset, il richiamo che chiama `prepare`, il TAKE che chiama `take` (piano, 5.6).
2. Richieste vendor obs-websocket per gli stessi comandi, per Companion.
3. Elementi che volano anche tra stili diversi con FlyingLayers.
4. Stato verso MultiMonitor.

## Requisiti

- OBS Studio 33.0.1 (stessa base di EasyMatrix e QuickOverlay), Qt 6.11.1
- macOS 13+ su Apple Silicon (OBS arm64)
- Windows 10/11 x64, oppure Windows ARM64 con OBS ARM64 nativo

## Build

Stesso metodo di EasyMatrix e QuickOverlay: tutto da un Mac, senza Xcode (bastano i Command Line Tools). Il Mac compila contro l'OBS 33.0.1 installato in `/Applications/OBS.app`; Windows è una build incrociata con clang-cl, lld e gli SDK Microsoft scaricati da xwin. Le dipendenze vanno in `.deps/` con hash fissati negli script.

Dipendenze (una volta sola):

```sh
python3 scripts/bootstrap-macos.py
scripts/bootstrap-windows-cross.sh
scripts/bootstrap-windows-cross.sh arm64
```

macOS arm64:

```sh
cmake -S . -B build-release-mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0
cmake --build build-release-mac --parallel 6
ctest --test-dir build-release-mac
```

Windows x64 e ARM64:

```sh
cmake -S . -B build-release-win -DCMAKE_TOOLCHAIN_FILE=cmake/windows-clang-cl.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-release-win --parallel 6
scripts/check-windows-dll.sh build-release-win/time-manager.dll
cmake -S . -B build-release-win-arm64 -DCMAKE_TOOLCHAIN_FILE=cmake/windows-arm64-clang-cl.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-release-win-arm64 --parallel 6
scripts/check-windows-dll.sh build-release-win-arm64/time-manager.dll arm64
```

Pacchetti: `python3 scripts/package-release.py` (in `release/<versione>/`, con `SHA256SUMS.txt`).

## Struttura

- `src/plugin-main.cpp`: caricamento del modulo, pannello, hotkey, salvataggio nella collezione, eventi di OBS
- `src/model/`: timer, stili, messaggio, in onda e il loro JSON. Solo QtCore, testato
- `src/controller/`: il controller sul thread di Qt
- `src/obs/`: stato condiviso, sorgente elemento, scene degli elementi, canale (`channel-renderer.cpp`), canali per stile (`channel-hub.cpp`: dalla 1.2.0 uno per ogni stile scelto nelle proprietà di una sorgente TimeManager, oltre a quello «Follow Rundown», tutti mossi dallo stesso TAKE e Clear), sorgente TimeManager (`timer-source.cpp`)
- `src/surface/`: superficie `obs_display` (da QuickOverlay)
- `src/ui/`: stile e icone, pannello, Scaletta, finestra del timer, editor degli stili e la sua anteprima
- `tests/`: test del modello (`ctest --test-dir build-release-mac`)
- `data/locale/`: traduzioni (en-US, it-IT)
- `cmake/`: toolchain clang-cl per Windows, Info.plist e risorsa di versione
- `scripts/`: bootstrap delle dipendenze, verifica delle DLL, pacchetti

## Licenza

GPL-2.0-or-later
