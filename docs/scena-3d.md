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

## Rotazione della voce principale

Apri **Scena 3D**, attiva **Voce 3D** e scegli **Rotazione** in basso a sinistra. Per provare un giro regolare, parti con **Orbita infinita**, **Velocità** a 0,25 Hz e **Accelerazione** a 1 giro/s². Lascia **Movimento vocale** spento durante la prova. A regime un giro dura quattro secondi. Cambia **Verso** mentre parli per sentire la frenata e la ripartenza.

| Rotazione | Comportamento |
|---|---|
| Originale | Mantiene le sei traiettorie precedenti e la rampa lineare di 20 ms sull'azimut. Resta disponibile anche il passaggio lungo dietro la testa. |
| Percorso breve | Trascina la voce o automatizza l'azimut. Da +179° a −179° percorre 2°. A 180° esatti il verso risolve la parità. |
| Giro completo | Esegue un giro nel verso scelto e raggiunge la posizione richiesta. Si ferma all'arrivo. |
| Giri multipli | Come Giro completo, con **Giri** da 2 a 8. |
| Orbita infinita | Gira senza fermarsi. Il cambio di verso conserva la posizione e modifica gradualmente la velocità. |
| Boomerang | Compie un giro, frena e ripercorre il giro nel verso opposto. Ripete il ciclo. |
| Vortice | Combina un'orbita continua con una variazione sinusoidale della distanza del ±65%, entro 0,3–6 m. Prova anche Doppler. |

Nei due modi finiti il giro parte all'attivazione, quando sposti la destinazione dopo l'arresto o quando premi **Ripeti giro**. Durante il moto, trascinare la voce aggiorna il punto di arrivo. Ogni cambio del parametro `rotationRestart` rilancia il giro. La scelta della vecchia traiettoria resta memorizzata. Seleziona **Originale** per recuperarla.

La velocità è espressa in giri al secondo e l'accelerazione indica di quanto cambia la velocità in un secondo. **Ritmo → velocità** può modificare la velocità richiesta. La rotazione si applica alla voce principale, le tre copie mantengono le proprie orbite indipendenti. Il motore avanza ogni 32 campioni anche con la finestra chiusa. Il salvataggio conserva i controlli, mentre il reset della DAW riparte dalla posizione impostata.

Quando Voce 3D, Movimento vocale o Voice Object Engine sospendono il pan automatico, Larghezza, Bassi mono e le protezioni restano regolabili. Spegnendo queste tre funzioni si recupera il pan precedente. La sola Protezione adattiva lascia attivo il pan.

## Movimento controllato dalla voce

I quattro controlli vanno da −100% a +100%. Usa valori negativi per invertire la risposta e zero per escludere un collegamento. L'interruttore generale disattiva l'intera analisi vocale e le modulazioni, incluse le variazioni di distanza e il ritorno verso il centro nelle pause.

| Collegamento | Come risponde |
| --- | --- |
| Volume → apertura | L'inviluppo modula l'apertura e l'escursione laterale. |
| Tono → altezza | Il periodo stimato sulla componente bassa sposta la voce in verticale. |
| Brillantezza → pan | Il rapporto tra componente alta e livello complessivo sposta la voce a destra o sinistra. |
| Ritmo → velocità | Gli attacchi ravvicinati variano la velocità. Le esplosive riducono temporaneamente l'escursione laterale. |

L'analisi usa il segnale mono o la media di L e R. La stima del tono tra 65 e 500 Hz è indicativa, soprattutto su fricative, rumore o più persone insieme. Anche gli strumenti possono pilotare i controlli. Con **Fissa** restano attive le modulazioni vocali se abilitate.

## Multi-Voice Spatial Engine

Parti da **Init**, apri **Scena 3D → Multi-Voice** e scegli **Quad Orbit** nel menu in basso a sinistra. Prova **0,25 Hz** per un giro ogni quattro secondi. Lascia spenti **Voce 3D** e **Movimento vocale** per tenere la voce diretta al centro su ingresso mono. Puoi attivarli per muovere anche la voce principale. In cuffia stereo sentirai meglio la differenza tra le direzioni. Con un collegamento mono e **Mono Safe** acceso, le copie scompaiono nella somma.

Il pulsante Multi-Voice apre la pagina. La modalità scelta avvia il gruppo anche se Voice Object Engine è spento. **‹ Scena** torna alla regia della voce principale lasciando il gruppo in funzione. Per fermarlo scegli **Spento** nel menu delle modalità. Rientra in funzione il precedente interruttore Voice Object Engine. A–C condividono i parametri con la scena originale, quindi le modifiche a livello, posizione, ritardo, intonazione e orbita restano disponibili anche lì.

| Modalità | Copie | Movimento con le impostazioni iniziali |
|---|---:|---|
| Double Orbit | 2 | Partono su lati opposti e girano in versi contrari. |
| Quad Orbit | 4 | Mantengono una separazione di 90° in azimut. |
| Cross Orbit | 2 | A segue un piano orizzontale, B un piano verticale. |
| Swarm | 2–8 | Ogni copia segue un proprio ritmo con deviazioni in altezza e distanza. |
| Black Hole | 2–8 | Le copie si avvicinano a turno fino a 30 cm in tre giri, poi tornano alla distanza iniziale in un giro. |
| Voice Tornado | 2–8 | Una colonna di voci ruota più rapidamente in alto. |
| Mirror Motion | 2 | B segue sempre la direzione opposta ad A. Distanza, livello, ritardo e intonazione restano indipendenti. |
| Chaos | 2–8 | Modulazioni continue cambiano posizione, velocità e verso. Il moto è riproducibile dopo il reset. |

Seleziona una lettera sulla mappa o una scheda **A–H** per regolare la copia. La mappa legge dal processore anche a pannello appena riaperto. Una linea collega la lettera alla sorgente quando due posizioni si sovrappongono. Prima di attivare il gruppo la pagina mostra un'anteprima di Quad Orbit.

- **Velocità comune** usa Velocità, Verso e Accelerazione della scena come riferimento senza richiedere il tempo della DAW. Swarm, Voice Tornado e Chaos modulano questo riferimento. Spegnila per impostare l'**Orbita** di ciascuna copia da −2 a +2 Hz. Anche Double Orbit usa allora i segni impostati a mano. Zero ferma la copia dopo la decelerazione. Con i valori iniziali A e B hanno orbita individuale a zero.
- **Distribuisci a 360°** assegna punti di partenza regolari, poi il modo applica il suo movimento. Spegnilo per usare gli azimut individuali. In Mirror Motion basta regolare A.
- **Percorso** lascia agire la modalità oppure la sostituisce per quella copia con Orbita, Otto, Spirale o Disegno. Disegno usa gli otto punti della curva condivisa. **Inclinazione** ruota il piano intorno all'asse sinistra–destra. Per silenziare una sola copia porta il suo Volume a zero.

Le copie utilizzano il segnale già filtrato da Bass Mono e Transient Preserve. Oltre tre copie il guadagno del gruppo viene moltiplicato per la radice quadrata di 3 diviso il numero di copie. Le entrate e le uscite sono graduali. **Mono Safe** conserva il Mid dell'ingresso in Multi-Voice a regime, prima del guadagno e del limitatore. Il Side contiene gli indizi di posizione, quindi una copia al centro può risultare poco udibile. I ritardi delle copie sono intenzionali. Sul percorso diretto la latenza aggiunta è zero.

## Copie e compatibilità mono

Nel Voice Object Engine originale, A, B e C derivano tutte dallo stesso ingresso. Il motore non separa i parlanti. Ogni copia ha posizione, livello, ritardo fino a 400 ms, intonazione di ±12 semitoni e orbita indipendente. Azzera il volume per togliere una copia. L'orbita negativa inverte il verso. Il traspositore alterna due letture con dissolvenza su una finestra di 35 ms. Ampi intervalli possono produrre una colorazione udibile.

Il modello ridotto delle copie usa ritardo interaurale fino a 0,65 ms, ombra della testa e colorazione legata alla direzione. Con **Mono Safe** attivo il Mid diretto della voce è conservato prima del limitatore e resta il 2% del contributo comune delle copie. Per questo una copia esattamente centrale può risultare molto debole. Spostala di lato oppure disattiva Mono Safe e ricontrolla la somma mono. **Bass Mono** e **Transient Preserve** agiscono prima dei ritardi.

La scena è disponibile con ingresso mono o stereo e uscita stereo. I percorsi Ambisonics multicanale e i bed mantengono il proprio instradamento. Le copie sono sorgenti virtuali per l'ascolto binaurale, senza esportazione di oggetti o metadati Atmos.

## Protezione e percorso in tempo reale

La protezione confronta l'energia del Mid con quella del Side aggiunto in tre bande, con tagli a 180 e 4200 Hz. Riduce il Side in eccesso e interviene più decisamente su basse o alte dominanti, con attacco di 1 ms e rilascio di 90 ms. È indipendente da Artifact Guard, Mono Safe e dal limitatore finale sui campioni. Non misura i picchi intersample.

Il percorso diretto aggiunge **0 campioni** di latenza. Le copie e il Doppler introducono ritardi intenzionali nel solo effetto. La geometria si aggiorna ogni 32 campioni con transizioni graduali. Le copie condividono memoria circolare preallocata e storia interaurale. A scena spenta il motore salta il calcolo degli oggetti e del movimento. Il decorrelatore raggruppa le due bande e le due catene all-pass su quattro corsie SSE2 su x64 e mantiene una variante scalare.

Su x64, [VoiceBatch](../DSP/VoiceBatch.h) elabora quattro copie alla volta quando il gruppo di quattro o otto ha terminato la dissolvenza. Posizione, distanza, ombra della testa e filtraggio continuano ad aggiornarsi a ogni campione. I contributi si sommano sempre nell'ordine A–H. Quando cambia il numero di copie il motore trasferisce posizione e memoria dei filtri al percorso scalare prima della rampa. Questo percorso gestisce anche le CPU senza SSE2.

A controlli costanti e ad anello pieno, il motore calcola una volta per blocco gli indici e le frazioni dei ritardi fissi. Le voci trasposte e quelle con ritardo in movimento mantengono le letture variabili. La storia interaurale conserva una copia del primo fotogramma alla fine dell'anello, così le letture interpolate restano contigue anche sul confine. Non servono lookahead, nuovi thread o allocazioni nel callback.

Vedi anche la [tabella dei parametri](parametri.md) per intervalli, identificatori e valori iniziali.

## Misure offline

### Test di Multi-Voice

Il test [NextGenTests](../Tests/NextGenTests.cpp) controlla le otto modalità, la posizione delle copie e il ritardo della sola H. Il confronto fra elaborazione per blocco e per campione usa da 1 a 511 campioni e frequenze di 44,1, 48, 96 e 192 kHz. A queste frequenze il test dei bassi con 60 Hz e 1 kHz, Chaos, otto copie e intonazioni fra −7 e +7 semitoni ha misurato da −51,05 a −51,03 dB nella banda laterale 50–70 Hz rispetto al centro a 60 Hz.

Il confronto sulla [voce di esempio](audio/voce-mono.wav) usa otto preset XML v8 in ordine di menu, uno ogni sette secondi. Da Init si impostano Larghezza al 160%, Transient Preserve al 55%, velocità a 0,50 Hz, accelerazione a 3 giri/s², otto copie dove disponibili e volumi A–H a 61, 54, 41, 56, 49, 50, 45 e 47%. Con Mono Safe attivo lo scarto massimo fra la media L/R e l'ingresso è inferiore a 8 × 10⁻⁹ prima della conversione a PCM16. Il processore dichiara zero campioni di latenza e il test a impulso conferma l'uscita diretta sul primo campione.

Il profilo `ParallaxProfile --multi` combina Chaos con otto copie, Voce 3D, Movimento vocale e Protezione adattiva. La misura offline usa un Ryzen 5 3600X, 20 istanze in sequenza, editor chiuso, 48 kHz, 128 campioni e 60 s dopo 10 s di riscaldamento. La scadenza per ciascuno dei 22.500 gruppi è 2,667 ms. L'obiettivo del 2% riguarda il p99 delle 450.000 chiamate individuali, cioè 53,33 µs. La tabella seguente riporta il riferimento precedente all'ottimizzazione delle copie.

| Percorso | Mediana per istanza | p99 per istanza | Gruppi fuori tempo |
|---|---:|---:|---:|
| JUCE Release, Linux in WSL | 29,02 µs | 96,94 µs · 3,635% | 25 |
| Solo DSP, GCC Windows x64 con `-O3` | 29,90 µs | 85,70 µs · 3,214% | 57 |

### Multi-Voice ottimizzato su Windows x64

Prova offline del processore JUCE in Release con MSVC 19.52, Windows 11 e Ryzen 5 3600X. Stesso profilo Chaos a otto copie, 48 kHz, buffer da 128, venti istanze con editor chiuso. Per ripeterla eseguire `ParallaxProfile.exe --multi` dalla cartella Profile della build.

| Scheduling del processo di prova | Mediana per istanza | p99 per istanza | p99 del gruppo | Massimo del gruppo | Gruppi oltre 2,667 ms |
|---|---:|---:|---:|---:|---:|
| Predefinito di Windows | 27,5 µs | 51,9 µs · 1,946% | 955,4 µs | 8,009 ms | 13 su 22.500 |
| Affinità al processore logico 10 e priorità AboveNormal | 27,6 µs | 44,4 µs · 1,665% | 864,8 µs | 2,861 ms | 1 su 22.500 |

Entrambe le misure con venti istanze rientrano nel 2% al p99. Il plugin lascia invariati affinità e priorità dell'host. La seconda misura modifica solo il processo di prova. Il carico del sistema influisce sui tempi, per esempio nella prova separata con una sola istanza il p99 è stato di 70,4 µs con scheduling predefinito e 42,1 µs con affinità. Gli sforamenti osservati richiedono ancora una verifica in DAW con microfono in diretta.

### Controllo dell'audio dopo l'ottimizzazione

Su Windows x64, il confronto del DSP compilato con GCC a `-O3` prima e dopo l'intervento ha prodotto 960.000 coppie L/R identiche bit per bit. La prova copre 44,1, 48, 96 e 192 kHz, prima con otto copie in Chaos, poi con variazioni di numero, percorso, ritardo, intonazione, bypass e reset. Il test `steadyCopies` confronta il percorso per blocco con il calcolo campione per campione anche dopo il riempimento dell'anello. Il test [Vst3Host](../Tests/Vst3Host.py) isola la copia H in Pedalboard, verifica il ritardo di 40 ms e controlla che il Side scompaia azzerando il volume di H.

### Test di rotazioni e calibrazione

Il test [SpatialTests](../Tests/SpatialTests.cpp) somma due sinusoidi di pari ampiezza a 60 Hz e 1 kHz. Con Bass Mono a 120 Hz, Width e Mix al 100%, scarta il primo secondo e misura nel successivo l'energia laterale fra 50 e 70 Hz rispetto al centro a 60 Hz, comprese le modulazioni dell'orbita. A 48 kHz si ottengono i risultati seguenti.

| Percorso | Prima | Con il nuovo filtro |
|---|---:|---:|
| Binaurale a 70° | −23,86 dB | −40,38 dB |
| Orbita 4D a 1 Hz | −26,38 dB | −42,91 dB |
| Voce 3D, traiettoria Orbita a 1 Hz | −26,64 dB | −43,17 dB |
| Voce 3D, Orbita infinita a 1 Hz | — | −43,17 dB |

Tutti e quattro i percorsi rispettano −30 dB nella prova anche a 44,1, 96 e 192 kHz. Questo valore riguarda la fondamentale a metà del taglio. La transizione vicino al taglio resta graduale. Sul [pad del progetto](audio/pad-mono.wav) il livello RMS della somma mono cambia al massimo di 0,005 dB nei render provati. Nella banda 40–80 Hz il Mid del pad è molto debole (circa −74 dBFS RMS) e il rapporto Side/Mid con la traiettoria Orbita è rimasto vicino a −8 dB. Serve anche l'ascolto su sorgenti con fondamentali basse ben presenti.

Profilo Release offline, Ryzen 5 3600X, 20 istanze, 48 kHz, 128 campioni, editor chiuso, preset Synth Pad, movimento vocale, protezione e tre copie. Dopo 10 s di riscaldamento sono stati misurati 22.500 gruppi in 60 s per modalità con `ParallaxProfile --vortex` e `--scene`. La CI esegue entrambi i profili anche su Windows.

| Ambiente | Vortice, p99 per istanza | Gruppi fuori tempo | Spirale originale, p99 per istanza | Gruppi fuori tempo |
|---|---:|---:|---:|---:|
| Windows x64, solo DSP, GCC 15.2 | 32,70 µs · 1,226% | 0 | 47,80 µs · 1,793% | 10 |
| WSL Linux, processore JUCE, Clang | 66,88 µs · 2,508% | 19 | 79,95 µs · 2,998% | 57 |

Il processore JUCE in WSL supera l'obiettivo del 2%. Il profilo nativo con `PARALLAX_CORE_ONLY` esclude JUCE e l'host. I tempi includono le sospensioni del thread. Restano da verificare il plugin Windows in DAW e la continuità con microfono.

### Misure storiche della 1.3.0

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
