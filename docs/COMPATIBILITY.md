# TimeManager · compatibilità / compatibility

Versione / version 1.1.0 · 3 dicembre 2026

| Sistema / System | Pacchetto / Package | Stato / Status |
| --- | --- | --- |
| macOS 13+ Apple Silicon, OBS 33.0.1 arm64 | `macOS-arm64` | Compilato contro OBS 33.0.1 e provato in OBS sul Mac di sviluppo: TAKE e Clear con Dissolvenza e FlyingLayers 0.4.3, stili ed editor, messaggio, ripresa di un timer in corso dopo il riavvio; test del modello superati. Velocità del timer (0.2.0) verificata dai test automatici e provata in OBS sul Mac di sviluppo. Comandi da remoto (1.1.0): ogni richiesta del vendor `TimeManager`, i codici d'errore e l'evento `StateChanged` provati con `scripts/remote-test.mjs` contro OBS 33.0.1 e obs-websocket 5.7.6 sul Mac di sviluppo (42 controlli superati). Firma ad hoc, non notarizzato. / Built against OBS 33.0.1 and tried in OBS on the development Mac: TAKE and Clear with Fade and FlyingLayers 0.4.3, styles and editor, message, a running timer picked up after a restart; model tests pass. Timer speed (0.2.0) checked by the automated tests and tried in OBS on the development Mac. Remote commands (1.1.0): every request of the vendor `TimeManager`, the error codes and the `StateChanged` event tried with `scripts/remote-test.mjs` against OBS 33.0.1 and obs-websocket 5.7.6 on the development Mac (42 checks passed). Ad hoc signature, not notarized. |
| Windows 10/11 x64, OBS 33.0.1 x64 | `Windows-x64` | Compilato dal Mac (clang-cl); la DLL è verificata con `check-windows-dll.sh` (architettura, entry point, versione, ogni funzione importata presente nelle DLL di OBS 33.0.1). Provato su un PC Windows con OBS 33.0.1 x64 (1.1.0): pannello e sorgente, comandi da remoto via obs-websocket. Senza firma Authenticode. / Cross-built from the Mac; the DLL is checked with `check-windows-dll.sh`. Tried on a Windows PC with OBS 33.0.1 x64 (1.1.0): panel and source, remote commands through obs-websocket. No Authenticode signature. |
| Windows ARM, OBS 33.0.1 ARM64 nativo | `Windows-arm64` | Compilato e verificato come x64 (`check-windows-dll.sh`), non ancora provato su un PC Windows ARM. / Built and checked as x64 (`check-windows-dll.sh`), not yet tried on a Windows ARM PC. |
| Mac Intel, Linux | — | Nessun pacchetto. / No package. |

Il target macOS 13 non è un collaudo di ogni versione dalla 13 in poi. Per Windows ARM64 la verifica statica della DLL non sostituisce una prova su un PC: segnala a info@yearnorth.com ogni problema, con il log di OBS.

The macOS 13 target is not a test of every version from 13 on. For Windows ARM64 the static DLL check does not replace a test on a PC: report any problem to info@yearnorth.com, with the OBS log.

Test automatici / automated tests (`ctest --test-dir build-release-mac`): formati del tempo, conto alla rovescia, cronometro, fino a un orario e orologio, pausa e ±1 minuto, fasi e colori, stili, TAKE e Clear, salvataggio e ripresa di un timer in corso, velocità (nessun salto al cambio, limiti, tempo reale, ripresa alla sua velocità dopo un riavvio, progetti della 0.1.0).
