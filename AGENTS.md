# Parallax-Pseudo-Stereo

Queste istruzioni valgono per tutto il repository. Usa [la roadmap](next_gen_pseudo_stereo_todo.md) per individuare la fase di lavoro, le attività aperte e i criteri di rilascio.

## Obiettivo

Progetta Parallax per l'**elaborazione audio in tempo reale (real-time)** fin dal primo prototipo. Chi parla, canta o suona deve poter ascoltare e trasmettere il segnale pseudo-stereo del microfono mentre lo produce, regolando larghezza e movimento senza interrompere il flusso. Il motore deve funzionare anche con l'editor chiuso e senza il tempo musicale di una DAW.

Segui la [specifica di prodotto](docs/prodotto.md) per i budget di CPU e latenza. Mantieni naturale il timbro, stabile la somma mono e centrati i bassi.

## Come procedere

- Prima di modificare il progetto, confronta la voce della roadmap con i file presenti. Le caselle descrivono il lavoro previsto e possono essere indietro rispetto al codice.
- Limita ogni intervento all'obiettivo richiesto e alle sue dipendenze. Se manca un prerequisito, realizza il minimo necessario per verificare la modifica.
- Mantieni la roadmap come unica checklist. Spunta una voce solo quando hai completato e verificato l'attività corrispondente. Lascia aperte le prove di ascolto e in DAW che non hai eseguito.
- Documenta in italiano le decisioni che incidono sul suono, sulla compatibilità o sulle prestazioni. Mantieni i nomi dei parametri coerenti con la roadmap.
- Per la ricerca della fase 1, raccogli gli appunti in `Study/` con un file Markdown per categoria. Indica per ciascuna tecnica come incide sulla latenza e sul costo di elaborazione in tempo reale.

## Priorità per fase

| Fasi | Risultato da ottenere |
| --- | --- |
| 0–2 | Definire casi d'uso, formati, piattaforme, budget CPU e latenza. Disegnare i percorsi dry e wet, l'ordine degli stadi e i punti di misura. |
| 3–5 | Aprire il plugin vuoto in una DAW, collegare parametri e stato, poi verificare il primo prototipo mono → stereo. |
| 6–8 | Aggiungere analisi, decorrelazione multibanda, movimento sincronizzabile e protezioni per bassi, correlazione e livello di uscita. |
| 9–10 | Collegare interfaccia scalabile, misuratori, preset e modalità Auto al motore audio. |
| 11–13 | Misurare prestazioni e latenza, verificare gli host supportati e completare la checklist di rilascio prima della distribuzione. |
| 14 | Tenere separati dalla versione 1.0 gli sviluppi futuri, tra cui modelli neurali, audio immersivo, MIDI, OSC e sincronizzazione cloud. |

## Progetto e build

- Automatizza il setup del progetto, la compilazione e i test in un workflow GitHub Actions, come previsto nella fase 3.
- Per il setup usa C++, JUCE 8 e CMake con `juce_add_plugin`. Configura l'effetto con `IS_SYNTH FALSE`, `NEEDS_MIDI_INPUT FALSE` e `COPY_PLUGIN_AFTER_BUILD TRUE`.
- Compila VST3, Standalone e la DLL VST2 per gli host legacy come Equalizer APO su Windows x64. Mantieni unico il processore JUCE per tutti i formati. Usa Linux per il test del VST3 in Ardour. Mantieni AU configurato in CMake e rimanda alla fine del progetto i job e le verifiche macOS Intel e Apple Silicon. AAX e CLAP sono previsti per la distribuzione.
- Organizza il codice di integrazione con JUCE in `Source/`, gli algoritmi audio in `DSP/`, l'interfaccia in `GUI/`, le prove in `Tests/` e i preset in `Presets/`. Crea le cartelle quando servono.
- Tieni i file generati fuori dai sorgenti. Quando introduci `CMakeLists.txt`, documenta nel README i comandi verificati per configurare, compilare in Debug e Release ed eseguire i test.

## Motore audio

- Per il primo prototipo duplica l'ingresso mono su L e R. Conserva una copia dry e applica al ramo wet una cascata di 3–5 filtri all-pass per canale con coefficienti diversi tra L e R. Esegui il mix dry/wet prima del guadagno di uscita.
- Verifica sempre la somma mono. Due catene all-pass possono produrre cancellazioni quando si sommano i canali. Valuta anche l'effetto di eventuali ritardi Haas e l'allineamento temporale dei percorsi dry e wet.
- Per l'elaborazione adattiva misura la correlazione L/R e riduci gradualmente la larghezza quando scende troppo. Evita oscillazioni udibili del livello. Preserva l'attacco dei transienti ed escludi dal movimento le frequenze sotto la soglia di `Bass Mono`.
- Prealloca buffer e strutture di analisi in `prepareToPlay`. In `processBlock` evita allocazioni, lock, I/O e chiamate alla GUI. Trasferisci ai misuratori solo i dati necessari senza bloccare il thread audio.
- Gestisci cambi di frequenza di campionamento e blocchi di dimensione variabile. Consegna ogni blocco entro il tempo disponibile. Il percorso in diretta deve aggiungere 0 campioni di latenza. Usa solo dati già disponibili per l'analisi e verifica la latenza effettiva oltre a quella dichiarata all'host.

## Parametri e stato

Usa `AudioProcessorValueTreeState` per parametri, automazione e ripristino dello stato. Mantieni stabili gli identificatori usati da sessioni e preset.

- **Spazio e movimento** — `Width` (0–200%), `Motion` (0–100%), `Rate` sincronizzabile al tempo, `Depth` e `Character`.
- **Protezione** — `Bass Mono` con frequenza regolabile, `Transient Preserve` e `Mono Safe`.
- **Uscita** — `Mix` dry/wet e `Output Gain`.

Applica lo smoothing ai valori continui e gestisci le transizioni dei controlli discreti senza introdurre click. Verifica anche le variazioni impartite dalla DAW.

## Verifiche prima della consegna

Scegli le prove pertinenti alla modifica e riporta quali hai eseguito, con risultati ed eventuali limiti.

- **DSP** — Prova silenzio, impulso, segnale a fondo scala e componente continua. Controlla clipping, valori non finiti, denormal e discontinuità durante automazione e bypass.
- **Ascolto** — Confronta dry, stereo elaborato e somma mono `(L + R) / 2` a livelli comparabili su voce, chitarra acustica e synth pad. Aggiungi la batteria per i transienti. Controlla fase e correlazione con goniometro e misuratore L/R.
- **Uso in diretta** — Prova il microfono in monitoraggio continuo, anche con l'editor chiuso. Varia i parametri e il bypass durante l'ascolto. Controlla click, interruzioni e latenza aggiunta. Tieni distinte le prove dal vivo dai confronti su file.
- **Integrazione** — Prova i layout supportati, più frequenze di campionamento e dimensioni del buffer. Verifica automazione, richiamo dei preset e riapertura di una sessione nella DAW.
- **Prestazioni** — Per l'ottimizzazione misura la CPU in Release con 20 istanze e annota host, hardware, frequenza di campionamento, dimensione del buffer e latenza.
