# Parallax 0.6 · Prestazioni in tempo reale

## Percorso audio

Con i parametri stabili il processore legge un solo insieme di controlli per blocco. Le rampe attive continuano ad avanzare per campione, anche durante il bypass. Il layout 1→2 legge il canale sinistro per entrambi gli ingressi prima di sovrascrivere l'uscita. Con l'editor chiuso vengono saltate le scritture dei campioni per i grafici. La correlazione e il riferimento stereo rimangono disponibili. I valori lineari di guadagno e riferimento vengono ricalcolati al cambio del rispettivo controllo.

La [FFT audio](../DSP/Fourier.h) mantiene 512 campioni con finestra Hann, passo 128 e analisi causale. I primi due stadi sfruttano l'ingresso reale. Le tabelle preparate all'avvio permettono di elaborare quattro operazioni indipendenti in parallelo su x86 con SSE2. Le altre piattaforme usano il percorso scalare. Il progetto non richiede AVX. Entrambi i percorsi sono confrontati con una DFT diretta su tutte le frequenze da zero a Nyquist e tre posizioni della finestra circolare.

Una finestra composta interamente da zeri non richiede trasformazione. Il flusso successivo parte da uno spettro nullo. Con Transient Preserve a zero e Auto spento, la FFT non ha utilizzatori e il motore continua a raccogliere i campioni senza eseguirla. Alla riattivazione la prima misura riparte senza confronti con uno spettro obsoleto. Reference Match usa le potenze del segnale nel dominio del tempo. Lo spettro grafico rimane indipendente, sul thread dell'editor.

Dopo la dissolvenza di 10 ms in bypass la coppia dry passa direttamente in uscita, anche sopra il fondo scala. Il motore mantiene la fase del movimento, il tempo di One Shot, la misura del riferimento e la correlazione sul dry. Sospende analisi spettrale, crossover, all-pass, filtri del Side e limitazione. Gli anelli di ritardo vengono invalidati al completamento della dissolvenza. In uscita dal bypass i filtri ripartono senza code precedenti e la componente elaborata rientra gradualmente. Per la prima FFT servono di nuovo 512 campioni di storia. Un bypass esterno che interrompe i callback resta sotto il controllo dell'host.

## Verifiche sul callback

La memoria dei ritardi, della finestra di correlazione e dello scratch VST2 viene dimensionata in preparazione. Tabelle FFT e campioni per i grafici hanno capacità fissa. Il processore non alloca buffer in funzione del blocco in arrivo. La DLL suddivide i blocchi grandi usando lo spazio già preparato. La coda grafica ha un produttore e un lettore. Gli indici e le letture condivise usano tipi atomici verificati come lock-free alla compilazione.

Il test [realtime](../Tests/RealtimeTests.cpp) sorveglia le chiamate al processore JUCE in 1→2 e 2→2 a 44,1, 48 e 96 kHz con buffer da zero fino a 2048 campioni. Copre primo blocco, cambi di programma fra i blocchi, tempo sintetico, bypass e coda grafica piena. Verifica gli hook con un controllo positivo prima di misurare. Intercetta new e delete, anche allineati. Su Linux il linker intercetta anche le funzioni C di allocazione e rilascio, mutex e lock di lettura e scrittura POSIX usati dagli oggetti collegati. Le misure riguardano il codice del processore attraversato nei test. Non coprono il comportamento interno di librerie dinamiche, chiamate del dispositivo o codice fornito da DAW esterne. In particolare, la richiesta del tempo dipende dall'implementazione dell'host.

L'impulso sul primo campione verifica la coincidenza del Mid con il dry oltre al valore di latenza dichiarato. I test su DLL e processore controllano la trasparenza dopo la rampa. La latenza dei driver e del dispositivo va misurata separatamente.

## Profilazione riproducibile

[ParallaxProfile](../Tests/Profile.cpp) è incluso nell'archivio Windows in `Profile/ParallaxProfile.exe`. Eseguirlo dalla cartella estratta in PowerShell, senza installare nulla e senza aprire il microfono.

```powershell
.\Profile\ParallaxProfile.exe
```

Usare la build Release. Il report della macchina CI Windows si trova accanto all'eseguibile in `results.txt`. Il profilo usa una e poi venti istanze JUCE indipendenti in serie sullo stesso thread, con buffer distinti, preset Synth Pad, editor chiuso, analisi e movimento attivi. Il segnale ripetibile contiene due toni e rumore. Mancando un BPM dell'host, il preset usa la propria frequenza libera. L'audio viene elaborato offline senza attese artificiali. Per ogni configurazione attiva vengono elaborati 10 secondi di riscaldamento e 60 secondi di audio a 48 kHz in blocchi da 128, pari a 22.500 blocchi misurati per istanza. Il confronto in bypass usa 1 secondo di riscaldamento e 5 secondi di misura.

- `median_us` e `p99_us` sono mediana e 99° percentile delle singole chiamate, in microsecondi. Con 20 istanze il campione statistico è di 450.000 chiamate. Il p99 include l'effetto della schedulazione e il costo del cronometro.
- `p99_pct` esprime il tempo della chiamata in percentuale dei 2666,67 µs disponibili per blocco. L'obiettivo del 2% equivale a 53,33 µs per istanza. I runner condivisi servono a rilevare regressioni. Il riferimento hardware del progetto è il Ryzen 5 3600X.
- `group_p99_us` e `group_max_us` misurano il blocco completo di tutte le istanze. `over_budget` conta i gruppi che superano 2666,67 µs. Sono possibili rischi di interruzione, da distinguere dagli xrun misurati da un dispositivo fisico. Il controllo dei campioni avviene fuori dalla regione cronometrata.
- La variante compilata con `PARALLAX_CORE_ONLY` usa il solo nucleo DSP e i valori del medesimo preset. Serve a confrontare versioni sulla stessa macchina senza includere il costo del wrapper, delle rampe JUCE e dei misuratori dell'editor.

La [sessione Ardour](../Tests/ArdourProfile.lua) inserisce venti VST3 sul master del backend Dummy. Dopo 10 secondi di riscaldamento rileva il carico riportato dal motore 240 volte a intervalli di 250 ms e controlla che il trasporto avanzi. Il buffer è quello del backend e viene riportato insieme al risultato. Questa sessione senza ingresso fisico affianca la prova con segnale sintetico nel processore JUCE.

## Copertura delle piattaforme

La CI esegue la suite nativa su Windows Server e Linux. Su Linux esegue anche le prove della FFT e del motore adattivo sotto QEMU con modello Conroe. L'emulazione verifica il set di istruzioni del DSP. Per validare le prestazioni occorre la macchina fisica. Rimangono distinte le prove sulle edizioni desktop Windows 10 e 11. Le build e le verifiche di Apple Silicon sono rinviate alla fine del progetto.
