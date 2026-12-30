<a href="docs/brand/Parallax.png"><img align="right" width="104" src="docs/brand/Parallax-icon.png" alt="Logo di Parallax"></a>

# Parallax-Pseudo-Stereo

**Italiano** · [English](README.en.md)

**Parallax trasforma in tempo reale il segnale di un microfono mono in pseudo-stereo.** Puoi ascoltare il risultato in cuffia o trasmetterlo in diretta, regolando larghezza e movimento anche durante la chiamata.

Con **Spatial Mode** puoi scegliere fra [3D binaurale, orbite 4D e 8D e Ambisonics](docs/spaziale.md). Apri **Live / I/O** per [Neural Stereo, protezione dei transienti, quattro scene, MIDI, OSC e sincronizzazione tramite cartella cloud](docs/live.md). In DAW puoi scegliere anche l'uscita 5.1 o un bed 7.1.2 da inviare a Dolby Atmos Renderer.

Con **Solo L**, **Centro** e **Solo R** scegli dove sentire la voce. Puoi regolare anche le posizioni intermedie. L'ingranaggio **IT / EN** apre la [scelta della lingua dell'editor](docs/editor-preset.md).

## Scarica Parallax 1.3.0 per Windows x64

- [Equalizer APO e Voicemeeter Banana](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.3.0/Parallax-1.3.0-Voicemeeter-x64.zip) · DLL VST2, profili B1/B2 e guida per Discord.
- [Pacchetto completo](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.3.0/Parallax-1.3.0-Windows-x64.zip) · Include anche VST3, Standalone e Parallax Mic.

Estrai un solo archivio e apri `LEGGIMI.md`. I binari sono senza firma digitale. Il [driver sperimentale per laboratorio](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/driver-v0.8.2) è disponibile separatamente come pre-release senza firma.

[Guida rapida](docs/inizia.md) · [Novità](CHANGELOG.md) · [Release e checksum SHA-256](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/v1.3.0)

## Guide e risorse

[Scena 3D](docs/scena-3d.md) permette di posizionare la voce e tre copie in cuffia, modulare il movimento con il parlato e proteggere il segnale laterale in tre bande.

- [Guida passo passo per Discord con Voicemeeter Banana e Equalizer APO](#voce-stereo-su-discord-con-voicemeeter-banana) · Usa la sola `Parallax.dll` per spostare la voce da destra a sinistra anche a editor chiusi.
- [Parallax Mic, Bridge e Full Auto Pan per Discord](docs/microfono.md) · Puoi usare [VB-CABLE standard](https://vb-audio.com/Cable/) con **CABLE Input** come uscita di Parallax Mic e **CABLE Output** come ingresso di Discord. All’avvio l’app usa gli effetti integrati. Per regolarli dalla DLL VST2 sull’uscita scelta, seleziona **Bridge per Equalizer APO** a microfono fermo. Usa la DLL dello stesso pacchetto completo per avere anche Full Auto Pan, Pan Depth e Reverse.
- [Driver Parallax sperimentale](Driver/README.md) · La sessione temporanea di sviluppo richiede un ambiente Windows che consenta già il driver senza firma. La distribuzione richiede la firma del driver. Per rimuoverlo usa **Disinstalla driver** oppure `Mic/ParallaxRemoveMic.exe`.
- [Specifica di prodotto 1.0](docs/prodotto.md)
- [Moodboard sonora](docs/moodboard.html) · Apri il file localmente nel browser per confrontare voce, chitarra e synth in mono e stereo.
- [Studi DSP e confronto tra plugin](Study/README.md)
- [Architettura del segnale](docs/architettura.md) · [Schema a blocchi](docs/schema-segnale.svg) · [Verifiche di progetto](docs/verifica-architettura.md)
- [Esempi audio e preset](#esempi-audio-e-preset) · Confronta gli originali, il risultato stereo e la somma mono.
- [Verifiche della fase 12 e funzionalità congelate per la 1.0](docs/qa.md)
- [Ottimizzazioni e protocollo](docs/ottimizzazione.md) · [Misure con 20 istanze e confronto con la 0.5](docs/fase-11/risultati.md)
- [Editor, confronto A/B, preset e modalità Auto](docs/editor-preset.md)
- [Parametri, valori iniziali, sincronizzazione e stato](docs/parametri.md)
- [Prototipo pseudo-stereo e misure della fase 5](docs/prototipo.md) · [Goniometro locale](docs/fase-5/goniometro.png)

## Voce stereo su Discord con Voicemeeter Banana

**Microfono usato → Voicemeeter Banana → Voicemeeter Out B1 → Equalizer APO con Parallax.dll → Discord**

Banana distribuisce la voce del microfono sui due canali di B1 e Parallax sposta la voce tra le orecchie di chi ascolta. L’audio del PC continua a uscire direttamente dalle cuffie. Lascia Banana in esecuzione. Puoi tenere chiusi gli editor e lasciare disattivato **Ascolta il dispositivo**. Non servono `ParallaxMic.exe`, VB-CABLE o il driver Parallax.

> **Passaggio decisivo su Discord** — Sul client che trasmette, disattiva **Bypass System Audio Input Processing**. Se è attivo, Discord può saltare gli effetti di Equalizer APO. Per sentire il movimento in chiamata serve anche un client che trasmetta la voce in stereo. La prova su B1 è riuscita con StereoInstaller di Illegalcord.

### 1. Prepara i file su Windows x64

Installa [Voicemeeter Banana](https://vb-audio.com/Voicemeeter/banana.htm) ed [Equalizer APO](https://sourceforge.net/projects/equalizerapo/). Riavvia Windows dopo l’installazione. Scarica ed estrai il [pacchetto Voicemeeter](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.3.0/Parallax-1.3.0-Voicemeeter-x64.zip).

Chiudi gli editor e conserva una copia della vecchia DLL se presente. Copia questi due file nelle cartelle indicate per l’installazione standard. Se hai scaricato il pacchetto completo, trovi entrambi i file in `VST2`.

| File nell’archivio dedicato | Cartella di destinazione |
| --- | --- |
| `Parallax.dll` | `C:\Program Files\EqualizerAPO\VSTPlugins\` |
| `Voicemeeter\Parallax-B1.txt` | `C:\Program Files\EqualizerAPO\config\` |

### 2. Invia solo il microfono a B1

Apri **Voicemeeter Banana**. Se vedi solo i pulsanti A e B, hai aperto l’edizione Standard. Chiudila e avvia Banana dal menu Start.

| Dove intervenire | Impostazioni |
| --- | --- |
| **Stereo Input 1**, prima colonna a sinistra | Seleziona il **microfono usato** cercando il nome che compare in Windows. Prova prima WDM. Se il nome resta rosso, seleziona lo stesso microfono nella sezione MME. |
| Pulsanti della prima colonna | Attiva **Mono** e **B1**. Spegni A1, A2, A3, B2 e Mute. Lascia il pan al centro e il fader a 0 dB. |
| Tutte le altre colonne, incluse VAIO e AUX | Spegni **B1** per evitare di rimandare in chiamata giochi, musica e voci degli altri. |
| **Master Section → B1** | Scegli **Normal mode**, lascia **Mono** e **Mute** spenti e il fader a 0 dB. |
| **Hardware Out → A1**, in alto a destra | Per usare Banana solo per il microfono, lascia A1 senza dispositivo. Se è assegnato, scegli **Remove Device Selection**. In Windows mantieni le cuffie o gli altoparlanti abituali come uscita. |

Quando parli, controlla che si muovano le barre del microfono e di B1. È normale che i due lati di B1 si muovano insieme in Banana, perché Parallax interviene dopo il mixer.

### 3. Applica Parallax a Voicemeeter Out B1

1. Apri **Equalizer APO → Device Selector → Capture devices** e abilita **Voicemeeter Out B1 (VB-Audio Voicemeeter VAIO)**. Puoi mantenere gli effetti già configurati sul microfono. Conferma e riavvia se richiesto.
2. Nelle proprietà di registrazione di Windows verifica che B1 usi **2 canali a 48.000 Hz**. Il microfono può restare mono.
3. Nel **Configuration Editor** di Equalizer APO apri `C:\Program Files\EqualizerAPO\config\config.txt`. Aggiungi questa riga **prima di qualsiasi filtro `Device:`**, compreso quello del microfono. Mantieni il resto del file.

   ```text
   Include: Parallax-B1.txt
   ```

4. Se la riga inizia con `#`, rimuovi il simbolo per attivarla. Salva con **Ctrl+S**. Il profilo carica già la DLL su B1, quindi evita di aggiungere una seconda istanza di Parallax.

Il profilo incluso nell’archivio usa **Full Auto Pan** con **Pan Depth** e **Mix** al 100%, **Rate** libero a 0,25 Hz, **Mono Check** spento e **Output Gain** a −6,1 dB. Per cambiare la velocità apri il filtro VST in `Parallax-B1.txt`, regola **Rate**, applica e salva. A 0,5 Hz il ciclo dura due secondi.

### 4. Configura Discord e prova la chiamata

1. Sul client che invia la voce apri **Impostazioni utente → Voce e video**. Scegli **Voicemeeter Out B1** come ingresso e le cuffie come uscita.
2. Espandi le impostazioni vocali avanzate e disattiva **Bypass System Audio Input Processing**. Per la prima prova disattiva anche Krisp, cancellazione dell’eco e controllo automatico del guadagno, se disponibili.
3. Esci e rientra nella chiamata. Chiudi gli editor, lascia Banana aperto e parla per almeno otto secondi. Chiedi a chi ascolta di usare cuffie stereo. Se provi con un secondo account, silenzia il suo microfono e lascia attivo l’ascolto.
4. Con il profilo iniziale la voce passa **da destra a sinistra in due secondi e torna a destra in altri due**. Se ascolti direttamente dal microfono, senti la voce prima che Parallax applichi il pan. Per giudicare il risultato ascolta dal lato ricevente.

### Se qualcosa non funziona

| Sintomo | Cosa controllare |
| --- | --- |
| Il nome del microfono resta rosso e B1 è fermo | In **Stereo Input 1** rimuovi la selezione, scegli di nuovo il microfono sotto MME e usa **Menu → Restart Audio Engine**. |
| L’audio del PC sparisce | Libera **Hardware Out → A1** e riseleziona l’uscita fisica in Windows. Le versioni recenti di Banana funzionano anche senza A1 grazie al [clock interno](https://voicemeeter.com/voicemeeter-updates-february-2024/). |
| La voce resta al centro | Verifica che il profilo sia attivo prima di `Device:`, che **Mono** sia spento sul master B1 e che il bypass di Discord sia disattivato. Controlla che il client invii effettivamente due canali e che l’ascoltatore abbia disattivato l’audio mono. |

Per usare **B2**, sostituisci B1 con B2 sulla striscia del microfono, sul master, nel Device Selector e nell’ingresso di Discord. Copia e includi `Parallax-B2.txt` al posto del profilo B1. La [guida ai profili B1/B2](docs/voicemeeter.md) spiega anche come esportare le regolazioni dalla DLL.

## Esempi audio e preset

Per sentire il movimento in cuffia, ascolta la [voce con Full Auto Pan](docs/audio/voce-parallax-full-pan.wav). Puoi confrontare anche la [demo di movimento stereo](docs/audio/voce-auto-pan-demo.wav) con la sua [somma mono](docs/audio/voce-auto-pan-somma-mono.wav).

Per usare la [moodboard](docs/moodboard.html) e il [confronto interattivo](docs/fasi-6-8/confronto.html), scarica il repository e apri le pagine HTML in locale mantenendo la struttura delle cartelle.

| Sorgente | Originale mono | Prototipo | Motore adattivo |
| --- | --- | --- | --- |
| Voce | [WAV](docs/audio/voce-mono.wav) | [Stereo](docs/fase-5/voce-parallax.wav) · [Somma](docs/fase-5/voce-somma.wav) | [Stereo](docs/fasi-6-8/voce-parallax.wav) · [Somma](docs/fasi-6-8/voce-somma.wav) |
| Chitarra | [WAV](docs/audio/chitarra-mono.wav) | [Stereo](docs/fase-5/chitarra-parallax.wav) · [Somma](docs/fase-5/chitarra-somma.wav) | [Stereo](docs/fasi-6-8/chitarra-parallax.wav) · [Somma](docs/fasi-6-8/chitarra-somma.wav) |
| Pad | [WAV](docs/audio/pad-mono.wav) | [Stereo](docs/fase-5/pad-parallax.wav) · [Somma](docs/fase-5/pad-somma.wav) | [Stereo](docs/fasi-6-8/pad-parallax.wav) · [Somma](docs/fasi-6-8/pad-somma.wav) |

Confronta i goniometri del [prototipo](docs/fase-5/goniometro.png) e del [motore adattivo](docs/fasi-6-8/goniometro.png). Per provare le impostazioni nel plugin, scarica i [sette preset XML](docs/fasi-9-10/Parallax-0.5-preset-XML.zip) e segui la [guida ai preset](docs/editor-preset.md).

**Ascolta i preset** · [Vocal Close](docs/fasi-9-10/vocal-close.wav) · [Vocal Wide](docs/fasi-9-10/vocal-wide.wav) · [Acoustic Guitar](docs/fasi-9-10/acoustic-guitar.wav) · [Synth Pad](docs/fasi-9-10/synth-pad.wav) · [Drum Room](docs/fasi-9-10/drum-room.wav) · [Broadcast Safe](docs/fasi-9-10/broadcast-safe.wav) · [Extreme FX](docs/fasi-9-10/extreme-fx.wav)

## Compilazione e test

Il [workflow GitHub Actions](.github/workflows/build.yml) prepara JUCE 8, compila in Debug e Release su Windows x64 ed esegue CTest. Un job Linux prova il VST3 in Ardour. La [guida alle build](docs/build.md) descrive i test e il download dei pacchetti da **Artifacts**. Le build macOS sono rinviate alla fine del progetto.

Parallax include un editor vettoriale, sette preset, Auto e Reference Match insieme a [analisi e movimento su due bande](docs/motore-adattivo.md), protezione dei transienti, controllo adattivo della larghezza, ascolto mono e misura della correlazione. Per un primo confronto lasciare Width al 100% e alternare Mix fra 0 e 100%. La DLL VST2 espone due ingressi e due uscite.

| Uso | File nel pacchetto completo |
| --- | --- |
| Filtro VST di Equalizer APO x64 | `VST2/Parallax.dll` |
| DAW compatibile con VST3 | Cartella completa `VST3/Parallax.vst3` |
| Applicazione autonoma | `Standalone/Parallax.exe` |
| VB-CABLE ed effetti locali o Bridge | `Mic/ParallaxMic.exe` |

Gli strumenti per le prestazioni e i rapporti di stabilità sono nella cartella `Profile` degli artefatti Windows Release di GitHub Actions.

Il test automatico VST2 usa un host di prova indipendente. Durante una prova dal vivo con un microfono mono ed Equalizer APO a 48 kHz abbiamo misurato il movimento su B1 e confermato l’ascolto stereo in chiamata. Restano da verificare B2 in diretta e la latenza dell’intero percorso.

Per riprodurre le build Windows x64 con CMake, gli strumenti C++ di Visual Studio e Python x64 3.9 o successivo, eseguire da PowerShell nella radice del progetto.

```powershell
cmake -S . -B build -A x64 -DBUILD_TESTING=ON
cmake --build build --config Debug --parallel 3
ctest --test-dir build -C Debug --output-on-failure --no-tests=error
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure --no-tests=error
```
