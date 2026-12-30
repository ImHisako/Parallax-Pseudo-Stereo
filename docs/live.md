# Parallax 1.1 · Live / I/O

Premi **Live / I/O** nel pannello Assistente. I controlli delle scene e delle connessioni prendono il posto dei misuratori. Premi **Misuratori** per tornare alla vista precedente. Le connessioni rimangono attive finché l'istanza del processore esiste e l'host esegue il ciclo dei messaggi JUCE.

## Dal microfono al suono stereo

Parti da Init e lascia **Mono Safe** acceso. Con Spatial Mode su Stereo e Full Auto Pan spento prova **Neural Stereo** e **Artifact Guard** prima separatamente, poi insieme. Confronta il risultato con Mix a zero e usa Mono Check per sentire la somma. Il motore genera il Side a partire dalla sorgente e conserva il centro. Il modello non può ricostruire la posizione originale degli strumenti di una registrazione mono.

| Controllo | Effetto |
| --- | --- |
| Neural Stereo | Regola l'ampiezza dei due contributi decorrelati sotto e sopra 1,8 kHz in funzione delle caratteristiche del segnale. |
| Transient Preserve | Riduce l'invio degli attacchi agli all-pass. Con Artifact Guard regola anche quanto attenuare le code già presenti durante un nuovo attacco. |
| Artifact Guard | Confronta i picchi laterali con gli inviluppi di banda e recupera il guadagno gradualmente. Può ridurre la larghezza su batteria e materiale molto percussivo. |
| Auto | Considera l'energia stereo già presente, gli attacchi e la classificazione spettrale. Applica anche una regolazione indipendente per banda. |
| Live Mode | Evita la FFT di analisi del motore. Mantiene gli inviluppi di attacco, la misura Mid/Side, il modello se attivo, le rampe e le protezioni. Si perde la distinzione spettrale fra tono e rumore. Lo spettro grafico resta disponibile separatamente. |

Per **Reference Match**, fai suonare lo stereo di riferimento per almeno un secondo e premi **Acquisisci riferimento**. In Stereo si salvano sia il rapporto complessivo Side/Mid sia la differenza in dB fra i rapporti delle bande alta e bassa. Se mancano informazioni stereo in una banda, Reference Tilt torna a zero. Il controllo va da −12 a +12 dB. Un valore di +6 dB alza di 3 dB il contributo alto e abbassa di 3 dB quello basso. Il risultato dipende dalla sorgente, da Width, da Mix e dalle protezioni. Parallax conserva solo due numeri. Il riferimento riguarda l'ampiezza stereo, senza clonazione del timbro o della registrazione.

## Scene e cartella cloud

**Salva 1…4** memorizza le regolazioni correnti nella scena corrispondente. **Scena 1…4** le richiama con lo smoothing dei parametri. La memorizzazione sostituisce il contenuto della scena. Le quattro memorie locali rimangono disponibili fino alla chiusura dell'istanza. Per conservare un preset indipendente dalla sessione puoi sempre usare **Salva** nella barra superiore.

1. Sul primo computer scegli **Cloud…** e seleziona una cartella dedicata già sincronizzata dal tuo client, ad esempio OneDrive, Dropbox o iCloud Drive. Mantieni i file disponibili in locale.
2. La vista passa alle quattro scene di quella cartella. Una cartella vuota parte con tutte le scene libere. Dopo la lettura iniziale premi **Salva 1**. Il worker scrive `Parallax-Live-1.xml` tramite un file temporaneo. Solo questo comando avvia la scrittura.
3. Sul secondo computer scegli la stessa cartella sincronizzata. L'istanza controlla i quattro file ogni due secondi e aggiorna le memorie. Per cambiare il suono premi **Scena 1**. La latenza del trasferimento fra macchine dipende dal client.
4. **Scollega** ripristina le memorie locali. La cartella e le connessioni vanno scelte nuovamente alla creazione di un'altra istanza. Nessuna credenziale, porta, cartella o registrazione è inclusa nei preset.

Un file XML non valido lascia disponibile l'ultima versione valida. Se il file è cambiato dalla lettura precedente al momento del salvataggio, Parallax segnala il conflitto e importa la versione esterna senza sovrascriverla. Verifica prima di salvare di nuovo. Evita modifiche simultanee su più computer. La risoluzione di conflitti fra copie offline dipende dal servizio di sincronizzazione. Lo stato mostrato riguarda la cartella locale e non conferma l'upload del client.

## MIDI e OSC

Le porte sono inizialmente chiuse. **Scegli MIDI…** apre un ingresso MIDI di sistema fisico o virtuale. Per scollegarlo scegli **Disattivato**. Il plugin rimane un effetto audio senza bus MIDI dell'host. Per comandarlo dalla DAW invia i messaggi di controllo a una porta MIDI virtuale selezionata in Parallax. Sono accettati tutti i canali MIDI, i messaggi CC e i Program Change 0…3 per richiamare le scene 1…4. Evita di condividere la stessa porta fra istanze che richiedono comandi diversi.

| CC | Parametro | CC | Parametro |
| --- | --- | --- | --- |
| 1 | Motion | 17 | Rate |
| 7 | Output Gain da −24 a +12 dB | 18 | Depth |
| 11 | Mix | 19 | Azimuth |
| 16 | Width | 20 | Elevation |
| 21 | Spatial Mode | 22 | Pan Depth |

I valori 0…127 coprono linearmente l'intervallo fisico del parametro. I messaggi passano per una coda di 255 elementi e il thread dei messaggi la legge ogni 8 ms. A coda piena gli eventi in eccesso sono scartati. L'automazione rispetta le rampe audio e non è precisa al singolo campione.

Per OSC premi **Avvia OSC** sulla porta UDP scelta, inizialmente 9000. Il ricevitore accetta solo messaggi sul computer locale, indirizzo `127.0.0.1`. Usa porte diverse fra le istanze. Un singolo float32 da 0 a 1 all'indirizzo `/parallax/<id>` copre l'intervallo fisico del parametro, con arrotondamento allo scatto previsto. Ad esempio `/parallax/width` con 0,75 imposta Width al 150% e `/parallax/neuralStereo` con 1,0 attiva il modello. `/parallax/scene` richiede un intero int32 da 1 a 4. **Ferma OSC** chiude il ricevitore. Nei sistemi con editor e motore ospitati in processi diversi, come Equalizer APO, la porta appartiene all'istanza in cui viene aperta.

## Uscite su diffusori

Nella DAW scegli ingresso mono o stereo e uscita 5.1 o 7.1.2. La DLL VST2 rimane stereo. Con un bus multicanale selezionato, Azimuth ed Elevation pilotano il posizionamento sui diffusori. 4D e 8D attivano le orbite. Le altre scelte mantengono la posizione fissa. Il processore invia il Side originale alla coppia frontale, normalizza i guadagni del Mid in potenza e mantiene al centro i bassi esclusi dal movimento. I meter mostrano i canali frontali L/R. Mix a zero e bypass riportano l'ingresso sulla coppia frontale.

**LFE Send** invia una copia del Mid filtrata con due poli a 120 Hz, con guadagno massimo di 0,25. Rimane a zero in assenza di una scelta esplicita. Il canale LFE è distinto dalla gestione dei bassi del sistema di ascolto.

Per Dolby Atmos, assegna i canali del **bed 7.1.2** agli ingressi del renderer nell'ordine L, R, C, LFE, Ls, Rs, Lrs, Rrs, Ltm, Rtm. L'uscita è PCM multicanale. Rendering, oggetti, metadati e produzione di un master Atmos richiedono strumenti esterni. Vedi la [guida Dolby sui bed](https://professionalsupport.dolby.com/s/article/What-are-Beds-and-Objects-in-Dolby-Atmos) e le [indicazioni sul routing](https://professionalsupport.dolby.com/s/article/What-channel-order-should-be-used-for-assigning-bed-audio-to-the-Renderer).
