# Stereo parametrico, IC, ILD e ITD

**Obiettivo.** Distinguere la larghezza apparente dal movimento di una sorgente. Una voce può restare perfettamente correlata e spostarsi a sinistra. Un suono può avere bassa correlazione e rimanere bilanciato.

Nel coding stereo parametrico, al downmix si affiancano informazioni spaziali per banda e intervallo temporale. Per un singolo microfono queste informazioni non sono disponibili. Parallax deve scegliere una scena plausibile. Vedi [AudioLabs Erlangen, Parametric Stereo Coding](https://www.audiolabs-erlangen.de/content/resources/aesCodingTutorial/stereoimaging.html).

## Tre indizi con compiti differenti

| Indizio | Grandezza | Prova di controllo a 48 kHz |
| --- | --- | --- |
| IC o ICC | Somiglianza tra i canali. Specificare se si intende correlazione a ritardo zero, massimo al variare del ritardo o coerenza spettrale. | Due copie della stessa sinusoide a 1 kHz distanti 12 campioni danno correlazione zero a ritardo nullo, pur essendo una la copia dell'altra. |
| ILD | Differenza di livello tra le orecchie. Sul segnale elettrico si misura l'analogo intercanale `20 log10(RMS(L)/RMS(R))`. | Con `L = 1,2 x` e `R = 0,8 x` si hanno +3,52 dB a sinistra, correlazione +1 e Mid identico a x. |
| ITD | Differenza di tempo di arrivo alle orecchie. Nei canali è la differenza di ritardo, in secondi o campioni. | A 1 kHz, 24 campioni sono 0,5 ms, cioè mezzo periodo. Con ampiezze uguali la media si annulla. |

Gli esempi sono verificabili nel [laboratorio](laboratorio.md). Le grandezze intercanale sono proxy elettrici. La posizione dei diffusori e l'ambiente intervengono prima che il suono raggiunga le orecchie. Una stima del ritardo da un tono periodico è ambigua a meno di interi periodi.

## Traduzione nei parametri di Parallax

- `Width` scala una componente laterale decorrelata. Se la si moltiplica per un oscillatore cambia soprattutto l'apertura. Per ottenere una direzione ripetibile serve controllare anche lo sbilanciamento L/R.
- Una prova semplice usa `S = w (D + p H)`. D è il Side decorrelato, H una parte delle medio-alte dell'ingresso coerente con il Mid e p un movimento bipolare lento. Se H coincide con il segnale di una banda, su quella banda il contributo diretto diventa `1+p` a sinistra e `1−p` a destra per w = 1. Scegliere p nullo a movimento spento. Controllare i picchi quando si sommano i due contributi.
- Con `Depth` limitare l'escursione, con `Rate` fissare la velocità. Verificare su pad sostenuto che il bilanciamento cambi segno. Ridurre il movimento sugli attacchi, proteggere i bassi e mantenere il [Mid invariato](04-mid-side.md).
- Un ritardo intercanale variabile comporta interpolazione e possibili variazioni di altezza. Tenerlo come variante da confrontare dopo le prove di guadagno, evitando di ritardare il centro.

## Costo in diretta

Con bande disponibili, bilanciamento e statistiche di livello richiedono un numero costante di operazioni per campione e per banda. Aggiornare le letture in dB a frequenza di controllo e sospenderle in assenza di energia. Una ricerca diretta del ritardo su N campioni e K scarti costa circa N×K prodotti per finestra. Per il primo ascolto bastano i guadagni e la [correlazione a ritardo nullo](08-correlazione.md). Il ritardo di stima può rallentare la risposta dei comandi senza imporre attesa al Mid.
