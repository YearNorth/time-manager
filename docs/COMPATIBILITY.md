# TimeManager · compatibilità / compatibility

Versione / version 0.2.1 · 1 dicembre 2026

| Sistema / System | Pacchetto / Package | Stato / Status |
| --- | --- | --- |
| macOS 13+ Apple Silicon, OBS 33.0.1 arm64 | `macOS-arm64` | Compilato contro OBS 33.0.1 e provato in OBS sul Mac di sviluppo: TAKE e Clear con Dissolvenza e FlyingLayers 0.4.3, stili ed editor, messaggio, ripresa di un timer in corso dopo il riavvio; test del modello superati. Velocità del timer (0.2.0) verificata dai test automatici e provata in OBS sul Mac di sviluppo. Firma ad hoc, non notarizzato. / Built against OBS 33.0.1 and tried in OBS on the development Mac: TAKE and Clear with Fade and FlyingLayers 0.4.3, styles and editor, message, a running timer picked up after a restart; model tests pass. Timer speed (0.2.0) checked by the automated tests and tried in OBS on the development Mac. Ad hoc signature, not notarized. |
| Windows 10/11 x64, OBS 33.0.1 x64 | `Windows-x64` | Compilato dal Mac (clang-cl); la DLL è verificata con `check-windows-dll.sh` (architettura, entry point, versione, ogni funzione importata presente nelle DLL di OBS 33.0.1). Non ancora provato su un PC Windows. Senza firma Authenticode. / Cross-built from the Mac; the DLL is checked with `check-windows-dll.sh`. Not yet tried on a Windows PC. No Authenticode signature. |
| Windows ARM, OBS 33.0.1 ARM64 nativo | `Windows-arm64` | Come x64. / As x64. |
| Mac Intel, Linux | — | Nessun pacchetto. / No package. |

Il target macOS 13 non è un collaudo di ogni versione dalla 13 in poi. La verifica statica della DLL non sostituisce una prova su un PC Windows: segnala a info@yearnorth.com ogni problema, con il log di OBS.

The macOS 13 target is not a test of every version from 13 on. The static DLL check does not replace a test on a Windows PC: report any problem to info@yearnorth.com, with the OBS log.

Test automatici / automated tests (`ctest --test-dir build-release-mac`): formati del tempo, conto alla rovescia, cronometro, fino a un orario e orologio, pausa e ±1 minuto, fasi e colori, stili, TAKE e Clear, salvataggio e ripresa di un timer in corso, velocità (nessun salto al cambio, limiti, tempo reale, ripresa alla sua velocità dopo un riavvio, progetti della 0.1.0).
