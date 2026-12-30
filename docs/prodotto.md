# Parallax · Specifica di prodotto 1.0

**Parallax** è il nome provvisorio di un plugin che trasforma in tempo reale il segnale di un microfono mono in pseudo-stereo. Chi parla, canta o suona deve poter sentire il risultato in cuffia o trasmetterlo in diretta, senza prima registrare una traccia. La versione 1.0 si concentra sull'upmix di sorgenti mono con controllo adattivo della larghezza.

> La voce resta vicina e al centro, mentre le risonanze si aprono ai lati e possono muoversi lentamente senza trascinare il basso.

## Uso in tempo reale

**Microfono mono → Parallax → monitoraggio stereo o trasmissione in diretta**

Il plugin deve elaborare ogni blocco audio mentre arriva e consentire di regolare larghezza, movimento e mix durante l'ascolto. L'elaborazione continua anche con l'interfaccia chiusa. Se l'host non fornisce un tempo musicale, il movimento funziona a velocità libera.

Il requisito vale in una DAW, in modalità Standalone e in una catena audio di sistema. Equalizer APO è un esempio di questo ultimo scenario su Windows. La compatibilità con un host specifico va verificata separatamente.

## Dove deve funzionare

| Priorità | Sorgente | Risultato atteso |
| --- | --- | --- |
| Principale | Voce parlata o cantata, podcast e broadcast | Consonanti definite al centro, spazio discreto sulle vocali. Su un altoparlante singolo le parole rimangono nitide. |
| Principale | Chitarra acustica | Il pizzico conserva posizione e attacco. La coda delle corde acquista larghezza senza sembrare una seconda esecuzione. |
| Principale | Synth pad | Il registro alto si muove da sinistra a destra con continuità. Le fondamentali basse rimangono ferme. |
| Secondaria | Batteria ripresa in mono | Cassa e rullante restano a fuoco. Piatti e ambiente possono estendersi ai lati. |

Il primo ascolto deve funzionare con movimento disattivato. Chi vuole animare la scena può alzare `Motion` indipendentemente da `Width`. In caso di conflitto, preservare la leggibilità in mono ha la precedenza sulla larghezza.

## Riferimenti sonori

Apri la [moodboard interattiva](moodboard.html) in un browser locale. Durante la riproduzione puoi passare da mono a stereo nello stesso punto della traccia. Le forme e i colori illustrano il carattere cercato per ciascun suono.

| Studio | Ingresso mono | Obiettivo stereo | Durata | Correlazione L/R |
| --- | --- | --- | ---: | ---: |
| Centro fermo | [Voce](audio/voce-mono.wav) | [Voce con apertura discreta](audio/voce-stereo.wav) | 6,5 s | 0,920 |
| Attacco e risonanza | [Chitarra](audio/chitarra-mono.wav) | [Corde con code più ampie](audio/chitarra-stereo.wav) | 8 s | 0,828 |
| Movimento lento | [Pad](audio/pad-mono.wav) | [Pad in movimento](audio/pad-stereo.wav) | 9 s | 0,531 |

Le sorgenti originali sono state generate con Sound, ridotte a mono e regolate a −24,5 dBFS RMS. Nel parlato inglese sono state accorciate le pause. Per creare gli esempi stereo offline è stata aggiunta una componente laterale filtrata, con segno opposto sui due canali e movimento lento sul pad. Questi studi guidano lo sviluppo del plugin.

La correlazione è misurata sull'intera traccia e descrive questi esempi. Per verificarne la compatibilità mono usa i WAV PCM a 48 kHz e 16 bit. La media dei canali restituisce esattamente ogni campione del rispettivo ingresso. Le copie MP3 servono solo all'ascolto.

## Piattaforme e formati

| Destinazione | Primo formato da verificare | Altri formati previsti |
| --- | --- | --- |
| Windows 10 e 11 x64 | VST3, Standalone, VST2 per host legacy | AAX e CLAP in fase di distribuzione |
| macOS Apple Silicon e Intel | VST3, AU, Standalone | AAX e CLAP in fase di distribuzione |

Windows x64 è la prima piattaforma di sviluppo. Standalone serve anche per provare l'ingresso microfonico senza DAW. La DLL VST2 è destinata a host legacy come Equalizer APO. La compatibilità in diretta va confermata nell'host. Linux resta opzionale dopo la 1.0 e viene usato in CI per il test in Ardour. Le build macOS sono rinviate alla fine del progetto.

## Budget per il monitoraggio in tempo reale

- **Latenza massima di elaborazione** — 0 campioni aggiunti e 0 dichiarati all'host. Misurare separatamente il ritardo dovuto al dispositivo, ai driver e ai buffer dell'host. Verificare con un impulso e con il percorso dry in parallelo. L'analisi può usare campioni passati senza ritardare il segnale in attesa di un blocco futuro.
- **CPU per istanza** — Al massimo il 2% del tempo disponibile per blocco al 99° percentile. A 48 kHz con blocchi di 128 campioni il tempo disponibile è 2,667 ms, quindi il limite è 53,3 µs per chiamata a `processBlock` al percentile indicato.
- **Protocollo** — Misurare in Release su Ryzen 5 3600X, con GUI chiusa, analisi e movimento attivi. Dopo 10 s di riscaldamento raccogliere 60 s di tempi per blocco. Ripetere con 20 istanze e verificare l'assenza di interruzioni audio. Annotare separatamente i risultati su macOS.

Questi limiti sono obiettivi di progetto. Consulta le [misure delle prestazioni](fase-11/risultati.md) e le [verifiche di compatibilità](qa.md) per i risultati ottenuti.

## Criteri di successo

Per la prova di riferimento usare un ingresso mono con almeno 6 dB di margine, `Mix` al 100%, `Output Gain` a 0 dB, `Mono Safe` attivo e `Bass Mono` a 120 Hz. Evitare l'intervento del limiter durante le misure di trasparenza. Confrontare a volume percepito equivalente in cuffia, sui monitor e su un singolo altoparlante.

| Proprietà | Come giudicare il risultato |
| --- | --- |
| Uso in diretta | Parlare o suonare al microfono ascoltandosi in cuffia. Cambiare i controlli, chiudere l'editor e continuare a suonare. Il flusso deve proseguire senza blocchi persi, interruzioni o ritardo aggiunto dal plugin. |
| Larghezza | Passando da `Width` 0% a 100% a movimento fermo, l'ascoltatore distingue un'apertura sui lati. A 0% i due canali coincidono. A 100% l'energia laterale aumenta senza spostare la voce dal centro. |
| Naturalezza | Le consonanti e il pizzico restano singoli e nitidi. Le code non devono produrre un secondo attacco, un eco distinto o un timbro metallico. |
| Compatibilità mono | Confrontare `M = (L + R) / 2` con l'ingresso. Su ciascuna clip la variazione di livello RMS deve rimanere entro ±0,5 dB. All'ascolto nessuna parola o nota deve svuotarsi, anche durante il movimento. |
| Bassi stabili | Con una sinusoide a 60 Hz e movimento attivo, il livello RMS di `S = (L − R) / 2` deve essere almeno 30 dB sotto quello di `M` a regime. Ripetere sul pad verificando che il basso resti al centro. |
| Assenza di artefatti | Automatizzare larghezza, movimento e mix, poi attivare e disattivare il bypass. Nessun click, salto di livello, pompaggio o clipping. Verificare anche che tutti i campioni siano finiti. |

Registrare separatamente misure e impressioni di ascolto. Il solo rispetto della tolleranza RMS può nascondere cancellazioni in singole bande.
