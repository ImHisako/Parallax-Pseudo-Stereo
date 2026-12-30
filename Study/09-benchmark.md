# Confronto tra cinque plugin per l'upmix mono

**Stato.** Studiata la documentazione di tutti e cinque i prodotti. Ascoltate e misurate le uscite di **Polyverse Wider 2** e **Voxengo Stereo Touch** sulle stesse sorgenti. Per gli altri tre prodotti sono riportate solo funzioni documentate e prove da fare. WIDE e Wider sono due prodotti distinti.

## Cosa offre ciascuno e cosa resta scoperto per Parallax

Le lacune sono riferite al caso d'uso di un microfono in diretta. Una funzione non descritta dal produttore resta da verificare. Non si può dedurre la qualità del suono dall'elenco dei controlli.

| Prodotto | Funzione documentata da confrontare | Limite o punto aperto per Parallax |
| --- | --- | --- |
| [Zynaptiq WIDE](https://www.zynaptiq.com/wide/wide-overview/) | Estrazione di componenti tempo-frequenza e risintesi. La curva BIAS distribuisce l'intervento tra le frequenze. | L'impostazione di partenza può conservare materiale aggiunto in mono. Verificare la modalità in cui l'effetto scompare nel downmix e misurare la latenza effettiva. |
| [Polyverse Wider 2](https://polyversemusic.com/docs/wider-manual/) | All-pass e comb, intensità fino al 200%, esclusione delle basse e controllo mono. | L'interfaccia provata non offre una regolazione indipendente del movimento né una protezione degli attacchi regolabile. A parità di intensità il livello laterale cambia con la sorgente. |
| [Brainworx bx_stereomaker](https://files.plugin-alliance.com/products/bx_stereomaker/bx_stereomaker_manual_en.pdf) | Genera un Side virtuale, con Tone, Hi-Damp, Pan/Tilt e ascolto separato di M e S. | In configurazione 2→2 riduce a mono l'ingresso prima di elaborarlo. Se Parallax accetterà anche stereo reale, dovrà distinguere esplicitamente come trattarlo. Il manuale non descrive un movimento autonomo sincronizzabile. |
| [Voxengo Stereo Touch](https://www.voxengo.com/files/userguides/VoxengoStereoTouch_en.pdf/getbyname/Voxengo%20Stereo%20Touch%20User%20Guide%20en.pdf) | Due ritardi sul Side, guadagno, filtri e inversione di polarità del secondo ritardo. | I parametri provati non includono la riduzione adattiva del Side sui transienti. Il produttore [consiglia sorgenti senza attacchi troppo netti](https://www.voxengo.com/product/stereotouch/). |
| [iZotope Ozone Imager 2](https://izotope.com/products/ozone-imager) | Width regola il bilanciamento M/S. Stereoize I usa ritardi, Stereoize II decorrelazione con rumore sparso e convoluzione, secondo la [guida iZotope](https://izotope.com/community/blog/6-tips-for-using-imager-in-ozone-9). | Sul mono puro serve attivare Stereoize perché manca il Side da amplificare. Nei controlli della versione gratuita non è documentato un taglio dedicato per fermare i bassi. |

### WIDE come termine di confronto

Distinguere due domande. Il downmix conserva i dettagli della sorgente? Il downmix è identico all'ingresso? Un algoritmo può aggiungere informazioni gradevoli che sopravvivono al mono e soddisfare solo la prima condizione. Confrontare l'impostazione iniziale di WIDE con quella che elimina l'effetto in mono, sulla stessa voce e con BIAS invariato. Misurare il residuo prima di compensare il livello e poi dopo una sola compensazione scalare. Ripetere sul pad con e senza intervento sulle basse.

Non è stata trovata una copia utilizzabile di WIDE. La [prova ufficiale](https://www.zynaptiq.com/wide/wide-downloads/) richiede un account iLok. Manca anche bx_stereomaker, per cui [Plugin Alliance prevede un'attivazione](https://support.plugin-alliance.com/hc/en-us/articles/52323590977684-Plugin-Alliance-Activation-Manual). Il file locale `iZOzoneImager2.dll` 2.0.0.46 non espone gli ingressi standard VST2 o VST3. Per l'ascolto serve il plugin caricabile o un'esportazione già elaborata. Non sono stati installati o attivati prodotti.

## Prove su plugin locali

Un host di prova separato ha elaborato i [WAV del progetto](../docs/prodotto.md) in modalità offline. Sono stati usati i file presenti in `C:\Program Files\EqualizerAPO\VSTPlugins`. La configurazione dell'audio di sistema è rimasta invariata. Queste prove non misurano il comportamento dal vivo dentro Equalizer APO.

| Impostazione | Wider 2.0.0, `WiderV2.dll` | Stereo Touch 2.14, `Stereo Touch.dll` |
| --- | --- | --- |
| Controlli | Amount 50%, Low Bypass 156 Hz, Power attivo, Mono spento | Delay 1 a 21,5 ms e −9 dB, Delay 2 spento, HPF 100 Hz e LPF 10 kHz attivi, uscita predefinita indicata a −6 dB |
| Valori normalizzati VST2, indici da zero | `0=0.25`, `1=0.30` | `1=0.16`, `2=0.3125`, `7=1`, `9=1`, guadagno uscita `10≈0.25101` |
| Latenza dichiarata e primo campione Mid su impulso | 0 e 0 campioni | 0 e 0 campioni |
| Primo campione Side sopra 0,00001 in valore assoluto, impulso di ampiezza 0,25 | 72 campioni, 1,50 ms | 1.030 campioni, circa 21,46 ms |

Protocollo a 48 kHz, blocchi di 128 campioni float32, ingresso duplicato su L e R. Una nuova istanza per configurazione, 2 s iniziali di silenzio, quindi voce, chitarra, pad, tono a 60 Hz per 1 s e impulso, con 1 s di silenzio dopo ciascuna sorgente. Analisi sui soli campioni originali, prima di regolare il volume per l'ascolto. Sul tono si considera il secondo mezzo secondo. La comparsa del Side in ritardo è parte dell'effetto. Il centro è già presente al primo campione.

### Misure

`ΔM` è il rapporto RMS in dB tra la media dei canali e l'ingresso. `S/M` è il rapporto RMS laterale/centrale. Il bilanciamento è `20 log10(RMS(L)/RMS(R))`. Un valore positivo indica più energia a sinistra. La correlazione ρ è quella di Pearson a ritardo zero.

| Plugin | Ingresso | ΔM (dB) | S/M (dB) | ρ | L/R (dB) |
| --- | --- | ---: | ---: | ---: | ---: |
| Wider | Voce | 0,000 | −6,46 | 0,632 | +0,52 |
| Wider | Chitarra | 0,000 | −8,90 | 0,782 | −1,45 |
| Wider | Pad | 0,000 | −7,11 | 0,679 | −1,00 |
| Stereo Touch | Voce | +0,045 | −9,40 | 0,794 | +0,15 |
| Stereo Touch | Chitarra | +0,045 | −10,13 | 0,884 | +3,33 |
| Stereo Touch | Pad | +0,045 | −9,62 | 0,843 | −2,71 |

La piccola differenza di Stereo Touch è compatibile con un guadagno comune. Calcolando `k = Σ(x M)/Σ(x²)` si trova 1,005176. Il residuo `RMS(M/k−x)/RMS(x)` è sotto −154 dB su tutte le tre tracce per entrambi i plugin. Con uscita di Stereo Touch impostata manualmente a 0 dB sul doppio mono, il Mid sale invece di 6,02 dB e il picco della voce arriva a +2,07 dBFS nel buffer float. Il guadagno di ingresso va verificato prima del confronto.

Al tono di 60 Hz il rapporto S/M è −39,46 dB con Wider e −14,83 dB con Stereo Touch. Le frequenze di protezione e le impostazioni sono diverse. Sono dati sulle configurazioni scelte, inadatti a classificare i prodotti. Con Wider al 100% e Low Bypass disattivato, S/M è circa 0 dB, la correlazione delle tre clip è vicina a zero e il Mid resta invariato a precisione numerica.

### Note d'ascolto

Per ogni estratto sono state ascoltate in sequenza sorgente, Wider e Stereo Touch, regolate allo stesso RMS complessivo, e poi le due componenti laterali isolate. Le copie di ascolto sono state ricampionate a 16 kHz per la sequenza e 24 kHz per il Side. Le misure usano i dati a 48 kHz. La valutazione è limitata a questi estratti, senza prova su monitor o ascolto cieco.

- **Voce, 0,31–2,95 s.** La prima frase rimane comprensibile in entrambi i casi. Nel Side di Wider le consonanti risultano più diffuse. In quello di Stereo Touch si riconosce chiaramente la scansione delle parole. Non si distingue un secondo parlato nella somma.
- **Chitarra, 0–2,85 s.** I pizzichi restano separati. Ascoltando il Side di Stereo Touch rimane netto il profilo dei colpi sulle corde. Il maggiore sbilanciamento misurato su questa traccia suggerisce di controllare le singole note oltre alla media.
- **Pad, 2,8–5,67 s.** L'accordo resta continuo nelle due elaborazioni. Il confronto non consente di giudicare una traiettoria controllata nel tempo. Per Parallax serve un test dedicato con movimento acceso e spento.

Per completare il confronto conservare la stessa sorgente dry, le impostazioni, la versione dell'host e un WAV stereo per ciascuna configurazione di WIDE, bx_stereomaker e Ozone Imager. Misurare prima di qualsiasi normalizzazione. All'ascolto confrontare livelli equivalenti e verificare sia la media mono sia il Side isolato.
