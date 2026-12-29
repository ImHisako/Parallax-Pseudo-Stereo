# Parallax 0.4 · Analisi, movimento e ascolto mono

Per confrontare il risultato con il dry, lasciare Output Gain a 0 dB e alternare Mix fra 0 e 100%. Per sentire il movimento provare un suono sostenuto ricco di alte frequenze, con Motion al 60%, Depth al 50% e Rate a 0,25 Hz. I [valori iniziali e gli ID per l'host](parametri.md) sono comuni a VST2, VST3 e Standalone.

## Percorso in tempo reale

Il Mid è la media dei canali in ingresso. Il processore invia il segnale diretto in uscita dal primo campione. Una copia del Mid alimenta due percorsi paralleli con crossover Linkwitz-Riley del quarto ordine a 1,8 kHz e cascate all-pass indipendenti. La banda alta usa ritardi più brevi. Il segnale diretto conserva la propria fase.

- La FFT usa gli ultimi 512 campioni con finestra Hann, passo 128 e sovrapposizione del 75%. Il primo spettro arriva dopo 512 campioni. Il primo confronto fra due spettri arriva dopo 640 campioni. A 48 kHz sono rispettivamente 10,67 e 13,33 ms di storia. Il percorso diretto ha zero campioni di latenza dichiarata.
- Due inviluppi di 1 e 25 ms per banda reagiscono anche prima della prima FFT. Il flusso spettrale positivo rafforza la stima di un attacco. La maschera decade in 30 ms. Transient Preserve riduce il contributo degli attacchi alla decorrelazione e al movimento.
- L'analisi distingue silenzio, attacco, suono tonale e spettro ampio con soglie su energia, flusso e concentrazione spettrale. Si tratta di una stima del contenuto nel frame. Non riconosce lo strumento. Un attacco riduce ulteriormente l'apertura. La potenza di Side già presente in ciascuna banda limita la nuova aggiunta con una rampa esponenziale di 40 ms.
- Le tabelle FFT, gli anelli di ritardo e la memoria della correlazione sono preparati prima dell'elaborazione. Il thread audio pubblica la lettura del meter tramite un valore atomico. Dalla versione 0.5 l'editor legge a 30 Hz. La FFT concentra parte del lavoro ogni 128 campioni. La [versione 0.6](ottimizzazione.md) salta le trasformazioni inutili e sospende il ramo elaborato a bypass completo. Il margine CPU ai buffer più piccoli richiede ancora misure su hardware reale.

## Movimento e bassi

Il movimento dipende dalla semidifferenza fra due letture della forma d'onda, separate da Phase Offset. Motion e Depth ne regolano l'ampiezza. Low Motion e High Motion pesano separatamente i due rami. Il valore iniziale di Low Motion è zero. Humanize deforma la progressione interna al ciclo lasciando invariata la durata totale. Random interpola quattro valori per giro generati con una sequenza ripetibile. Draw interpola otto punti con chiusura periodica. Un filtro di 4 ms attenua le discontinuità. One Shot sfuma agli estremi del ciclo.

Bass Mono filtra la componente laterale **aggiunta** con un passa-alto Butterworth del sesto ordine. La banda bassa destinata al movimento viene filtrata anche prima della modulazione. I bassi stereo presenti nella sorgente restano intatti. Il test a 60 Hz usa taglio a 120 Hz, Width al 200%, onda quadra a 10 Hz e movimento al massimo su entrambe le bande. La soglia è −30 dB per il rapporto RMS fra Side e Mid. Tagli più bassi lasciano passare più energia laterale.

## Correlazione e livelli

Il meter misura Pearson su 50 ms aggiornati ogni 5 ms, dopo la protezione dei picchi e prima di Mono Check e del bypass. Un canale sotto la soglia RMS di −60 dBFS, una varianza trascurabile o una finestra incompleta producono la lettura `--`. La correlazione può essere negativa già nella sorgente.

Mono Safe agisce sulla sola aggiunta. Dopo 50 ms consecutivi sotto 0,10 moltiplica la larghezza adattiva per 0,90 fino al minimo del 5%. Sopra 0,25 per 50 ms risale di due punti percentuali. Tra le soglie mantiene il bersaglio. Le costanti di raccordo sono 10 ms in riduzione e 150 ms in recupero. Durante il bypass o con Width o Mix a zero la misura prosegue senza nuove decisioni di riduzione. Il controllo non può riparare una sorgente già in opposizione di fase.

Per ogni aggiunta S si ottengono L + S e R − S. La somma annulla il contributo generato anche con movimento attivo. Mono Check porta entrambi i canali a (L + R) / 2 con rampa di 20 ms. Il bypass ha precedenza e ritorna al dry in 10 ms. I test confrontano l'energia di L + R con l'ingresso a guadagno unitario, con tolleranza relativa di 0,000001. Verificano anche una variazione del Side inferiore a 0,1 dB su 30 finestre da 50 ms dopo 500 ms di assestamento, con tono a 1 kHz e movimento disattivato. Questa misura circoscrive la verifica del pompaggio al segnale di prova.

Il limiter riduce prima il Side aggiunto per rispettare il margine residuo. Se il segnale diretto amplificato supera il fondo scala, attenua entrambi i canali insieme. Attacco immediato e rilascio di 50 ms. In questo caso, o variando Output Gain, anche il livello del centro cambia. Il limite di ±1 vale per i picchi campionati in elaborazione attiva. Restano possibili picchi intercampione e variazioni di loudness. Il processo non normalizza i LUFS.

## Prove di ascolto ancora necessarie

Confrontare dry, effetto e Mono Check a livello comparabile su voce, chitarra acustica, pad e batteria. Su auricolari e monitor verificare stabilità del centro, attacchi e bilanciamento. Ripetere sullo smartphone e su un sistema mono fisico osservando eventuali perdite di corpo. Annotare dispositivo, percorso, impostazioni e passaggio ascoltato. Una somma numerica non documenta la resa del dispositivo. Per il microfono in tempo reale e l'uso in Equalizer APO resta da provare il percorso completo nell'host.
