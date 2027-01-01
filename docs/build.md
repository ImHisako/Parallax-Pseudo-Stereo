# Compilare e provare Parallax

Il [workflow di GitHub Actions](../.github/workflows/build.yml) parte a ogni push e pull request. Quando è presente sul ramo predefinito si può anche avviare da **Actions → Parallax - build e test → Run workflow**. L'ambiente di compilazione è quello del runner. Non serve installare JUCE, un IDE o una DAW sul PC per avviare la CI.

| Runner | Configurazioni | Compilatore e formati |
| --- | --- | --- |
| windows-2025 | Debug, Release | Visual Studio x64, VST2, VST3, Standalone e Parallax Mic |
| windows-2025 | WaveRT x64 | Driver di sviluppo senza firma, InfVerif e Inf2Cat |
| ubuntu-24.04 | Release | Clang, integrazione VST3 con Ardour 8 e test Standalone |

CMake 3.22 o successivo acquisisce [JUCE 8](https://github.com/juce-framework/JUCE/tree/e929d107f59a7d14d826236bbe66fcc4ee46fdc8) tramite FetchContent e verifica il digest SHA-256 prima di estrarlo. Linux è usato esclusivamente per i test.

Su Windows CMake compila anche il target `Parallax_VST2`. L'adattatore usa le [definizioni di Xaymar distribuite con DPF](https://github.com/DISTRHO/DPF/tree/b2db699be0a10fb06690313ac5e097bfb4fe5d66/distrho/src/xaymar-vst2), acquisite con versione e hash fissati. La licenza è inclusa accanto alla DLL. Il codice audio e l'editor JUCE sono condivisi con VST3 e Standalone. I test della DLL richiedono Python x64 3.9 o successivo, con Python 3.12 x64 configurato nel workflow.

L'app [Parallax Mic](microfono.md) è inclusa in `Mic/ParallaxMic.exe`. Il job separato del [driver](../Driver/README.md) pubblica un archivio `TEMPORARY-UNSIGNED` con `ParallaxMicDev.exe` e i relativi file in `build/mic/temporary-unsigned`. Non installa il dispositivo e non attiva microfoni. Il test `microphone` verifica il percorso mono → pan → PCM stereo, gli arresti e la ripresa della coda. Il test `microphone_routing` verifica gli adattatori, i nomi e la direzione delle porte VB-CABLE e Parallax con dispositivi simulati. Su Windows `microphone_ui` prova la selezione del driver con effetti locali e in Bridge, la scomparsa del cavo e la disponibilità del pulsante di disinstallazione. La CI non installa VB-CABLE e non prova una chiamata reale.

Il programma `ParallaxRemoveMic.exe` viene incluso nell'archivio del driver e nella cartella `Mic`. I test `microphone_remove_filters` e `microphone_remove_inventory` verificano l'identificazione con dati simulati e la scansione in sola lettura. Il job WaveRT esegue `pwsh -File Driver/build.ps1 -Temporary`, controlla l'assenza di firme e verifica che `ParallaxMicDev.exe --verify` accetti i file corretti e respinga una copia alterata. Il test `temporary_driver` simula sette esiti della sessione, inclusi il rifiuto di Windows e la rimozione incompleta. La CI non autorizza modifiche ai driver installati.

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

La [guida alla fase 12](qa.md) descrive i controlli sui parametri e sul reset, il cambio di configurazione durante la stessa sessione di test, le prove con segnali estremi e subnormali, gli host Windows e il test offline di due ore di audio sul processore JUCE in Release.

Le [misure della fase 11](ottimizzazione.md) comprendono DFT di riferimento e prove SSE2 e scalari, sorveglianza del percorso audio, profilo Release con 1 e 20 istanze e una sessione di carico in Ardour. I riepiloghi di GitHub Actions indicano tempi e superamenti del budget. La verifica del budget su hardware reale è distinta dalla verifica funzionale della build.

- `processor` verifica il percorso dry con Mix a zero. Controlla i layout 1→2 e 2→2, l'esclusione di layout imprevisti, la creazione e distruzione dell'editor e la latenza dichiarata. Confronta ogni campione con l'ingresso per silenzio, impulso, fondo scala alternato e continua a 44,1, 48 e 96 kHz, con blocchi da 0 a 1024 campioni. In mono controlla anche la somma (L + R) / 2.
- `adaptive` controlla FFT, rilevamento degli attacchi, classificazione, selezione per banda, correlazione e tempi di intervento. Verifica le cinque forme, la curva, One Shot, Humanize, l'energia mono e la stabilità del livello a regime. Le soglie sono descritte nella [guida al motore](motore-adattivo.md).
- `voicemeeter_vst2` carica i profili B1 e B2 di Equalizer APO e di EqualizerAPO-XT nell'host VST2 di prova su Windows. Confronta i dati di stato fra le due versioni. Verifica istanze separate per l'editor e l'audio, ripristino dello stato, pan su B1 e B2, inversione su un solo bus e bypass con l'editor chiuso. L'utilità di build `ParallaxVmProfiles` genera i profili classici in `VST2/Voicemeeter` e quelli con percorso completo in `VST2/Voicemeeter/XT`. Entrambi gli ZIP Windows includono le quattro configurazioni e la [guida](voicemeeter.md). Il test non installa Voicemeeter o Equalizer APO.
- `microphone_bridge` verifica la copia diretta sui due canali, i valori anomali e il ripristino degli effetti locali. `realtime` controlla anche il percorso Bridge. Su Windows `microphone_ui` cambia modalità con il microfono spento e `bridge_vst2` passa un blocco prodotto da Bridge alla DLL del pacchetto. Controlla un ciclo di pan completo, il cambio di Pan Depth e il bypass. L'host di prova non installa Equalizer APO e non apre dispositivi audio.
- `stereo` verifica il [motore pseudo-stereo](motore-adattivo.md) con Mix e Width attivi, cambi di Character, bypass, Mono Check, lettura pre-monitor, bassi e sovraccarichi con movimento attivo. Su Windows `vst2_host` verifica anche l'apertura stereo su impulso e il bypass della DLL.
- `next_gen` prova l'inferenza, le code degli all-pass, Reference Match a due bande, le uscite 5.1 e 7.1.2 e il [pannello Live](live.md). Per le scene usa due istanze e una cartella temporanea. Invia eventi MIDI simulati e un datagramma OSC su loopback, senza servizi esterni.
- `ParallaxProfile --neural` attiva Auto, Artifact Guard e Neural Stereo sul preset Synth Pad. `--live` aggiunge Live Mode. I rapporti si trovano in `Profile/neural.txt` e `Profile/live.txt` nella build Windows Release. Le prove offline in WSL con Clang 21 su Ryzen 5 3600X, 48 kHz, 128 campioni ed editor chiuso usano 10 s di riscaldamento e 60 s di misura. Con 20 istanze, le mediane per chiamata sono state 20,95 e 19,06 µs, i p99 41,40 e 47,84 µs. Nessun gruppo di 20 ha superato la scadenza nei 22.500 blocchi per configurazione. Il carico dell'host può influenzare i picchi.
- Il modello è una rete 6 → 16 ReLU → 2 con 146 coefficienti inclusi i bias. Ogni 128 campioni legge la frazione di energia alta, due maschere di attacco, due rapporti Side/totale e l'indicatore tonale. Le uscite sono guadagni di banda limitati a 0,08…1,15 e raccordati con costante di 18 ms. Il percorso diretto aggiunge zero campioni. Il comando `python Study/train_stereo.py` rigenera `DSP/StereoWeights.h` usando solo la libreria standard di Python. Il bersaglio sintetico privilegia energia stabile e presenza di Mid. Il modello è stato addestrato su 120.000 vettori e validato su 4.096 vettori distinti della stessa distribuzione, con RMSE 0,0387 sui guadagni. La misura valuta l'approssimazione di questa regola. Restano da verificare la generalizzazione a materiale registrato e la qualità percepita.
- `spatial` controlla la [HRTF, le orbite 4D e 8D e i bus AmbiX](spaziale.md) del processore. Il profilo Release accetta `--8d` e `--ambisonics` per misurare separatamente il carico dei due percorsi. Senza argomenti continua a usare lo stereo classico. GitHub Actions salva le due misure JUCE in `Profile/8d.txt` e `Profile/ambisonics.txt` nell'artefatto Windows x64 Release. Segnala un avviso se il p99 per istanza nel gruppo di 20 supera il 2% sul runner condiviso.
- `packages` verifica che il binario di ciascun formato sia presente e non vuoto nella cartella `stage/<configurazione>` della build. La copia automatica resta separata dai plugin installati sul computer.
- `vst2_host` apre la DLL Windows tramite `VSTPluginMain`, verifica la versione 2.4 e le due entrate e uscite, apre e chiude l'editor in una finestra di prova e controlla i campioni da 44,1 a 192 kHz. Ripristina lo stato dopo aver distrutto e ricreato l'istanza. Prova buffer coincidenti, separati, a somma e più grandi del blocco configurato. La DLL espone uno schema stereo fisso. Per un ingresso microfonico mono, l'host può inviare la stessa sorgente su L e R.
- `parameters` verifica gli ID, i valori iniziali, gli aggiornamenti tra editor e host, il richiamo dello stato in una seconda istanza e la migrazione dalle versioni 1 e 2, il rifiuto di dati corrotti e le rampe dei [parametri](parametri.md). Il test del guadagno confronta campione per campione l'uscita a 44,1, 48 e 96 kHz. Su Windows `vst2_host` verifica anche i parametri della DLL, il blocco di stato, la richiesta del tempo e l'automazione durante il passaggio dell'audio.
- `editor_presets` verifica i [preset di fabbrica](editor-preset.md), i file XML, i due slot, la cronologia, Auto e il riferimento. Controlla la coda grafica, lo spettro, la navigazione da tastiera di Draw, il contrasto dei colori del testo e il ridimensionamento. Il runner Linux usa uno schermo virtuale Xvfb a 3840 × 2160 e 192 dpi. Gli archivi Windows contengono una cattura vettoriale rasterizzata al 200% in `Preview/Parallax-2x.png`. I test automatici non coprono i lettori di schermo o il passaggio fra monitor fisici con scale diverse.
- Il job Linux usa [uno script Lua](../Tests/Ardour.lua) per inserire il VST3 sul master stereo di una sessione Ardour a 48 kHz con backend Dummy. Richiama Synth Pad e verifica Motion al 48% anche alla riapertura. In riproduzione verifica che il parametro Output Gain del VST3 segua due livelli di una curva di automazione. Salva e riapre la sessione, poi controlla Width, il primo nodo di Draw e la curva di Output Gain. La prova è automatica, senza finestra della DAW né ingresso fisico.
- Nella pagina di un'esecuzione, **Artifacts** contiene gli archivi Windows dei job riusciti per 14 giorni. Estrarre lo ZIP di Release. Per Equalizer APO x64 il file destinato al filtro VST è `VST2/Parallax.dll`. Per gli host VST3 usare l'intera cartella `VST3/Parallax.vst3`. Per avviare l'applicazione autonoma usare `Standalone/Parallax.exe`. Sono build di sviluppo senza firma di distribuzione.

## Pubblicazione su GitHub

Per una release aggiorna la versione del progetto in CMake, le note in `CHANGELOG.md` e i riferimenti nella documentazione. Il job Windows Release prepara i due ZIP e i checksum con [package.py](../.github/scripts/package.py). Gli archivi contengono i binari provati da CTest e le licenze. Il driver sperimentale è separato dagli ZIP dell'applicazione. Le build Debug e gli strumenti di misura restano negli artefatti di sviluppo.

Dopo il completamento positivo della build su `main`, pubblica un tag `vX.Y.Z` sullo stesso commit entro i 14 giorni di conservazione degli artefatti. Il [workflow di release](../.github/workflows/release.yml) controlla il commit, la versione e le somme SHA-256 prima di allegare gli ZIP alla release. La pubblicazione usa il pacchetto già testato senza ricompilare.

Il tag separato `driver-vX.Y.Z` pubblica una **pre-release sperimentale** del [driver temporaneo](../Driver/README.md) per laboratorio. Il workflow recupera il pacchetto WaveRT della build riuscita su `main`, verifica che l'INF indichi versione `X.Y.Z.0` e servizio temporaneo, poi crea uno ZIP con licenze, guida e strumenti di gestione. Il checksum SHA-256 è allegato separatamente. La pre-release resta contrassegnata come `TEMPORARY-UNSIGNED`. L'installazione e la rimozione su hardware richiedono prove separate.

Se il confezionamento fallisce dopo la creazione del tag del driver, puoi indicare il tag esistente in `.github/driver-release.txt` e pubblicare la modifica su `main`. Il workflow usa l'artefatto verificato del commit indicato dal tag e conserva la cronologia. Una release esistente non viene sostituita.
