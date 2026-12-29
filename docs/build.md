# Compilare e provare Parallax

Il [workflow di GitHub Actions](../.github/workflows/build.yml) parte a ogni push e pull request. Quando è presente sul ramo predefinito si può anche avviare da **Actions → Parallax - build e test → Run workflow**. L'ambiente di compilazione è quello del runner. Non serve installare JUCE, un IDE o una DAW sul PC per avviare la CI.

| Runner | Configurazioni | Compilatore e formati |
| --- | --- | --- |
| windows-2025 | Debug, Release | Visual Studio x64, VST3 e Standalone |
| macos-15 | Debug, Release | Xcode e Apple Clang su Apple Silicon, VST3, AU e Standalone |
| macos-15-intel | Debug, Release | Xcode e Apple Clang su Intel, VST3, AU e Standalone |
| ubuntu-24.04 | Release | Clang, integrazione VST3 con Ardour 8 e test Standalone |

CMake 3.22 o successivo acquisisce [JUCE 8](https://github.com/juce-framework/JUCE/tree/e929d107f59a7d14d826236bbe66fcc4ee46fdc8) tramite FetchContent e verifica il digest SHA-256 prima di estrarlo. Linux serve solo a provare il caricamento nella DAW.

## Riprodurre i comandi dei runner

Su Windows, con gli strumenti C++ di Visual Studio e una versione di CMake che li riconosca, configurare una volta e compilare le due varianti. CMake rileva la versione di Visual Studio presente sul runner.

```powershell
cmake -S . -B build -A x64 -DBUILD_TESTING=ON
cmake --build build --config Debug --parallel 3
ctest --test-dir build -C Debug --output-on-failure --no-tests=error
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure --no-tests=error
```

Su macOS, con Xcode selezionato, usare due directory per il generatore a configurazione singola.

```bash
for config in Debug Release; do
  cmake -S . -B "build-$config" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE="$config" -DBUILD_TESTING=ON
  cmake --build "build-$config" --config "$config" --parallel 3
  ctest --test-dir "build-$config" -C "$config" --output-on-failure --no-tests=error
done
```

## Verifiche e download

- `processor` usa il processore JUCE del plugin. Controlla i layout 1→2 e 2→2, l'esclusione di layout imprevisti, la creazione e distruzione dell'editor e la latenza dichiarata. Confronta ogni campione con l'ingresso per silenzio, impulso, fondo scala alternato e continua a 44,1, 48 e 96 kHz, con blocchi da 0 a 1024 campioni. In mono controlla anche la somma (L + R) / 2.
- `packages` verifica che il binario di ciascun formato sia presente e non vuoto nella cartella `stage/<configurazione>` della build. La copia automatica resta separata dai plugin installati sul computer.
- Il job Linux esegue la scansione del VST3 e usa [uno script Lua](../Tests/Ardour.lua) per inserirlo sul master stereo di una sessione Ardour a 48 kHz con backend Dummy. La prova è automatica, senza finestra della DAW né ingresso fisico.
- Nella pagina di un'esecuzione, **Artifacts** contiene gli archivi dei job Windows e macOS riusciti per 14 giorni. Estrarre anche il file `.tar.gz` interno per conservare i permessi dei bundle. Scegliere Release per una prova sul proprio sistema. Sono build di sviluppo, senza firma di distribuzione né notarizzazione.

In fase 3 il processore lascia intatto lo stereo e duplica il mono. Il test di caricamento nella DAW non certifica il monitoraggio in diretta, la compatibilità con Equalizer APO o l'apertura dei singoli formati in altre DAW.
