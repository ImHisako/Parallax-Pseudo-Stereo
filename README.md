<a href="docs/brand/Parallax.png"><img align="right" width="100" src="docs/brand/Parallax-icon.png" alt="Logo di Parallax"></a>

# Parallax

**Italiano** · [English](README.en.md) · [Parallax 1.4.0](CHANGELOG.md) · Windows x64 · VST2 · VST3 · Standalone

**Parallax è un effetto di pseudo-stereo e audio binaurale in tempo reale.** Con un solo microfono mono puoi allargare la voce, spostarla intorno a chi ascolta o lasciare che siano il tono e il ritmo del parlato a guidarla. Il motore continua a funzionare a editor chiuso, anche senza una DAW.

**[Scarica per Windows x64](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.4.0/Parallax-1.4.0-Windows-x64.zip)** · [DLL per Equalizer APO e Voicemeeter](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.4.0/Parallax-1.4.0-Voicemeeter-x64.zip) · [Ascolta la demo in cuffia · 20 s](docs/1.3/voce-scena-3d.wav)

[![Scena 3D di Parallax 1.3.0 con la voce principale, le tre copie, la curva disegnata e i controlli del movimento vocale](docs/1.3/scena-3d.png)](docs/scena-3d.md)

| **0 campioni** | **20 istanze** | **1,946% per istanza** | **13 gruppi fuori tempo** |
| :---: | :---: | :---: | :---: |
| Latenza aggiunta al segnale diretto | Chaos con otto copie | Tempo per blocco al 99° percentile | Su 22.500 gruppi di 20 chiamate |

Misure offline su Windows 11 x64 con Ryzen 5 3600X, 48 kHz e buffer da 128 campioni. [Protocollo e risultati Multi-Voice](docs/scena-3d.md#multi-voice-ottimizzato-su-windows-x64)

[Installazione](#installazione-su-windows-x64) · [Primo ascolto](#primo-ascolto) · [Scena 3D](#scena-3d-e-movimento-vocale) · [Modalità spaziali](#dal-pan-alle-uscite-immersive) · [Live e MIDI](#live-midi-e-osc) · [Discord](#voce-stereo-su-discord-con-voicemeeter-banana) · [Preset](#esempi-audio-e-preset) · [Compilazione](#compilazione-e-test)

## Una frase, tre modi di muoverla

[**Ascolta la demo stereo**](docs/1.3/voce-scena-3d.wav) con le cuffie. Sentirai tre volte la [stessa registrazione mono](docs/audio/voce-mono.wav). Segui la voce durante le pause e all’inizio delle sillabe.

| Inizio | Cosa cambia | Cosa ascoltare |
| ---: | --- | --- |
| **0,00 s** | Traiettoria **Otto** | La voce percorre una curva prestabilita in orizzontale e in altezza. |
| **6,75 s** | Si aggiunge **Movimento vocale** | L’accento, il tono e la brillantezza della frase modificano il percorso. |
| **13,50 s** | Entra **Voice Object Engine** | Tre copie con posizioni, ritardi e intonazioni diverse si affiancano alla voce principale. |

![Livelli dei canali nella demo. A 3,6 secondi di ciascuna ripetizione prevale la destra di 4,5 dB nella prima, poi la sinistra di 2,5 e 2,2 dB.](docs/1.3/bilanciamento.svg)

Prova a confrontare **3,60 s** e **10,35 s** nel file. È lo stesso istante della frase. Con la sola traiettoria il canale destro prevale di **4,5 dB**. Attivando il movimento vocale prevale invece il sinistro di **2,5 dB**. Nelle tre ripetizioni, la differenza di livello tra la somma mono e la registrazione originale resta **inferiore a 0,001 dB**.

<details>
<summary>Come leggere il grafico e riprodurre la misura</summary>

Il [programma di rendering](Tests/Render.cpp) elabora la voce a 48 kHz nelle modalità `scene`, `reactive` e `objects`. Il WAV contiene tre segmenti da 6,5 secondi, separati da 250 ms di silenzio. La traiettoria a otto gira a 0,26 Hz. Protezione mono e protezione adattiva sono attive in tutte e tre le prove.

Ogni barra rappresenta 100 ms del WAV stereo a 16 bit. Il valore è `20 × log10(RMS(L) / RMS(R))`. Sopra lo zero prevale la sinistra, sotto lo zero la destra. Le finestre con livello RMS stereo inferiore a −52 dBFS sono omesse. Il riquadro evidenzia l’intervallo da 3,6 a 3,7 secondi di ogni ripetizione.

Il confronto mono usa `M = (L + R) / 2` e misura `20 × log10(RMS(M) / RMS(originale))` sull’intera frase, senza le pause aggiunte. Un livello simile non implica forme d’onda identiche. Il grafico mostra il bilanciamento dei canali e non misura la percezione dell’altezza o della distanza.

</details>

## Perché scegliere Parallax per la voce in diretta

La nostra ambizione è fare di Parallax **il miglior plugin al mondo per dare spazio alla voce in diretta**. Il vantaggio di avere posizione, analisi e protezioni nello stesso effetto si sente in tre prove.

1. **Passa da una voce intima a una voce in movimento senza interrompere la frase.** Richiama *Vocal Close*, poi attiva *Movimento vocale*. Puoi spegnere la modulazione lasciando in scena le copie e conservando le regolazioni.
2. **Controlla cosa sentirà chi ascolta in mono.** Alterna *Prova mono* e stereo. Osserva la correlazione L/R e quanto intervengono le protezioni mentre aumenti la larghezza.
3. **Chiudi l’editor e continua a parlare.** Le traiettorie, l’analisi e le protezioni restano nel processore audio. In diretta puoi anche richiamare quattro configurazioni via MIDI o OSC.

Nel [confronto con cinque plugin](Study/09-benchmark.md) trovi misure su **Wider 2** e **Stereo Touch** con le stesse sorgenti del progetto. Per gli altri tre prodotti lo studio si basa sulla documentazione. Le prove permettono di valutare singole funzioni, senza stabilire una classifica assoluta della qualità sonora.

## Installazione su Windows x64

Scegli **un solo archivio**. Estrailo per intero e apri `LEGGIMI.md`. Prima di aggiornare, chiudi le applicazioni che usano il plugin e conserva una copia della versione precedente.

| Vuoi usare Parallax con… | Download | Cosa aprire o installare |
| --- | --- | --- |
| Equalizer APO e Voicemeeter Banana | [Pacchetto Voicemeeter](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.4.0/Parallax-1.4.0-Voicemeeter-x64.zip) | `Parallax.dll` e un solo profilo B1 o B2. [Procedura per Discord](#voce-stereo-su-discord-con-voicemeeter-banana) |
| Una DAW compatibile VST3 | [Pacchetto completo](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.4.0/Parallax-1.4.0-Windows-x64.zip) | Copia l’intera cartella `VST3\Parallax.vst3` in `C:\Program Files\Common Files\VST3\`, ripeti la scansione e inserisci l’effetto sulla traccia. |
| Microfono e cuffie senza DAW | Pacchetto completo | Avvia `Standalone\Parallax.exe`, scegli il microfono e l’uscita stereo. Parti con il volume basso. |
| VB-CABLE o Bridge per Equalizer APO | Pacchetto completo | Apri `Mic\ParallaxMic.exe` e segui la [guida a Parallax Mic](docs/microfono.md). |

Il pacchetto completo contiene anche la DLL e i profili nella cartella `VST2`. I binari sono privi di firma digitale. [Release 1.4.0 e checksum SHA-256](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/v1.4.0) · [Guida rapida](docs/inizia.md)

> **Driver facoltativo.** Il [driver WaveRT Parallax Stereo Mic 0.8.2](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/driver-v0.8.2) è una pre-release separata, temporanea e senza firma, riservata al laboratorio. Per usare Parallax in DAW, con Voicemeeter o con VB-CABLE puoi evitare di installarlo. [Requisiti e rimozione](Driver/README.md)

## Primo ascolto

> **Novità della 1.4.0** · In [Scena 3D](docs/scena-3d.md#rotazione-della-voce-principale) puoi scegliere sei nuove rotazioni o mantenere il movimento originale. In Assistente trovi [Calibra voce](docs/editor-preset.md#calibrazione-vocale). In **Scena 3D → [Multi-Voice](docs/scena-3d.md#multi-voice-spatial-engine)** puoi far ruotare fino a otto copie con otto modalità.

1. **Prepara il segnale.** Usa la traccia del solo microfono e un’uscita stereo. Seleziona **Init** e lascia **Protezione mono** attiva. Confronta **Mix** allo 0% e al 100% a volume simile.
2. **Scegli una posizione.** Prova **Solo L**, **Centro** e **Solo R**. Trascina il punto per una posizione intermedia. Disattiva **Posizione fissa** prima di provare il movimento.
3. **Apri Scena 3D.** Attiva **Voce 3D**, scegli **Otto** e parla. Attiva e disattiva **Movimento vocale** per sentire quanto cambia il percorso. Aggiungi le copie solo quando hai trovato la posizione della voce principale.
4. **Controlla il risultato.** Premi **Prova mono**, poi torna in stereo. Usa le memorie **A/B** per confrontare due regolazioni. **Salva** conserva i 140 parametri in un file XML. **Apri** legge anche i preset delle versioni precedenti.

<details>
<summary>Apri la schermata principale e le scorciatoie dell’editor</summary>

![Editor italiano di Parallax con goniometro, spettro, correlazione, posizione della voce e traiettoria disegnabile](docs/1.3/editor.png)

- L’ingranaggio **IT / EN** cambia la lingua dell’editor. I nomi dei parametri nella DAW restano stabili.
- Un secondo clic su **Personalizzato** o sul nome del preset chiude il menu senza modifiche. Puoi usare anche **Esc**.
- **A > B** copia la regolazione attiva nell’altra memoria. **Annulla** e **Ripeti** conservano fino a 100 operazioni per memoria finché l’editor rimane aperto.
- Usa **Tab** per spostarti fra i controlli e le frecce per regolarli. Puoi ridimensionare l’editor da 832 × 576 a 1664 × 1152, se l’host lo consente.

[Guida all’editor e ai preset](docs/editor-preset.md) · [Parametri, intervalli e valori iniziali](docs/parametri.md)

</details>

## Scena 3D e movimento vocale

La mappa mostra la voce **V** e tre copie **A**, **B** e **C** intorno all’ascoltatore. Seleziona un punto, trascinalo per cambiare direzione e distanza oppure tieni premuto **Maiusc** mentre trascini per spostarlo in altezza. Gli anelli seguono la posizione calcolata durante la riproduzione.

I quattro interruttori partono spenti e si possono automatizzare separatamente. Aprire o chiudere la mappa lascia invariato il suono.

| Interruttore | Cosa puoi fare |
| --- | --- |
| **Voce 3D** | Posiziona la sorgente binaurale con azimut, altezza e distanza da 0,30 a 6 m. Regola Dimensione, Fuoco e Doppler. Scegli **Fissa**, **Orbita**, **Otto**, **Spirale**, **Deriva** o **Disegno**. |
| **Movimento vocale** | Funziona anche da solo. Collega il volume all’apertura, il tono all’altezza, la brillantezza al pan e il ritmo alla velocità. Ogni collegamento può essere invertito o azzerato. Per mantenere la traiettoria quando spegni la modulazione, lascia attiva **Voce 3D**. |
| **Voice Object Engine** | Aggiungi fino a tre copie dello stesso ingresso. Per ciascuna regola posizione, volume, ritardo fino a 400 ms, intonazione di ±12 semitoni e orbita indipendente. Porta il volume a zero per escludere una copia. |
| **Protezione adattiva** | Controlla l’energia laterale aggiunta in tre bande, con tagli a 180 e 4.200 Hz. Puoi usarla anche nello stereo normale. |

La scena interattiva richiede un ingresso mono o stereo e un’uscita stereo. Con **Protezione mono** attiva una copia al centro può risultare molto debole. Prova a spostarla di lato. [Guida alla Scena 3D](docs/scena-3d.md)

## Dal pan alle uscite immersive

| Obiettivo | Impostazione da provare |
| --- | --- |
| Allargare la voce mantenendo il centro | **Stereo** con Larghezza da 0 a 200%, Carattere, Mix e Guadagno di uscita. Regola separatamente il movimento sulle bande bassa e alta. |
| Spostare tutta la voce fra le cuffie | **Pan automatico** in Stereo. Regola Ampiezza pan, Frequenza e direzione. A 0,25 Hz il ciclo dura quattro secondi. |
| Disegnare il movimento | Scegli una forma sinusoidale, triangolare, quadra, casuale o una curva a otto punti. Usa sincronizzazione al tempo, sfasamento, umanizzazione, ciclo singolo e riavvio. Senza BPM validi resta disponibile la frequenza libera. |
| Posizionare una sorgente in cuffia | **3D binaurale** usa una HRTF parametrica per simulare le differenze di tempo, livello e timbro fra le orecchie. Alterna l’azimut fra +60° a sinistra e −60° a destra. |
| Far orbitare la sorgente | **4D** mantiene la quota. **8D** aggiunge due salite e due discese per giro. Sono due traiettorie ascoltabili in cuffie stereo. |
| Lavorare in Ambisonics | **Ambisonics** offre ascolto binaurale su bus stereo. In una DAW compatibile puoi codificare o decodificare un bus AmbiX del primo ordine, quattro canali ACN/SN3D nell’ordine W, Y, Z, X. |
| Inviare audio ai diffusori | Con un bus compatibile scegli **5.1** o **7.1.2** e regola la mandata LFE. Il bed PCM 7.1.2 può alimentare Dolby Atmos Renderer. Oggetti, metadati e master Atmos richiedono strumenti esterni. |

La DLL VST2 usa due ingressi e due uscite. Per il multicanale seleziona il layout nella DAW. [Modalità spaziali e AmbiX](docs/spaziale.md) · [Uscite multicanale e LFE](docs/live.md#uscite-su-diffusori)

## Motore stereo e protezioni

In modalità Stereo il motore conserva il segnale centrale, **Mid**, e genera una componente laterale, **Side**, con catene di filtri all-pass diverse per le due bande. Sul mono, prima delle protezioni di livello, aggiungere il Side a sinistra e sottrarlo a destra permette di ritrovare il Mid facendo la media dei canali.

| Controllo | Quando usarlo |
| --- | --- |
| **Stereo neurale** | Una rete neurale locale regola l’apertura delle bande sotto e sopra 1,8 kHz. Crea una nuova immagine stereo. Da una traccia mono non si possono dedurre le posizioni originali degli strumenti. |
| **Auto** | Adatta l’apertura agli attacchi, al contenuto spettrale e allo stereo già presente nell’ingresso. |
| **Adatta al riferimento** | Fai suonare almeno un secondo di stereo e premi **Acquisisci riferimento**. Parallax conserva solo due valori, il rapporto Side/Mid e il bilanciamento fra le bande. Regola quest’ultimo con **Bilanciamento riferimento**. |
| **Bassi mono** e **Protezione transienti** | Escludi dal movimento le frequenze sotto il taglio e riduci l’apertura sugli attacchi. Prova con la consonante iniziale di una parola o il pizzico di una corda. |
| **Anti-artefatti** | Attenua le code laterali della decorrelazione durante i nuovi attacchi. Puoi affiancarlo alla protezione adattiva a tre bande. |
| **Protezione mono** e limitatore | La larghezza si riduce gradualmente se la correlazione scende troppo. Il limitatore controlla i picchi dei campioni in uscita. |

Il goniometro, lo spettro e la correlazione L/R aiutano a controllare il risultato. Gli indicatori **Riduzione larghezza** e **Riduzione limiter** mostrano quando il motore interviene. [Analisi adattiva](docs/motore-adattivo.md) · [Modello neurale e addestramento](Study/train_stereo.py) · [Architettura del segnale](docs/architettura.md)

## Live, MIDI e OSC

Apri **Live / I/O** per preparare quattro scene richiamabili durante una performance. **Modalità live** evita la FFT di analisi audio e mantiene inviluppi, rampe e protezioni. Lo spettro dell’editor resta disponibile.

<details>
<summary>Vedi il pannello Live / I/O e i controlli esterni</summary>

![Quattro scene live, impostazioni della cartella cloud, porta MIDI e ricevitore OSC di Parallax](docs/1.3/live.png)

- **Scene.** Salva le regolazioni negli slot 1–4 e richiamale durante l’esecuzione. Per condividerle fra computer, seleziona una cartella già sincronizzata dal tuo client cloud. Le memorie locali durano fino alla chiusura dell’istanza.
- **MIDI.** Seleziona una porta di sistema fisica o virtuale. Usa i Control Change per i parametri e i Program Change 0–3 per richiamare le quattro scene.
- **OSC.** Avvia il ricevitore locale su `127.0.0.1`, porta iniziale `9000`. Invia un float32 di `0.75` a `/parallax/width` per impostare Larghezza al 150%, oppure un int32 da 1 a 4 a `/parallax/scene`.

[Configurazione completa, mappa MIDI e indirizzi OSC](docs/live.md)

</details>

## Voce stereo su Discord con Voicemeeter Banana

**Microfono → Voicemeeter Banana → Voicemeeter Out B1 → Equalizer APO con Parallax.dll → Discord**

Per questo percorso basta il [pacchetto Voicemeeter](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.4.0/Parallax-1.4.0-Voicemeeter-x64.zip) insieme a [Voicemeeter Banana](https://vb-audio.com/Voicemeeter/banana.htm) ed [Equalizer APO](https://sourceforge.net/projects/equalizerapo/). Mantieni Banana in esecuzione. Puoi chiudere entrambi gli editor.

1. **Invia il microfono a B1.** In **Stereo Input 1** scegli il microfono, attiva **Mono** e **B1**. Togli B1 dalle altre strisce, soprattutto da quella che riproduce Discord. Sul **master B1** lascia **Mono spento**.
2. **Abilita gli effetti in acquisizione.** Nel Device Selector di Equalizer APO seleziona **Capture devices → Voicemeeter Out B1**. Usa due canali a 48 kHz nelle proprietà di registrazione di Windows. Riavvia se richiesto.
3. **Copia la DLL e il profilo** nelle cartelle indicate sotto. Apri `config.txt` e inserisci una sola volta `Include: Parallax-B1.txt` **prima dei filtri `Device:`**. Un filtro precedente già limitato a un altro dispositivo può escludere B1. Mantieni il resto del file e salva.
4. **Configura Discord.** In **Voce e video** scegli **Voicemeeter Out B1** come ingresso e le cuffie come uscita. Disattiva **Bypass System Audio Input Processing** se presente, poi esci e rientra nella chiamata.
5. **Ascolta dal lato ricevente.** Parla per otto secondi. Con il profilo iniziale la voce passa da destra a sinistra in due secondi e torna a destra nei due successivi. La chiamata deve conservare entrambi i canali.

| File del pacchetto Voicemeeter | Destinazione standard |
| --- | --- |
| `Parallax.dll` | `C:\Program Files\EqualizerAPO\VSTPlugins\` |
| `Voicemeeter\Parallax-B1.txt` per Equalizer APO | `C:\Program Files\EqualizerAPO\config\` |
| `Voicemeeter\XT\Parallax-B1.txt` per [EqualizerAPO-XT](https://github.com/115dkk/EqualizerAPO-XT) | `%LOCALAPPDATA%\EqualizerAPO-XT\config\` |

**Con XT** usa la stessa DLL e copia solo il profilo della sottocartella `XT`. Mantieni il nome del file e la riga `Include`. Se la DLL è altrove, usa **Voicemeeter → Copia filtro XT per Out B1** o **B2** dalla DLL caricata. Sostituisci il blocco nel profilo per conservare le regolazioni correnti. I profili XT e i nuovi comandi sono disponibili compilando questi sorgenti. Per lo ZIP v1.4.0 già pubblicato segui la [procedura manuale](docs/voicemeeter.md#equalizerapo-xt).

<details>
<summary>Configurare B2, usare VB-CABLE o risolvere un problema di ascolto</summary>

Il profilo iniziale usa **Pan automatico**, frequenza libera a 0,25 Hz, ampiezza pan e Mix al 100%, guadagno a −6,1 dB e Prova mono spenta. Per esportare una regolazione usa **Voicemeeter → Copia filtro per Out B1 / B2** e sostituisci il blocco precedente nel profilo. Evita una seconda istanza della DLL. I misuratori di Banana mostrano il segnale prima del filtro e possono restare simmetrici.

**Per B2** seleziona B2 sulla striscia del microfono e sul master, abilita **Voicemeeter Out B2** nel Device Selector e sceglilo come ingresso in Discord. Usa `Include: Parallax-B2.txt` con il profilo corrispondente. [Guida a B1 e B2](docs/voicemeeter.md)

**Con Parallax Mic e [VB-CABLE](https://vb-audio.com/Cable/)** invia il microfono a **CABLE Input** e scegli **CABLE Output** come ingresso in Discord. Scegli gli effetti locali oppure, a microfono fermo, **Bridge per Equalizer APO** per usare la DLL sul dispositivo di uscita. Evita la doppia elaborazione. [Configurazione di Parallax Mic](docs/microfono.md)

| Sintomo | Verifica |
| --- | --- |
| Il nome del microfono è rosso e B1 è fermo | In Banana prova lo stesso dispositivo sotto MME e usa **Menu → Restart Audio Engine**. |
| Senti anche giochi o voci degli altri | Togli B1 dalle strisce VAIO e AUX. Lascia attivo solo il microfono sul bus che invii. |
| L’audio del PC sparisce | Se usi Banana solo per il microfono, libera **Hardware Out → A1** nelle versioni che lo consentono e riseleziona le cuffie in Windows. |
| La voce resta al centro | Controlla **Mono** sul master, **Prova mono** nel plugin, l’ordine di `Include` e il bypass degli effetti in Discord. Verifica che il client trasmetta in stereo e che chi ascolta usi entrambi i canali. |
| La voce è ferma su un lato | Disattiva **Posizione fissa**. Per tornare al pan del profilo, scegli **Stereo** e spegni Voce 3D, Movimento vocale e Voice Object Engine. |

Nel [test dal vivo su B1](next_gen_pseudo_stereo_todo.md) a 48 kHz il canale destro prevaleva di circa 25 dB. Due secondi dopo prevaleva il sinistro di circa 24 dB. Chi ascoltava ha confermato il movimento in chiamata con un client stereo. La prova in diretta su B2 e la latenza dell’intera catena restano da verificare.

</details>

## Esempi audio e preset

Il menu include **Init** e [sette preset di fabbrica](Presets/Factory.xml). I collegamenti nella prima colonna aprono i WAV di esempio della versione 0.5. Per ascoltare la scena a tre copie usa la [demo 1.3.0](docs/1.3/voce-scena-3d.wav).

| Ascolta il preset | Larghezza | Cosa ascoltare |
| --- | ---: | --- |
| [Vocal Close](docs/fasi-9-10/vocal-close.wav) | 60% | Voce ravvicinata e stabile, senza movimento. |
| [Vocal Wide](docs/fasi-9-10/vocal-wide.wav) | 134% | Apertura sulle vocali sostenute. |
| [Acoustic Guitar](docs/fasi-9-10/acoustic-guitar.wav) | 112% | Attacco della corda protetto e movimento leggero sulle alte. |
| [Synth Pad](docs/fasi-9-10/synth-pad.wav) | 145% | Movimento sincronizzato su una battuta in 4/4. |
| [Drum Room](docs/fasi-9-10/drum-room.wav) | 118% | Apertura diffusa e protezione degli attacchi al 98%. |
| [Broadcast Safe](docs/fasi-9-10/broadcast-safe.wav) | 52% | Apertura contenuta con Auto attivo e uscita a −1 dB. |
| [Extreme FX](docs/fasi-9-10/extreme-fx.wav) | 184% | Movimento disegnato a mano e sincronizzato a 1/4. |

<details>
<summary>Altri ascolti, confronti mono/stereo e preset XML</summary>

[Voce con Full Auto Pan](docs/audio/voce-parallax-full-pan.wav) · [Movimento stereo](docs/audio/voce-auto-pan-demo.wav) · [Somma mono](docs/audio/voce-auto-pan-somma-mono.wav) · [Sette preset XML storici](docs/fasi-9-10/Parallax-0.5-preset-XML.zip)

Questi esempi documentano l’evoluzione del motore dal primo prototipo alle versioni adattive.

| Sorgente | Originale | Prototipo | Motore adattivo |
| --- | --- | --- | --- |
| Voce | [Mono](docs/audio/voce-mono.wav) | [Stereo](docs/fase-5/voce-parallax.wav) · [Somma](docs/fase-5/voce-somma.wav) | [Stereo](docs/fasi-6-8/voce-parallax.wav) · [Somma](docs/fasi-6-8/voce-somma.wav) |
| Chitarra | [Mono](docs/audio/chitarra-mono.wav) | [Stereo](docs/fase-5/chitarra-parallax.wav) · [Somma](docs/fase-5/chitarra-somma.wav) | [Stereo](docs/fasi-6-8/chitarra-parallax.wav) · [Somma](docs/fasi-6-8/chitarra-somma.wav) |
| Pad | [Mono](docs/audio/pad-mono.wav) | [Stereo](docs/fase-5/pad-parallax.wav) · [Somma](docs/fase-5/pad-somma.wav) | [Stereo](docs/fasi-6-8/pad-parallax.wav) · [Somma](docs/fasi-6-8/pad-somma.wav) |

Per il confronto interattivo scarica il repository e apri nel browser la [moodboard](docs/moodboard.html) o il [confronto delle elaborazioni](docs/fasi-6-8/confronto.html), mantenendo la struttura delle cartelle. Puoi confrontare anche i goniometri del [prototipo](docs/fase-5/goniometro.png) e del [motore adattivo](docs/fasi-6-8/goniometro.png).

</details>

## Prestazioni e verifiche

La [build Windows x64 Release della 1.3.0](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52856399916/job/163626656354) ha misurato **20 istanze JUCE in sequenza** su Intel Xeon Platinum 8573C, a 48 kHz e 128 campioni, con editor chiuso. Dopo 10 secondi di riscaldamento, il test elabora 60 secondi di audio offline per profilo, pari a 450.000 chiamate.

| Profilo | Tempo per istanza al p99 | Quota del blocco al p99 | Gruppi fuori tempo |
| --- | ---: | ---: | ---: |
| **Scena 3D completa** | **45,3 µs** | **1,699%** | **0 su 22.500** |
| 8D | 25,7 µs | 0,964% | 0 su 22.500 |
| Ambisonics | 26,8 µs | 1,005% | 0 su 22.500 |
| Live | 31,9 µs | 1,196% | 0 su 22.500 |
| Neural Stereo | 35,2 µs | 1,320% | 0 su 22.500 |

**Come interpretare il 2%.** Ogni blocco dura 2,667 ms. L’obiettivo per singola istanza è impiegare meno di 53,33 µs nel 99% delle chiamate. Con Spirale, movimento vocale, tre copie e protezione attivi, il gruppo di 20 istanze più lento ha richiesto **1,274 ms**. La percentuale in tabella riguarda il tempo di una chiamata rispetto alla durata del blocco. Il consumo complessivo del computer è una misura diversa.

**Cosa resta da verificare.** Il percorso diretto aggiunge zero campioni. Copie e Doppler introducono ritardi intenzionali nell’effetto. Interfaccia audio, buffer, applicazioni e rete contribuiscono alla latenza che senti. In [WSL su Ryzen 5 3600X](docs/scena-3d.md#misure-offline) la scena ha superato il 2% al p99. Il test in diretta con 20 istanze sulla stessa macchina resta aperto.

| Verifica della [build pubblicata](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52856399916) | Risultato |
| --- | --- |
| Windows x64 | 22 test superati in Debug e 22 in Release. DLL VST2 in un host di prova indipendente e VST3 in Pedalboard. |
| Stabilità del processore | Due ore di segnale offline, con passaggi fra elaborazione e bypass, editor chiuso e nessun tempo dalla DAW. |
| Linux e Ardour 8 | 16 test superati. Verificati richiamo del preset, automazione, riapertura di una sessione e prova con 20 VST3. |
| Driver WaveRT x64 | Build e controlli del pacchetto, del file INF e del catalogo, senza installare il driver. |

## Compilazione e test

Parallax usa **C++17, JUCE 8 e CMake 3.22 o successivo**. Per Windows servono gli strumenti C++ x64 di Visual Studio e Python x64 3.9 o successivo. Apri PowerShell nella radice del repository per compilare entrambe le configurazioni, eseguire i test e misurare la scena completa.

```powershell
cmake -S . -B build -A x64 -DBUILD_TESTING=ON
cmake --build build --config Debug --parallel 3
ctest --test-dir build -C Debug --output-on-failure --no-tests=error
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure --no-tests=error
.\build\stage\Release\Profile\ParallaxProfile.exe --scene
```

Trovi i binari in `build\stage\Release\`. Il [programma di misura](Tests/Profile.cpp) accetta anche `--8d`, `--ambisonics`, `--live` e `--neural`. I rapporti Windows sono nella cartella `Profile` degli artefatti Release di GitHub Actions. Linux è usato per i test. AU è configurato in CMake, mentre le build e le verifiche macOS restano in programma.

### Documentazione del progetto

- **Utilizzo** · [Guida rapida](docs/inizia.md) · [Editor e preset](docs/editor-preset.md) · [Parametri](docs/parametri.md) · [Scena 3D](docs/scena-3d.md) · [Live / I/O](docs/live.md)
- **Progettazione** · [Specifica di prodotto](docs/prodotto.md) · [Studi DSP](Study/README.md) · [Prototipo](docs/prototipo.md) · [Schema a blocchi](docs/schema-segnale.svg) · [Verifiche di architettura](docs/verifica-architettura.md)
- **Qualità** · [Test e compatibilità](docs/qa.md) · [Protocollo di ottimizzazione](docs/ottimizzazione.md) · [Misure storiche](docs/fase-11/risultati.md) · [Roadmap](next_gen_pseudo_stereo_todo.md)
- **Distribuzione** · [Guida alle build](docs/build.md) · [Workflow di test](.github/workflows/build.yml) · [Novità](CHANGELOG.md) · [Licenza GPLv3](LICENSE)
