# Parallax 1.1.0 · Editor e preset

## Ascolto e confronti

Il selettore dei preset apre una lista interna all'editor. Un secondo clic su **Personalizzato**, sul nome del preset o sulla freccia chiude la lista lasciando intatte le regolazioni e la cronologia. Un clic su una riga applica subito i parametri. Puoi usare le frecce e Invio per scegliere o Esc per chiudere. Il motore mantiene le rampe di transizione per evitare click. Il test `editor_presets` misura 128 selezioni dalla chiamata della riga all'aggiornamento dei parametri, esclusi il mouse fisico e il ridisegno.

Il menu in alto contiene Init e i sette [preset di fabbrica](../Presets/Factory.xml). Con Init si torna ai valori iniziali. Quando i controlli differiscono da quelli di fabbrica il menu indica Personalizzato. Apri e Salva gestiscono un file XML v4 con tutti i 41 parametri, compresi i [controlli spaziali](spaziale.md). I preset v1, v2 e v3 inizializzano i nuovi parametri [Live / I/O](live.md) ai valori di fabbrica. I preset v1 e v2 si aprono in Stereo. I preset v1 recuperano anche [Full Auto Pan](microfono.md) spento. I valori vengono controllati prima di applicare il file. I messaggi di stato appaiono sotto Acquisisci riferimento.

All'apertura dell'editor le memorie A e B partono dalla regolazione corrente. Selezionare A, scegliere un preset e passare a B per ritrovare il punto di partenza. **A > B** copia A sopra B e azzera la cronologia della destinazione. Il verso dipende dalla memoria selezionata. Annulla e Ripeti conservano fino a 100 operazioni per ciascuna memoria. Un cambio di preset o un tratto disegnato sono una sola operazione. Si possono usare anche Ctrl+Z, Ctrl+Y e Ctrl+Maiusc+Z. La DAW salva i parametri attivi. Le memorie di confronto e le cronologie durano fino alla chiusura dell'editor.

Per gestire i controlli usare Tab, Maiusc+Tab, i tasti freccia e la barra spaziatrice. Lasciare il puntatore sul controllo per leggere il suggerimento. Nel riquadro Draw, sinistra e destra scelgono il punto, su e giù lo regolano di un punto percentuale. Maiusc aumenta il passo a dieci. La modifica attiva la forma Draw. Per sentirla alzare Motion e Depth.

## Misure e finestra

L'editor vettoriale usa un rapporto fisso di 13:9, da 832 × 576 a 1664 × 1152 unità logiche. La dimensione iniziale è 1040 × 720. Il ridimensionamento del contenitore VST2 dipende dal supporto dell'host alla richiesta di variazione della finestra.

- **Goniometro** — il centro è l'asse verticale. L'ampiezza è normalizzata sul picco della finestra. Si osserva lo stereo prima di Mono Check e del bypass, come nella misura della correlazione.
- **Spettro di uscita** — FFT di 2048 campioni con finestra Hann, media delle potenze dei canali consegnati all'host, scala logaritmica 20 Hz–20 kHz entro Nyquist. Scala verticale da 0 a −80 dBFS. La risoluzione a 48 kHz è di circa 23,4 Hz.
- **Riduzione larghezza** — percentuale di intervento combinato di Mono Safe e della protezione dei picchi sul Side aggiunto. La regolazione Auto e il riferimento agiscono prima di queste protezioni. Il limiter mostra invece la riduzione di guadagno comune in dB. Le letture mantengono brevemente il massimo per renderlo visibile.
- **In tempo reale** — l'editor consuma a 30 Hz una coda preallocata da 16.384 coppie di campioni stereo. Se la coda è piena il produttore scarta i campioni grafici in eccesso. La FFT del display è calcolata dall'editor. Chiudendo la finestra si ferma la raccolta grafica. I parametri audio e l'analisi continuano a funzionare.

## Scegliere il preset

All'apertura del VST3 l'host può attivare il processore e indicare il programma di fabbrica prima di inviare lo stato completo della sessione. Fino al primo blocco la selezione iniziale viene confermata sul thread dell'interfaccia alla fine del ciclo di messaggi, oppure alla preparazione dell'audio, all'apertura dell'editor o al salvataggio. Uno stato valido ricevuto nel frattempo ha precedenza. Se arriva un blocco audio mentre la selezione è in sospeso, il motore legge i valori di fabbrica già in memoria. I cambi di programma durante l'uso sono immediati e i controlli mantengono le rispettive rampe.

| Preset | Width | Bass Mono | Cosa ascoltare |
| --- | ---: | ---: | --- |
| Vocal Close | 60% | 165 Hz | Voce vicina, profilo Soft e movimento spento. |
| Vocal Wide | 134% | 145 Hz | Maggiore apertura sulle parti sostenute della voce. |
| Acoustic Guitar | 112% | 115 Hz | Attacco protetto al 93% e movimento leggero sulle alte. |
| Synth Pad | 145% | 135 Hz | Movimento al 48% su una battuta in 4/4. Senza tempo usa 0,16 Hz. |
| Drum Room | 118% | 175 Hz | Profilo Diffuse, attacchi protetti al 98% e Auto attivo. |
| Broadcast Safe | 52% | 185 Hz | Apertura contenuta con Auto, profilo Soft e guadagno a −1 dB. |
| Extreme FX | 184% | 140 Hz | Curva Draw, movimento sincronizzato a 1/4 e guadagno a −3 dB. |

Tutti i preset iniziano con Mono Safe attivo. Reference Match rimane spento fino alla scelta di un riferimento. Per confrontare il livello percepito considerare la variazione di Output Gain nei due preset che lo attenuano. Il nome Broadcast Safe indica una regolazione prudente. I limiti sui picchi intercampione e sulla normalizzazione del loudness rimangono quelli del [motore](motore-adattivo.md).

## Auto e Reference Match

**Auto** attenua gradualmente la nuova componente laterale in funzione del rapporto fra Side e potenza totale in ingresso e della classificazione spettrale. Sugli attacchi il coefficiente di partenza è 0,62, sul suono a spettro largo 0,88 e sui suoni tonali 1. Le costanti di raccordo sono 45 e 250 ms. Width resta regolabile.

Per **Reference Match**, inviare uno stereo di riferimento all'ingresso del plugin, lasciarlo stabilizzare per circa un secondo e premere Acquisisci riferimento. In Stereo si misura anche Reference Tilt quando entrambe le bande hanno Mid e Side sufficienti. Si salva il rapporto delle potenze Side/Mid in dB, limitato a −42…0 dB. Tornare quindi alla sorgente da elaborare. Silenzio, solo Mid e solo Side non forniscono una misura valida. Con un ingresso microfonico mono si può impostare direttamente Reference S/M e accendere Reference Match. Nessun campione del riferimento viene salvato.

La media esponenziale ha costante di 200 ms. Ogni 64 campioni l'assistente stima la potenza laterale da aggiungere, sottraendo dal bersaglio la potenza Side già presente. Il fattore di correzione varia gradualmente fino a 1,6 volte, con limite di Width effettiva al 200%. Il bersaglio è indicativo. La stima assume componenti laterali incoerenti e precede Mix, Auto, Mono Safe e limiter. Questi controlli possono ridurre il risultato. Il processo conserva lo stereo originale, non corregge il timbro e lascia Width a zero quando è impostata a zero.
