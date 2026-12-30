# Scena 3D

Apri **Scena 3D** accanto a **Live / I/O**. Per sentire subito una differenza in cuffia, parti da Init, attiva **Movimento vocale** e parla alternando sillabe lunghe e brevi. Spegnilo per ritornare al suono iniziale. Se vuoi che la traiettoria continui quando smetti di controllarla con la voce, lascia accesa anche **Voce 3D**.

I quattro interruttori partono spenti. Sono automatizzabili e indipendenti. Aprire o chiudere la scena, anche con Esc, lascia intatte le impostazioni. Il processore continua a funzionare a pannello chiuso, senza tempo della DAW. Le sessioni precedenti alla versione 8 dello stato e i preset precedenti al formato 6 si aprono con la scena spenta.

| Controllo | Effetto |
| --- | --- |
| Voce 3D | Posiziona la sorgente principale con il modello binaurale HRTF di Parallax. |
| Voice Object Engine | Aggiunge tre copie della sorgente, A, B e C. Puoi usarle anche con la voce principale in stereo normale. |
| Movimento vocale | Attiva la spazializzazione della voce principale e modula il movimento in base al segnale. Funziona anche da solo. Spegnerlo conserva le intensità impostate e lascia invariati gli altri interruttori. |
| Protezione adattiva | Controlla l'energia laterale aggiunta, anche nello stereo normale. |

## Orientarsi nella scena

Il centro della mappa rappresenta l'ascoltatore. In alto c'è il davanti. Seleziona **Voce**, **A**, **B** o **C**. Trascina un punto per cambiare azimut e distanza, oppure usa **Maiusc + trascina** per l'altezza. Puoi anche regolare le coordinate numericamente. L'azimut è positivo a sinistra e negativo a destra, come nel motore binaurale. I punti di partenza rimangono modificabili durante il movimento. Gli anelli mostrano le posizioni calcolate dal motore durante la riproduzione.

Per la voce principale scegli fra **Fissa**, **Orbita**, **Otto**, **Spirale**, **Deriva** e **Disegno**. Disegno interpola gli otto punti della curva condivisa con il pannello principale. **Dimensione** aggiunge riflessioni laterali, **Fuoco** regola il peso della direzione rispetto alle riflessioni. La distanza attenua la componente spaziale e ne smorza le alte frequenze. **Doppler** miscela una lettura a ritardo variabile legata alla distanza. Provalo con Spirale per sentire l'avvicinamento e l'allontanamento.

Quando Voce 3D o Movimento vocale sono attivi, la scena gestisce la voce principale al posto della modalità spaziale di base. Le copie si sommano al risultato. Full Auto Pan cede il controllo finché è attiva la voce 3D, la modulazione vocale o il motore delle copie. **Posizione fissa** ha la precedenza su tutto il posizionamento. Se senti la voce ferma, controlla anche Prova mono, Larghezza e Mix.

## Movimento controllato dalla voce

I quattro controlli vanno da −100% a +100%. Usa valori negativi per invertire la risposta e zero per escludere un collegamento. L'interruttore generale disattiva l'intera analisi vocale e le modulazioni, incluse le variazioni di distanza e il ritorno verso il centro nelle pause.

| Collegamento | Come risponde |
| --- | --- |
| Volume → apertura | L'inviluppo modula l'apertura e l'escursione laterale. |
| Tono → altezza | Il periodo stimato sulla componente bassa sposta la voce in verticale. |
| Brillantezza → pan | Il rapporto tra componente alta e livello complessivo sposta la voce a destra o sinistra. |
| Ritmo → velocità | Gli attacchi ravvicinati variano la velocità. Le esplosive riducono temporaneamente l'escursione laterale. |

L'analisi usa il segnale mono o la media di L e R. La stima del tono tra 65 e 500 Hz è indicativa, soprattutto su fricative, rumore o più persone insieme. Anche gli strumenti possono pilotare i controlli. Con **Fissa** restano attive le modulazioni vocali se abilitate.

## Copie e compatibilità mono

A, B e C derivano tutte dallo stesso ingresso. Il motore non separa i parlanti. Ogni copia ha posizione, livello, ritardo fino a 400 ms, intonazione di ±12 semitoni e orbita indipendente. Azzera il volume per togliere una copia. L'orbita negativa inverte il verso. Il traspositore alterna due letture con dissolvenza su una finestra di 35 ms. Ampi intervalli possono produrre una colorazione udibile.

Il modello ridotto delle copie usa ritardo interaurale fino a 0,65 ms, ombra della testa e colorazione legata alla direzione. Con **Mono Safe** attivo il Mid diretto della voce è conservato prima del limitatore e resta il 2% del contributo comune delle copie. Per questo una copia esattamente centrale può risultare molto debole. Spostala di lato oppure disattiva Mono Safe e ricontrolla la somma mono. **Bass Mono** e **Transient Preserve** agiscono prima dei ritardi.

La scena è disponibile con ingresso mono o stereo e uscita stereo. I percorsi Ambisonics multicanale e i bed mantengono il proprio instradamento. Le copie sono sorgenti virtuali per l'ascolto binaurale, senza esportazione di oggetti o metadati Atmos.

## Protezione e percorso in tempo reale

La protezione confronta l'energia del Mid con quella del Side aggiunto in tre bande, con tagli a 180 e 4200 Hz. Riduce il Side in eccesso e interviene più decisamente su basse o alte dominanti, con attacco di 1 ms e rilascio di 90 ms. È indipendente da Artifact Guard, Mono Safe e dal limitatore finale sui campioni. Non misura i picchi intersample.

Il percorso diretto aggiunge **0 campioni** di latenza. Le copie e il Doppler introducono ritardi intenzionali nel solo effetto. La geometria si aggiorna ogni 32 campioni con transizioni graduali. Le copie condividono memoria circolare preallocata e storia interaurale. A scena spenta il motore salta il calcolo degli oggetti e del movimento. Il decorrelatore raggruppa le due bande e le due catene all-pass su quattro corsie SSE2 su x64 e mantiene una variante scalare.

Vedi anche la [tabella dei parametri](parametri.md) per intervalli, identificatori e valori iniziali.

## Misure offline

Prova Release su AMD Ryzen 5 3600X, 48 kHz, buffer da 128 campioni, editor chiuso, preset Synth Pad e 20 istanze in sequenza. Dopo 10 secondi di riscaldamento, `ParallaxProfile` misura 60 secondi di audio, pari a 22.500 gruppi di 20 chiamate. Per riprodurre la scena completa usa `ParallaxProfile --scene` con Spirale, movimento vocale, tre copie e protezione attivi. Per gli altri profili usa `--8d`, `--ambisonics`, `--live` e `--neural`.

Il limite del [prodotto](prodotto.md) è il 2% **per istanza** al 99° percentile, cioè 53,33 µs su 2.666,67 µs. Le colonne «fuori tempo» contano i gruppi di 20 che nel complesso hanno superato i 2.666,67 µs. Queste percentuali misurano il tempo di elaborazione rispetto alla durata del blocco. Non corrispondono alla percentuale di CPU di Gestione attività.

### Prima dell'ottimizzazione della scena

| Profilo | JUCE Linux in WSL, p99 | Fuori tempo | Solo DSP Windows x64, p99 | Fuori tempo |
| --- | ---: | ---: | ---: | ---: |
| Scena completa | 79,055 µs · 2,965% | 16 | 52,4 µs · 1,965% | 6 |
| 8D | 38,180 µs · 1,432% | 0 | 26,7 µs · 1,001% | 0 |
| Ambisonics | 49,376 µs · 1,852% | 1 | 35,9 µs · 1,346% | 5 |
| Live | 70,270 µs · 2,635% | 13 | 45,4 µs · 1,703% | 5 |
| Neural Stereo | 67,017 µs · 2,513% | 5 | 47,2 µs · 1,770% | 9 |

### Ottimizzazione della 1.3.0

Con parametri stabili e misuratori inattivi il processore sceglie una volta per blocco il percorso della scena completa. Le rampe, la prova mono e le transizioni di bypass conservano il percorso generale. Il motore mantiene la frequenza di aggiornamento delle traiettorie e della protezione. Riutilizza i coefficienti delle copie ferme, usa indici di ritardo a 32 bit e calcola insieme i tre inviluppi di protezione con SSE2. Le copie in movimento continuano ad aggiornare i filtri per campione.

| Scena completa, 20 istanze attive | Mediana | p99 | p99,9 | Fuori tempo |
| --- | ---: | ---: | ---: | ---: |
| Solo DSP Windows x64, GCC, prova 1 | 16,70 µs | 36,80 µs · 1,380% | 98,30 µs | 1 |
| Solo DSP Windows x64, GCC, prova 2 | 16,70 µs | 38,90 µs · 1,459% | 107,60 µs | 2 |
| Solo DSP Windows x64, GCC, prova 3 | 16,70 µs | 41,30 µs · 1,549% | 130,70 µs | 5 |
| Processore JUCE Linux in WSL, Clang | 17,70 µs | 57,993 µs · 2,175% | 184,229 µs | 4 |
| Ripetizione in WSL dopo la correzione VST3 | 17,79 µs | 66,444 µs · 2,492% | 206,569 µs | 8 |

Il [job Windows x64 Release del commit 9514428](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52855017612/job/163621937941) ha misurato il processore JUCE completo su AMD EPYC 9V74 prima delle ultime correzioni agli inviluppi e al ripristino dello stato. Il p99 della scena è stato 39,90 µs (1,496%) e il p99,9 è stato 51,90 µs. Il gruppo di venti istanze più lento ha richiesto 969,60 µs. Nessun gruppo fuori tempo. Si tratta di una misura offline su runner condiviso.

Il DSP azzera a 10⁻²⁹ le code dell'inviluppo dei transienti e della dissolvenza di intonazione. Questo evita il costo dei valori subnormali anche senza la protezione del processore JUCE. Sul DSP Windows la mediana è scesa da 26,8 a 22,4 µs con le prime ottimizzazioni e a 16,7 µs con la correzione degli inviluppi. La prova con GCC e `PARALLAX_CORE_ONLY` esclude il processore JUCE e l'host. In WSL il p99 resta sopra il budget.

I tempi includono le sospensioni del thread da parte del sistema. Il workflow Windows x64 pubblica separatamente il risultato del processore JUCE in Release nella sezione **Profilo JUCE scene** e nel file `Profile/scene.txt`. Il monitoraggio continuo in DAW richiede una verifica dal vivo. Nella prova di confronto su 960.000 coppie di campioni della scena, le versioni scalare e SSE2 hanno prodotto audio identico bit per bit al riferimento precedente alle ottimizzazioni.

Con le funzioni nuove disattivate, il confronto numerico con la versione 1.2.0 (`846b0fb`) ha prodotto 384.000 coppie L/R identiche bit per bit su Windows con GCC, sia in SSE2 sia in scalare. La prova comprende ingresso mono e stereo, variazioni di Character, Auto, Neural Stereo, Artifact Guard, reset e bypass a 44,1, 48, 96 e 192 kHz.
