# Parallax 1.4.0

## Multi-Voice Spatial Engine

- Apri **Scena 3D → Multi-Voice** e scegli **Quad Orbit** per sentire la voce ruotare da quattro direzioni in cuffia. Prova **Chaos** con otto copie per farle muovere a velocità diverse.
- Le otto modalità sono Double Orbit, Quad Orbit, Cross Orbit, Swarm, Black Hole, Voice Tornado, Mirror Motion e Chaos. Puoi regolare il movimento del gruppo o personalizzare le singole copie A–H.
- Per la voce principale puoi mantenere **Originale** o scegliere Percorso breve, Giro completo, Giri multipli, Orbita infinita, Boomerang e Vortice. Velocità, accelerazione e verso sono regolabili.

## Calibrazione e protezioni

- In **Assistente → Calibra voce** parla per quattro secondi. Controlla i suggerimenti per larghezza, movimento e protezioni prima di applicarli.
- **Bass Mono** attenua meglio le basse frequenze nel segnale direzionale delle modalità 3D. Larghezza e protezioni rimangono regolabili quando la scena sospende il pan automatico.
- I preset XML v8 salvano 140 parametri. Le sessioni della 1.3 e i preset precedenti alla 1.4 mantengono la rotazione originale e si aprono con Multi-Voice spento.

## Prestazioni

Il motore elabora le copie in gruppi di quattro con SSE2 su x64. Il percorso diretto mantiene zero campioni di latenza aggiunta. Nella prova offline su Windows 11 con Ryzen 5 3600X, 20 istanze, otto copie in Chaos, 48 kHz e buffer da 128 campioni, il 99° percentile per istanza è stato di 51,9 µs (1,946% del tempo del blocco). Su 22.500 gruppi di 20 chiamate, 13 hanno superato la scadenza. Resta da verificare la continuità con microfono in diretta in DAW.

## Download Windows x64

- **Parallax-1.4.0-Windows-x64.zip** contiene VST3, Standalone, Parallax Mic, la DLL VST2 e i profili B1/B2.
- **Parallax-1.4.0-Voicemeeter-x64.zip** contiene la DLL VST2 per Equalizer APO, i profili B1/B2 e le guide.

I binari sono privi di firma digitale. Il driver sperimentale resta separato e facoltativo.

[Guida a Multi-Voice](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.4.0/docs/scena-3d.md#multi-voice-spatial-engine) · [Calibrazione vocale](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.4.0/docs/editor-preset.md#calibrazione-vocale) · [Guida rapida](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.4.0/docs/inizia.md)

# Parallax 1.3.0

## Scena 3D per cuffie

- Posiziona la voce e tre copie nella mappa interattiva. Trascina un punto per cambiare direzione e distanza. Tieni premuto Maiusc per regolare l'altezza.
- Scegli fra sei traiettorie e controlla il movimento con volume, tono, brillantezza e ritmo del parlato. Movimento vocale e Voice Object Engine hanno interruttori indipendenti.
- Regola il ritardo, l'intonazione, il livello e l'orbita di ogni copia. La protezione adattiva limita il segnale laterale in tre bande.
- I nuovi controlli partono spenti. Le sessioni e i preset precedenti mantengono le impostazioni. Il percorso diretto resta a zero campioni di latenza.
- Alla riapertura di una sessione VST3 il caricamento del programma di fabbrica attende lo stato personalizzato prima di notificare i parametri all'host.
- Il motore elabora insieme le catene all-pass e le bande di protezione su x64. Riutilizza i coefficienti delle copie ferme e seleziona il percorso della scena a inizio blocco quando i parametri sono stabili.

## Download Windows x64

- **Parallax-1.3.0-Voicemeeter-x64.zip** contiene la DLL VST2 per Equalizer APO, i profili B1/B2 e le guide.
- **Parallax-1.3.0-Windows-x64.zip** include anche VST3, Standalone e Parallax Mic.

I binari sono privi di firma digitale. Il driver sperimentale per laboratorio è distribuito separatamente. Per usare la DLL con Voicemeeter il driver Parallax è facoltativo.

[Guida alla Scena 3D](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.3.0/docs/scena-3d.md) · [Guida rapida](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.3.0/docs/inizia.md)

# Parallax 1.2.0

## Novità

- **Posizione fissa** permette di inviare la voce solo a sinistra, al centro, solo a destra o in un punto intermedio. Disattivala per riprendere il movimento precedente. Serve un percorso stereo fino all'ascoltatore.
- **Italiano e inglese** sono disponibili dall'ingranaggio IT / EN. L'editor ricorda la lingua separatamente dai preset e dall'automazione.
- La barra dell'editor mostra la nuova icona di Parallax a tutte le dimensioni.
- I preset XML v5 salvano anche la posizione. I preset v1–v4 si aprono con Posizione fissa disattivata.

## Download per Windows x64

| Archivio | Contenuto |
| --- | --- |
| `Parallax-1.2.0-Voicemeeter-x64.zip` | DLL VST2 per Equalizer APO, profili B1/B2 e guida. |
| `Parallax-1.2.0-Windows-x64.zip` | Pacchetto completo con VST2, VST3, Standalone e Parallax Mic. |

Chiudi gli host prima di aggiornare e conserva i profili personalizzati. Estrai un solo archivio e apri `LEGGIMI.md`. I binari sono privi di firma digitale. Il driver sperimentale è facoltativo e viene distribuito separatamente per le prove in laboratorio.

[Guida rapida](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.2.0/docs/inizia.md) · [Posizione, lingua e preset](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.2.0/docs/editor-preset.md)

# Parallax 1.1.0

## Download per Windows x64

| Archivio | Quando sceglierlo |
| --- | --- |
| `Parallax-1.1.0-Voicemeeter-x64.zip` | Per Equalizer APO con Voicemeeter Banana. Include la DLL VST2, i profili B1 e B2 e la guida. |
| `Parallax-1.1.0-Windows-x64.zip` | Per il pacchetto completo con VST2, VST3, Standalone e Parallax Mic. |

Estrai un solo ZIP e apri `LEGGIMI.md`. Prima di aggiornare chiudi gli host e conserva una copia della DLL e dei profili personalizzati. I binari sono privi di firma digitale. Il driver sperimentale ha una pre-release separata ed è facoltativo per l'uso di Parallax.

## Novità

**Live / I/O** aggiunge Neural Stereo, Artifact Guard, Live Mode, quattro scene, comandi MIDI e OSC locali e sincronizzazione tramite cartella cloud. Reference Match acquisisce anche il bilanciamento stereo per banda. I bus 5.1 e 7.1.2 consentono il posizionamento su diffusori, con LFE opzionale.

Il selettore **Spatial Mode** aggiunge il posizionamento binaurale 3D, le orbite 4D e 8D e l'ascolto Ambisonics con HRTF parametrica. Gli host che negoziano bus AmbiX del primo ordine possono anche codificare e decodificare quattro canali. Le sessioni della 1.0 e i preset XML precedenti si aprono in Stereo.

Il selettore dei preset risponde subito. Un secondo clic su **Personalizzato** chiude il menu senza modificare i parametri o la cronologia.

## Compatibilità

La DLL per Equalizer APO usa due canali. Per le uscite multicanale serve una DAW compatibile. Il bed PCM 7.1.2 richiede un renderer esterno per il mastering Atmos. La sincronizzazione delle scene usa il client cloud dell'utente. Il modello neurale gira in locale ed è stato addestrato su descrittori sintetici.

[Guida rapida](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.1.0/docs/inizia.md) · [Audio spaziale](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.1.0/docs/spaziale.md) · [Live e MIDI](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.1.0/docs/live.md)

# Parallax 1.0.0

Prima release per **Windows x64**. Parallax trasforma un ingresso mono in pseudo-stereo in tempo reale. Con **Full Auto Pan** la voce può spostarsi completamente da un lato all’altro anche a editor chiuso.

## Quale archivio scaricare

| Archivio | Contenuto |
| --- | --- |
| `Parallax-1.0.0-Voicemeeter-x64.zip` | DLL VST2 per Equalizer APO, profili B1 e B2 e guida. Per Discord con Voicemeeter Banana basta questo archivio. |
| `Parallax-1.0.0-Windows-x64.zip` | Tutto il pacchetto Voicemeeter, VST3, Standalone e Parallax Mic con effetti locali o Bridge per VB-CABLE. |

Estrai lo ZIP e apri `LEGGIMI.md`. Puoi verificare i download con `SHA256SUMS.txt`.

## Funzioni principali

- Controlli di larghezza, movimento, velocità, direzione e profondità del pan.
- Protezione dei bassi e dei transienti, controllo della correlazione e ascolto mono.
- Sette preset di fabbrica, confronto A/B, curva di movimento disegnabile e salvataggio dei parametri.
- Profili Equalizer APO per Voicemeeter Banana e modalità Bridge di Parallax Mic per VB-CABLE.

## Compatibilità e limiti

Per Discord serve un client che trasmetta la voce in stereo. Disattiva **Bypass System Audio Input Processing** sul client che invia la voce. La [guida a B1 e B2](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.0.0/docs/voicemeeter.md) descrive il collegamento. Il movimento è stato confermato in chiamata su B1. B2 è stato provato in un host VST2 di test.

Distribuzione portatile, con binari senza firma digitale. Il driver sperimentale Parallax, Voicemeeter, VB-CABLE ed Equalizer APO sono esclusi dagli ZIP. La versione 1.0.0 distribuisce i binari per Windows x64. La latenza totale dipende anche da dispositivi, buffer e applicazioni.

[Guida rapida](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.0.0/docs/inizia.md) · [Codice sorgente](https://github.com/ImHisako/Parallax-Pseudo-Stereo/tree/v1.0.0) · [Compilazione e test](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.0.0/docs/build.md)
