# Parallax · Parametri e stato

Il [motore adattivo](motore-adattivo.md) funziona anche a editor chiuso. Parallax 1.4.0 espone 140 parametri, mantenendo gli ID e l'ordine degli 80 della 1.3. Per il primo ascolto in Stereo lasciare Width al 100%, confrontare Mix a 0 e 100% e alzare Motion su una sorgente con armoniche alte. Con Mono Check si ascolta il centro su entrambi i canali.

## Identificatori e valori iniziali

L'indice serve agli host VST2. Gli ID di [Parameters.h](../Source/Parameters.h) identificano i parametri nello stato e in JUCE. Conservare entrambi nei futuri aggiornamenti.

| Indice | Controllo | ID | Valori | Iniziale |
| --- | --- | --- | --- | --- |
| 0 | Width | `width` | 0–200% | 100% |
| 1 | Motion | `motion` | 0–100% | 0% |
| 2 | Rate | `rate` | 0,01–10 Hz | 0,25 Hz |
| 3 | Depth | `depth` | 0–100% | 50% |
| 4 | Character | `character` | Natural, Soft, Diffuse | Natural |
| 5 | Bass Mono | `bassMono` | 20–500 Hz | 120 Hz |
| 6 | Transient Preserve | `transientPreserve` | 0–100% | 75% |
| 7 | Mono Safe | `monoSafe` | Spento, acceso | Acceso |
| 8 | Mix | `mix` | 0–100% | 100% |
| 9 | Output Gain | `outputGain` | −24…+12 dB | 0 dB |
| 10 | Rate Sync | `rateSync` | Free, 1/1, 1/2, 1/4, 1/8, 1/16 | Free |
| 11 | Shape | `shape` | Sine, Triangle, Square, Random, Draw | Sine |
| 12 | Phase Offset | `phaseOffset` | 0–360° | 180° |
| 13 | Humanize | `humanize` | 0–100% | 0% |
| 14 | One Shot | `oneShot` | Spento, acceso | Spento |
| 15 | Trigger | `trigger` | Cambio di stato | Spento |
| 16 | Low Motion | `lowMotion` | 0–100% | 0% |
| 17 | High Motion | `highMotion` | 0–100% | 100% |
| 18 | Mono Check | `monoCheck` | Spento, acceso | Spento |
| 19–26 | Curve 1–8 | `curve0`…`curve7` | −100…+100%, passo 1 | 0, 71, 100, 71, 0, −71, −100, −71 |
| 27 | Auto | `autoMode` | Spento, acceso | Spento |
| 28 | Reference Match | `referenceMatch` | Spento, acceso | Spento |
| 29 | Reference S/M | `referenceDb` | −42…0 dB, passo 0,1 | −15 dB |
| 30 | Full Auto Pan | `fullAutoPan` | spento o acceso | spento |
| 31 | Pan Depth | `panDepth` | 0…100%, passo 0,1 | 100% |
| 32 | Reverse | `panReverse` | spento o acceso | spento |
| 33 | Spatial Mode | `spatialMode` | Stereo, 3D Binaural, 4D Orbit, 8D Orbit, Ambisonics | Stereo |
| 34 | Azimuth | `azimuth` | −180…180°, passo 1° | +35° |
| 35 | Elevation | `elevation` | −90…90°, passo 1° | 0° |
| 36 | Neural Stereo | `neuralStereo` | spento o acceso | spento |
| 37 | Artifact Guard | `artifactGuard` | spento o acceso | spento |
| 38 | Live Mode | `liveMode` | spento o acceso | spento |
| 39 | Reference Tilt | `referenceTilt` | −12…12 dB, passo 0,1 | 0 dB |
| 40 | LFE Send | `lfeSend` | 0…100%, passo 1 | 0% |
| 41 | Fixed Position | `fixedPan` | spento o acceso | spento |
| 42 | Voice Pan | `voicePan` | −100…+100%, passo 1 | 0% |
| 43–46 | 3D Scene, Voice Object Engine, Voice Motion, Smart Guard | `sceneOn`, `objectEngine`, `voiceMotion`, `smartGuard` | interruttori indipendenti | spenti |
| 47 | Trajectory | `scenePath` | Fissa, Orbita, Otto, Spirale, Deriva, Disegno | Fissa |
| 48 | Speed | `sceneRate` | 0,01…3 Hz | 0,18 Hz |
| 49–51 | Size, Focus, Doppler | `sceneSize`, `sceneFocus`, `doppler` | 0…100% | 35%, 80%, 0% |
| 52–55 | Movimento vocale | `levelDrive`, `pitchDrive`, `toneDrive`, `pulseDrive` | −100…100% | 65%, 60%, 50%, 55% |
| 56–58 | Voce principale | `mainAz`, `mainEl`, `mainDist` | ±180°, ±90°, 0,30…6 m | 30°, 0°, 1 m |
| 59–65 | Copia A | `objAAz`, `objAEl`, `objADist`, `objALevel`, `objADelay`, `objAPitch`, `objASpeed` | come la voce, poi 0…100%, 0…400 ms, ±12 semitoni, ±2 Hz | 65°, −12°, 1,3 m, 34%, 19 ms, −3, 0 Hz |
| 66–72 | Copia B | stessi suffissi con prefisso `objB` | come A | −62°, 23°, 1,5 m, 30%, 32 ms, +4, 0 Hz |
| 73–79 | Copia C | stessi suffissi con prefisso `objC` | come A | 142°, 10°, 2,4 m, 23%, 175 ms, 0, 0,13 Hz |
| 80 | Rotation Mode | `rotationMode` | Originale, Percorso breve, Giro completo, Giri multipli, Orbita infinita, Boomerang, Vortice | Originale |
| 81 | Rotation Acceleration | `rotationAccel` | 0,1…12 giri/s² | 1 |
| 82 | Rotation Direction | `rotationDirection` | Antiorario, Orario | Antiorario |
| 83 | Rotation Turns | `rotationTurns` | 2…8 | 3 |
| 84 | Restart Rotation | `rotationRestart` | ogni cambio di stato riavvia i giri finiti | spento |
| 85 | Multi-Voice Mode | `multiMode` | Spento, Double Orbit, Quad Orbit, Cross Orbit, Swarm, Black Hole, Voice Tornado, Mirror Motion, Chaos | Spento |
| 86 | Number of copies | `multiCount` | 2…8 in Swarm, Black Hole, Voice Tornado e Chaos | 6 |
| 87–88 | Velocità comune e distribuzione a 360° | `multiSync`, `multiAuto` | interruttori indipendenti | accesi |
| 89–95 | Copia D | stessi suffissi di A con prefisso `objD` | come A | −145°, −15°, 1,6 m, 31%, 47 ms, 0, −0,18 Hz |
| 96–102 | Copia E | prefisso `objE` | come A | −15°, 33°, 1,1 m, 27%, 56 ms, 0, 0,23 Hz |
| 103–109 | Copia F | prefisso `objF` | come A | 110°, −26°, 1,8 m, 28%, 67 ms, 0, −0,28 Hz |
| 110–116 | Copia G | prefisso `objG` | come A | −100°, 6°, 2,1 m, 25%, 78 ms, 0, 0,31 Hz |
| 117–123 | Copia H | prefisso `objH` | come A | 28°, 17°, 1,4 m, 26%, 91 ms, 0, −0,12 Hz |
| 124–139 | Inclinazione e percorso per copia A–H | coppie da `objATilt`, `objAPath` a `objHTilt`, `objHPath` | ±90° e Da modalità, Orbita, Otto, Spirale, Disegno | 0°, Da modalità |

La [scena 3D](scena-3d.md) riutilizza gli otto punti della curva Draw. Tutti i nuovi parametri accettano automazione, A/B e OSC. Le posizioni animate sono transitorie e non scrivono automazione nell'host.

Con [Posizione fissa](editor-preset.md#posizione-della-voce) attiva, Parallax prende la media M dell'ingresso stereo o il microfono mono e applica il guadagno di uscita. Dato p = Voice Pan / 100, i canali prima del limiter sono L = M × (1 − p) e R = M × (1 + p). La media resta M. Agli estremi l'ampiezza sul lato attivo raddoppia, quindi conviene lasciare 6,1 dB di margine. Il limiter resta operativo.

Il passaggio dura 20 ms senza ritardare il segnale. La posizione fissa prevale su Mix, Bass Mono, pan automatico e spazializzazione, lasciando intatte le rispettive regolazioni. Prova mono e bypass restano a valle. La funzione è disponibile per ingresso mono o stereo e uscita stereo. I bus AmbiX e le uscite multicanale conservano il proprio posizionamento.

Il pannello [Live / I/O](live.md) contiene i parametri da 36 a 40. Le porte e la cartella sono scelte locali, escluse dai preset.

La [guida all'audio spaziale](spaziale.md) descrive i controlli disponibili per ogni bus, la precedenza su Full Auto Pan e il ruolo di Depth nelle orbite 8D.

[Parallax Mic](microfono.md) parte da Init con Full Auto Pan acceso e Output Gain a −6,1 dB.

La [guida ai preset](editor-preset.md) descrive Auto, l'acquisizione del riferimento e il confronto A/B.

Le altre percentuali e il guadagno avanzano a passi di 0,1. Rate usa 0,01 Hz, Bass Mono 1 Hz. In Stereo, Width regola solo il segnale laterale aggiunto. Il movimento parte spento.

## Tempo e transizioni

`Rate Sync` conserva la scelta ritmica e il valore di `Rate` libero separatamente. A 120 BPM le cinque divisioni corrispondono rispettivamente a 0,5, 1, 2, 4 e 8 Hz. In assenza di un tempo valido il processore usa automaticamente Rate. Tornando a Free ritrova il valore scelto. La sincronizzazione segue la frequenza senza riallineare la fase al trasporto. Il limite in sync è 40 Hz.

Per disegnare una curva trascinare sul grafico in basso. Si attiva Draw e l'ultimo punto coincide con il primo. L'offset di 180° dà la massima escursione per una sinusoide. A 0° le due traiettorie coincidono e il movimento si annulla. One Shot esegue un ciclo quando viene attivato. Ogni pressione di Trigger inverte il valore e riparte dall'inizio. In automazione mantenere ogni stato per almeno un blocco audio. Impostare Motion e Depth prima di avviare il ciclo.

Ogni blocco acquisisce i valori atomici di JUCE. Il motore avanza le rampe per campione in 20 ms, cioè 960 campioni a 48 kHz. Un cambio di bersaglio parte dal valore raggiunto in quel momento. Il guadagno varia in ampiezza lineare, Mono Safe tra 0 e 1, Rate Sync sulla frequenza effettiva. Character dispone di tre pesi separati per la dissolvenza tra profili. La rampa non richiede ritardo del segnale.

## Stato dell'istanza

Lo stato `ParallaxState` versione 10 contiene i 140 valori di `AudioProcessorValueTreeState`. Il salvataggio usa una copia dello stato. Il ripristino controlla versione, ID e valori prima di applicare l'intero insieme. Le sessioni in versione 1, 2, 3, 4, 5, 6, 7, 8 o 9 recuperano rispettivamente gli 11, 27, 30, 33, 36, 41, 43, 80 o 85 valori originali e inizializzano gli altri ai valori di fabbrica. Uno stato vuoto della fase 3 lascia invariati i valori correnti. La fase dell'orbita, la posizione di riproduzione, il BPM dell'host e le rampe in corso sono transitori.

La DLL VST2 scambia valori normalizzati e blocchi di stato con l'host. La versione VST3 usa il wrapper JUCE. La [suite di test](build.md) comprende un ripristino su una seconda istanza, una prova di automazione VST2 su Windows e la riproduzione di una curva VST3 nella DAW Ardour.
