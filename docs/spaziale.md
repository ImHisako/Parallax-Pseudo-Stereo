# Audio spaziale in Parallax 1.1.0

Questa estensione della fase 14 è disponibile nei sorgenti. Per il primo ascolto usa le cuffie, un ingresso mono e un'uscita stereo. Parti da **Init**, lascia **Mono Safe** acceso e scegli **Spatial Mode** nel pannello centrale. Con **Mix** a zero puoi confrontare il segnale originale. **Mono Check** fa sentire la media dei due canali.

| Spatial Mode | Risultato in cuffia | Prima prova |
| --- | --- | --- |
| Stereo | Pseudo-stereo e Full Auto Pan della 1.0 | Alza Motion per muovere il Side. |
| 3D Binaural | Una sorgente con posizione regolabile | Alterna Azimuth fra +60° e −60°, poi varia Elevation. |
| 4D Orbit | Un giro orizzontale a quota costante | Rate a 0,25 Hz per un giro ogni quattro secondi. Reverse cambia il verso. |
| 8D Orbit | Un giro con due salite e due discese | A Elevation 0° e Depth 50% la quota varia fra −40° e +40°. |
| Ambisonics | Una sorgente codificata al primo ordine e decodificata in binaurale | Confronta la stessa posizione in 3D Binaural e Ambisonics. |

4D e 8D sono nomi di traiettorie. Entrambe usano due canali in cuffia. Il cerchio mostra la posizione dall'alto e la barra indica l'altezza. **Azimuth** parte da 0° davanti, +90° a sinistra e −90° a destra. ±180° indica il retro. **Elevation** va da −90° sotto a +90° sopra. In 8D l'escursione massima è ±80° rispetto alla quota impostata, limitata ai poli.

Le orbite partono automaticamente e usano **Rate** o **Rate Sync**. Senza BPM validi vale Rate. Il motore avanza anche a editor chiuso e invia alla GUI la fase una volta per blocco. Le modalità spaziali hanno precedenza su Full Auto Pan. Tornando a Stereo si recupera la sua impostazione precedente, anche in Parallax Mic con effetti locali.

## Bus Ambisonics nella DAW

L'host sceglie il formato del bus. Per quattro canali seleziona esplicitamente **Ambisonics del primo ordine**. Il processore rifiuta i bus quadrafonici generici. Segue la convenzione [AmbiX, ACN e SN3D](https://plugins.iem.at/docs/compatibility/) con [ordine W, Y, Z, X](https://www.ringbuffer.org/spatial_audio/ambisonics/ambisonics-encoding/).

| Ingresso → uscita | Comportamento |
| --- | --- |
| Mono o stereo → stereo | Ingresso mono duplicato. Su stereo la sorgente spaziale è la media L/R e il Side già presente viene conservato. La DLL VST2 usa sempre 2 → 2. |
| Mono o stereo → AmbiX | Codifica il mono o la media L/R. A Mix 100% una sorgente ferma produce `W = s`, `Y = s sin(az) cos(el)`, `Z = s sin(el)`, `X = s cos(az) cos(el)` prima della protezione dei picchi. 4D e 8D animano la direzione, le altre scelte la mantengono fissa. |
| AmbiX → stereo | Decodifica automaticamente la scena ricevuta, anche se il preset era in Stereo. La posizione è già contenuta nei quattro canali. |

Con un bus AmbiX, Mix a zero e bypass usano il solo W come riferimento. In uscita FOA i meter mostrano l'anteprima `W ± Y/2`. Per l'ascolto inserisci un decoder AmbiX → stereo a valle. L'opzione Ambisonics su un bus stereo effettua già questa decodifica, utile anche con host a due canali.

## Suono e latenza

La [HRTF parametrica](../DSP/Spatial.h) usa un modello generico ispirato alla [sintesi strutturale di Brown e Duda](https://users.umiacs.umd.edu/~ramanid/cmsc828d_audio/BrownDuda.pdf). Il segnale diretto esce dal primo campione. Una linea frazionaria introduce fino a 650 µs di differenza fra le orecchie, l'ombra della testa attenua soprattutto gli acuti sul lato lontano e una riflessione breve varia con altezza e posizione posteriore. Le costanti sono scelte di progetto. Non servono file SOFA. La percezione sopra/sotto e davanti/dietro dipende dall'ascoltatore e dalle cuffie.

Il decoder distribuisce W e le tre componenti direzionali su sei diffusori virtuali lungo gli assi, con segnali `W/6 ± asse/2`. I quattro diffusori sul piano mediano hanno la stessa risposta alle due orecchie. Il decoder calcola questa parte una volta sola e condivide la memoria dei ritardi fra le sei direzioni. Un campo al primo ordine ha una risoluzione angolare limitata.

- **Mono Safe** esclude dalla media L/R la cancellazione dovuta al ritardo interaurale, lasciando il 10% della colorazione del padiglione. Spegnendolo si ascolta la risposta completa, con maggiore rischio di variazioni timbriche in mono. La correzione di correlazione e la protezione dei picchi restano nel percorso stereo.
- **Width** scala il Side aggiunto e fino al 100% anche la colorazione comune. **Transient Preserve** riduce l'effetto sugli attacchi usando un inviluppo a banda intera. A regime la FFT serve solo se Auto è acceso.
- **Bass Mono** agisce prima della spazializzazione. Nella 1.4.0 il ramo direzionale usa un passa-alto a un polo e una sezione a variabili di stato con zeri a 0,46 volte la frequenza scelta. Attenua i bassi anche in presenza di armoniche alte. Una seconda sezione Butterworth del secondo ordine a 1,25 volte il taglio misura l'energia superiore su circa 30 ms. Il rapporto tra questa potenza e quella totale riduce l'apertura quando dominano i bassi. Il filtro è progressivo e può lasciare energia laterale vicino alla soglia. Il percorso diretto resta immediato. Sui bus FOA e sui bed in uscita la protezione riguarda le orbite. Posizione fissa e Full Auto Pan continuano a spostare l'intera voce.
- Le linee di ritardo vengono allocate in preparazione. I cambi di modalità e di posizione usano rampe di 20 ms, il bypass 10 ms. Al termine della transizione si escludono le catene all-pass inutilizzate. La latenza dichiarata all'host è zero.

## Verifiche offline

La build Release di VST3 e Standalone in Ubuntu 26.04 su WSL ha superato i 15 test CTest. [SpatialTests](../Tests/SpatialTests.cpp) verifica il primo campione, il ritardo fra le orecchie, la direzione, gli assi ACN, i bus, il reset e la protezione a 60 Hz. Le prove comprendono blocchi variabili e frequenze di 44,1, 48, 96 e 192 kHz. [RealtimeTests](../Tests/RealtimeTests.cpp) comprende i due versi del bus AmbiX.

Per ripetere i render usa `ParallaxRender ingresso.f32 uscita.f32 8d`. Il programma legge campioni float32 mono a 48 kHz e scrive due canali interlacciati. L'ultimo argomento accetta `3d`, `4d`, `8d` e `ambisonics`. Omettendolo si ottiene lo stereo classico.

La tabella riporta la variazione RMS della somma mono rispetto ai [WAV di riferimento](prodotto.md), in dB. Per i render con GCC 15.2 su Windows x64 è stata modificata solo la modalità, lasciando gli altri controlli ai valori iniziali. Tra i dodici file il picco massimo è 0,8873 con fondo scala 1. La correlazione L/R varia da 0,774 a 0,949.

| Sorgente | 3D | 4D | 8D | Ambisonics |
| --- | ---: | ---: | ---: | ---: |
| Voce | −0,0079 | −0,0112 | −0,0107 | −0,0079 |
| Chitarra | +0,0028 | +0,0035 | +0,0031 | +0,0027 |
| Pad | +0,0038 | +0,0048 | +0,0047 | +0,0037 |

Profilo JUCE offline con `ParallaxProfile --8d` e `ParallaxProfile --ambisonics`, preset Synth Pad, editor chiuso, Release Clang 21 su WSL, Ryzen 5 3600X, 48 kHz e 128 campioni. Ogni prova usa 10 s di riscaldamento e 60 s di segnale. Gli sforamenti contano i gruppi che superano 2,667 ms su 22.500 blocchi, incluse eventuali sospensioni del thread.

| Modalità | Istanze | Mediana per chiamata | p99 per chiamata | p99 gruppo | Sforamenti |
| --- | ---: | ---: | ---: | ---: | ---: |
| 8D | 1 | 10,29 µs | 41,68 µs | 41,68 µs | 0 |
| 8D | 20 | 10,46 µs | 47,85 µs | 546,16 µs | 6 |
| Ambisonics in cuffia | 1 | 13,05 µs | 55,75 µs | 55,75 µs | 1 |
| Ambisonics in cuffia | 20 | 12,99 µs | 43,10 µs | 576,44 µs | 3 |

Il budget di progetto è il 2% del tempo del blocco per chiamata al p99, cioè 53,33 µs. Con 20 istanze il p99 è passato da 55,05 a 47,85 µs in 8D (1,79%) e da 58,02 a 43,10 µs in Ambisonics (1,62%). Il tempo cumulativo del gruppo ha una colonna dedicata. I picchi risentono del carico della macchina, incluso quello dell'host di WSL.

Per le orbite a parametri stabili il motore interpola la direzione fra gli estremi di 8.192 intervalli per giro. Durante le transizioni e vicino al limite di elevazione usa il calcolo diretto. Il test `spatial` confronta il risultato con la traiettoria analitica e il decoder con sei HRTF indipendenti.

Su Windows x64, lo stesso [programma di misura](../Tests/Profile.cpp) compilato con GCC 15.2 e `-std=c++17 -O3 -march=x86-64 -DNDEBUG -DPARALLAX_CORE_ONLY=1` misura il solo DSP. A parità di hardware, frequenza e blocco, con 20 istanze il p99 è sceso da 47,3 a 39,2 µs in 8D e da 54,4 a 41,9 µs in Ambisonics. I gruppi fuori tempo sono stati rispettivamente 0 e 14. Le prove offline lasciano aperte la negoziazione dei bus in DAW, l'ascolto in cuffia e la continuità del monitoraggio con microfono fisico.
