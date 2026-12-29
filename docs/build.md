# Compilare e provare Parallax

Il [workflow di GitHub Actions](../.github/workflows/build.yml) parte a ogni push e pull request. Quando è presente sul ramo predefinito si può anche avviare da **Actions → Parallax - build e test → Run workflow**. L'ambiente di compilazione è quello del runner. Non serve installare JUCE, un IDE o una DAW sul PC per avviare la CI.

| Runner | Configurazioni | Compilatore e formati |
| --- | --- | --- |
| windows-2025 | Debug, Release | Visual Studio x64, VST2, VST3 e Standalone |
| ubuntu-24.04 | Release | Clang, integrazione VST3 con Ardour 8 e test Standalone |

CMake 3.22 o successivo acquisisce [JUCE 8](https://github.com/juce-framework/JUCE/tree/e929d107f59a7d14d826236bbe66fcc4ee46fdc8) tramite FetchContent e verifica il digest SHA-256 prima di estrarlo. Linux serve solo a provare il caricamento nella DAW.

Su Windows CMake compila anche il target `Parallax_VST2`. L'adattatore usa le [definizioni di Xaymar distribuite con DPF](https://github.com/DISTRHO/DPF/tree/b2db699be0a10fb06690313ac5e097bfb4fe5d66/distrho/src/xaymar-vst2), acquisite con versione e hash fissati. La licenza è inclusa accanto alla DLL. Il codice audio e l'editor JUCE sono condivisi con VST3 e Standalone. I test della DLL richiedono Python x64 3.9 o successivo, già presente sul runner.

## Riprodurre i comandi dei runner

Su Windows, con gli strumenti C++ di Visual Studio e una versione di CMake che li riconosca, configurare una volta e compilare le due varianti. CMake rileva la versione di Visual Studio presente sul runner.

```powershell
cmake -S . -B build -A x64 -DBUILD_TESTING=ON
cmake --build build --config Debug --parallel 3
ctest --test-dir build -C Debug --output-on-failure --no-tests=error
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure --no-tests=error
```

Le build macOS Intel e Apple Silicon sono rinviate alla fine del progetto. CMake conserva la configurazione AU per macOS. Il workflow attuale non richiede runner Apple.

## Verifiche e download

- `processor` usa il processore JUCE del plugin. Controlla i layout 1→2 e 2→2, l'esclusione di layout imprevisti, la creazione e distruzione dell'editor e la latenza dichiarata. Confronta ogni campione con l'ingresso per silenzio, impulso, fondo scala alternato e continua a 44,1, 48 e 96 kHz, con blocchi da 0 a 1024 campioni. In mono controlla anche la somma (L + R) / 2.
- `packages` verifica che il binario di ciascun formato sia presente e non vuoto nella cartella `stage/<configurazione>` della build. La copia automatica resta separata dai plugin installati sul computer.
- `vst2_host` apre la DLL Windows tramite `VSTPluginMain`, verifica la versione 2.4 e le due entrate e uscite, apre e chiude l'editor in una finestra di prova e controlla i campioni a tre frequenze. Prova buffer coincidenti, separati, a somma e più grandi del blocco configurato. La DLL espone uno schema stereo fisso. Per un ingresso microfonico mono, l'host può inviare la stessa sorgente su L e R.
- Il job Linux esegue la scansione del VST3 e usa [uno script Lua](../Tests/Ardour.lua) per inserirlo sul master stereo di una sessione Ardour a 48 kHz con backend Dummy. La prova è automatica, senza finestra della DAW né ingresso fisico.
- Nella pagina di un'esecuzione, **Artifacts** contiene gli archivi Windows dei job riusciti per 14 giorni. Estrarre lo ZIP di Release. Per Equalizer APO x64 il file destinato al filtro VST è `VST2/Parallax.dll`. Per gli host VST3 usare l'intera cartella `VST3/Parallax.vst3`. Per avviare l'applicazione autonoma usare `Standalone/Parallax.exe`. Sono build di sviluppo senza firma di distribuzione.

In fase 3 il processore lascia intatto lo stereo e duplica il mono. Il test di caricamento nella DAW non certifica il monitoraggio in diretta, la compatibilità con Equalizer APO o l'apertura dei singoli formati in altre DAW.
