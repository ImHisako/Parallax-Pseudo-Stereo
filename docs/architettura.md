# Parallax · Architettura del segnale

**Fase 2 · Progetto della versione 1.0**

Il segnale del microfono arriva direttamente al centro. Un ramo parallelo genera lo spazio ai lati e lo riduce sugli attacchi. Il movimento cambia il bilanciamento delle componenti sostenute. L'obiettivo è consegnare ogni blocco senza attendere campioni futuri, anche con editor chiuso e senza tempo musicale dell'host.

[Specifica di prodotto](prodotto.md) · [Studi DSP](../Study/README.md) · [Verifiche di progetto](verifica-architettura.md)

![Schema del percorso audio, dei segnali di controllo e dei punti di misura P0–P6](schema-segnale.svg)

[Apri lo schema a piena risoluzione](schema-segnale.svg) · [Verifica dell'ordine e calcoli riproducibili](verifica-architettura.md)

## 1. Ingresso e percorso diretto

Il formato principale è **un ingresso mono e due uscite stereo**. Il formato 2→2 serve per il doppio mono, frequente quando l'host consegna lo stesso microfono su entrambi i canali. Non si tenta di riconoscere automaticamente il tipo di sorgente. Nessun cambio di modalità al variare della correlazione.

| Bus | Ingresso per analisi ed effetto `x` | Coppia diretta `B` |
| --- | --- | --- |
| 1→2 | `x = in` | `B = (x, x)` |
| 2→2 | `x = (inL + inR)/2` | `B = (inL, inR)` |

Con 2→2, se i canali differiscono, si conserva lo stereo originale e si genera spazio soltanto dal loro centro. Un ingresso in opposizione perfetta ha centro nullo e, a stato scarico, non genera altro spazio. `Width`, `Bass Mono` e `Mono Safe` agiscono solo sull'aggiunta. Non si promette di correggere un mix stereo esistente. Per un microfono collegato solo a sinistra usare il bus mono o duplicarlo a monte. Gli altri layout restano fuori dalla 1.0.

**Dry.** Leggere tutti i canali del campione prima di scrivere l'uscita, anche se i buffer coincidono. Conservare B senza filtri, ricampionamento o attese. B alimenta il mixer e il bypass. L'analisi riceve una copia di x.

**Wet.** Elaborare x per ottenere un unico segnale laterale firmato `s`. La coppia wet è `(B_L + s, B_R − s)`. Le uscite delle due cascate all-pass entrano nella differenza che genera s. Mandarle direttamente a L e R aveva causato perdite in mono fino a 2,49 dB nello [studio all-pass](../Study/02-all-pass.md).

**Invariante.** Prima del guadagno finale la media L/R deve restituire x, anche con automazione. Con un ingresso mono o doppio mono, `Width = 0` oppure `Mix = 0` devono dare due copie identiche. Con uno stereo diverso sui due lati devono restituire B.

## 2. Analisi e separazione

Il tempo è contato in campioni dall'inizio del flusso. I valori numerici seguenti sono impostazioni di partenza da tarare. Le [misure della fase 1](../Study/laboratorio.md) riguardano simulazioni offline.

| Stadio | Ingresso e uscita | Quando agisce |
| --- | --- | --- |
| Analisi FFT | x alimenta un anello di 512 campioni. Finestra di Hann sugli ultimi 512, passo 128, sovrapposizione 75%. Per banda si sommano gli aumenti positivi di modulo rispetto al frame precedente. | La prima stima del flusso richiede due frame completi. A 48 kHz è disponibile dopo 640 campioni, circa 13,33 ms. L'audio procede dal campione 0. |
| Divisione in bande | Un crossover Linkwitz-Riley di quarto ordine a 1,8 kHz produce due segnali `x_b` per il ramo laterale. La divisione serve a differenziare il corpo del suono e la parte alta. | Aggiornamento per campione. Il Mid non passa nel crossover, così il dry evita la rotazione di fase della somma dei rami. |
| Rilevatore | Per banda, due inviluppi di `abs(x_b)` con costanti di tempo di 1 e 25 ms misurano la salita. Combinarli con l'ultimo flusso spettrale valido della stessa banda. | Gli inviluppi sono disponibili subito. La FFT può rinforzare la stima solo dai campioni successivi al completamento del frame. |
| Separatore | Una maschera continua suddivide ciascuna banda in attacco e residuo sostenuto. Solo la parte ammessa da `Transient Preserve` alimenta la sintesi laterale. | Operazione causale per campione, senza risintesi FFT. La voce diretta conserva sempre l'attacco. |

Per il primo confronto usare queste relazioni. `sat` limita tra 0 e 1, `ε` protegge il denominatore e `P` è il valore normalizzato di `Transient Preserve`.

```text
e_b     = sat((veloce_b − lento_b) / (veloce_b + ε))
f_b     = sat(flusso_positivo_b / (somma_moduli_attuali_b + ε))
a_b     = inviluppo_di_protezione(max(e_b, f_b))
T_b     = a_b x_b
H_b     = x_b − T_b
u_b     = H_b + (1 − P) T_b
```

Al primo frame o con analisi disattivata usare `f_b = 0`. Sotto la soglia di attività evitare i rapporti instabili e lasciare decadere la protezione. Applicare subito gli aumenti di `a_b` e smussare il ritorno, inizialmente con 30 ms. A P nullo si recupera tutta la banda. A P unitario si invia solo H. H è una stima della parte sostenuta, che può includere rumore. Questa [separazione](../Study/06-transienti.md) precede le cascate per evitare che un nuovo pizzico tronchi la coda già generata dal precedente.

## 3. Generazione dello spazio

1. **Decorrelatore per banda.** Inviare ogni `u_b` a due cascate A e B indipendenti, inizialmente di tre all-pass ciascuna. Calcolare `D_b = k_b (A_b(u_b) − B_b(u_b))/2`. Usare come base i [ritardi e coefficienti del laboratorio](../Study/laboratorio.md), con `k_b = 0,4` prima della taratura. I due rami di frequenza hanno stati separati e guadagni regolabili internamente. Convertire le durate da 48 kHz al rate effettivo, mantenendo ciascun ritardo di almeno un campione. `Character` seleziona il profilo dei filtri. Predisporre una breve dissolvenza tra stati durante il cambio.
2. **Movimento.** Per ciascuna banda sommare `p_b u_b` al Side decorrelato. `p_b` è bipolare e deriva da `Motion × Depth × LFO_b` con valori normalizzati. Partire dal movimento sulla sola banda alta, lasciando `p_b = 0` su quella bassa. Con `Motion = 0` rimane il solo D. Un LFO che moltiplica solo D modifica soprattutto la larghezza. La componente coerente con la sorgente permette di [spostare il bilanciamento](../Study/05-stereo-parametrico.md). Controllare il verso con un segnale a banda larga, perché la fase dei filtri può influire sulla posizione percepita.
3. **Bass Mono.** Sommare le bande e filtrare la sola aggiunta dopo la modulazione. Partire da un passa-alto Butterworth di ordine 6, tre biquad, taglio iniziale 120 Hz. A 60 Hz il calcolo teorico dà −36,13 dB contro −24,61 dB del LR4 allo stesso taglio. La [specifica sui bassi](../Study/07-multibanda.md) riguarda il rapporto S/M in uscita, che dipende anche da larghezza e movimento. Verificarlo dopo il mix. Il filtro conserva stato anche quando il mix si chiude.
4. **Larghezza.** Moltiplicare il Side filtrato per `w = Width/100` e per il fattore adattivo `c` descritto sotto. L'intervallo di w è da 0 a 2. Il guadagno comune dopo il filtro permette di azzerare subito il contributo laterale alla fine di una rampa, senza code residue nel dry.

```text
S0 = passa_alto_Bass_Mono(Σ_b (D_b + p_b u_b))
s  = w c S0
```

## 4. Mixer, controllo di larghezza e uscita

### Mixer dry/wet

Con `m = Mix/100` tra 0 e 1 si può calcolare direttamente il risultato [Mid/Side](../Study/04-mid-side.md) del mix lineare. La copia diretta compare una sola volta. Usare lo stesso valore laterale per entrambe le uscite.

```text
d          = m s
Lmix, Rmix = B_L + d, B_R − d
G          = 10^(Output Gain in dB / 20)
```

Smussare i valori continui prima del loro uso. Tenere separati `Mix = 0`, che lascia attivi guadagno e protezione, e il bypass completo, che restituisce B.

Conservare B e d fino al controllo dei picchi. La coppia Lmix/Rmix serve alla misura P3. I due contributi separati permettono di ridurre il solo Side generato anche se B contiene già una differenza fra L e R.

### Sicurezza di picco dopo Output Gain

Stimare il picco del campione corrente dopo il guadagno. Cercare prima di ridurre il contributo laterale aggiunto e poi, se serve, attenuare i due canali insieme. Per un tetto iniziale `C = 1` in ampiezza digitale usare questo limite conservativo.

```text
B'          = G B
d'          = G d
margine     = max(0, C − max(|B'_L|, |B'_R|))
h           = 1 se d' = 0, altrimenti min(1, margine / |d'|)
v           = (B'_L + h d', B'_R − h d')
picco       = max(|v_L|, |v_R|)
g_richiesto = 1 se picco ≤ C, altrimenti C / picco
g[n]        = min(g_richiesto, 1 − (1 − g[n−1]) exp(−1/(Fs τ)))
Y           = g[n] v
```

Il limite `h` agisce sulla sola aggiunta. Per evitare recuperi bruschi si può applicare anche a h la stessa regola di rilascio, sempre sotto il limite calcolato. Il limiter usa un solo guadagno g per L e R, con stato iniziale 1, attacco sul campione corrente e rilascio iniziale `τ = 50 ms`. Il valore minimo evita di superare il tetto anche durante il recupero. Questa è una protezione dei picchi campionati senza look-ahead. Non garantisce un tetto sui picchi intercampione. L'intervento rapido può introdurre distorsione e va ascoltato sui transienti.

### Mono Safe e correlazione

Misurare la coppia Y **prima dell'ascolto mono e del bypass**. La [correlazione](../Study/08-correlazione.md) usa gli ultimi 50 ms, con somme mobili in doppia precisione e nuova valutazione ogni 5 ms, indipendentemente dal blocco host. Il risultato calcolato fino al campione n modifica il bersaglio di c da n+1. Nessuna dipendenza circolare sul campione corrente.

- Attendere una finestra intera. Con un canale sotto −60 dBFS RMS o varianza trascurabile segnalare misura non valida, azzerare il contatore di persistenza e congelare il bersaglio. Non generare valori infiniti o una lettura artificiale di +1.
- Con `Mono Safe` attivo partire da `c = 1`. Come prima taratura, se ρ resta sotto 0,10 per 50 ms ridurre il bersaglio del 10% e riavviare il conteggio. Sopra 0,25 per 50 ms aumentarlo di 0,02 fino a 1. Nell'intervallo centrale mantenerlo costante e azzerare entrambi i conteggi. Smussare le transizioni, inizialmente con 10 ms in riduzione e 150 ms in recupero.
- Con `Mono Safe` spento riportare c gradualmente a 1. La matrice con Side opposto e il limiter rimangono attivi. Sospendere l'adattamento durante bypass o con aggiunta disattivata. Il controllo non deve tentare di correggere un'eventuale opposizione già presente nello stereo in ingresso.

### Monitoraggio e bypass

L'ascolto mono duplica `(Y_L + Y_R)/2` sulle due uscite. Usare una breve rampa di commutazione. Il bypass interno dissolve fra l'uscita di monitoraggio e B, con priorità al percorso originale. A bypass completo si conserva il livello dell'ingresso anche se supera il tetto del ramo elaborato. Mantenere gli stati aggiornati durante le transizioni per evitare il ritorno di code obsolete. Il comportamento di un bypass esterno che sospende il processore dipende dall'host.

## 5. Punti di misura

| Punto | Posizione esatta | Dato e destinazione |
| --- | --- | --- |
| P0 | Ingresso, prima di sovrascrivere i buffer | Picco e RMS della coppia B, riferimento x per spettro e verifiche del Mid. |
| P1 | Dopo il rilevatore, prima della separazione | Flusso FFT, inviluppi e maschera per banda. Diagnostica degli attacchi. |
| P2 | Uscita di `Bass Mono`, prima di w e c | Livello del Side filtrato e contributo sotto la frequenza di taglio. |
| P3 | Dopo `Mix`, prima di `Output Gain` | L/R, S/M e residuo `(Lmix+Rmix)/2 − x`. Qui si verifica la matrice senza l'effetto del limiter. |
| P4 | Dopo il guadagno e dentro la protezione di picco | Picco richiesto, riduzione di larghezza `c × h` e riduzione del limiter g, mostrate separatamente. |
| P5 | Y, dopo il limiter e prima di mono check e bypass | Correlazione L/R di controllo, goniometro, bilanciamento e S/M a 60 Hz. Il mono check lascia visibile la scena stereo elaborata. |
| P6 | Coppia L/R effettivamente consegnata all'host | Picchi L/R, RMS e spettro di uscita, inclusi monitoraggio mono e bypass. |

Sul thread audio aggiornare solo gli stati necessari e accumulare i dati dei misuratori. Pubblicare copie a capacità fissa senza attese, scartando le letture grafiche in eccesso. La GUI può aggiornarsi a 30 Hz e calcolare lo spettro di uscita su una copia di P6. La FFT di P0 serve al DSP anche a editor chiuso. L'indicatore di riduzione di larghezza esclude le scelte manuali di `Width` e `Mix`.

## 6. Vincoli per il prototipo

- Preparare in anticipo gli anelli, il piano FFT, le finestre, le linee di ritardo, i filtri e la memoria dei misuratori. Cambiare frequenza di campionamento ricalcolando le durate e reinizializzando gli stati. Non azzerarli al passaggio da un blocco al successivo.
- In `processBlock` gestire anche blocchi vuoti e dimensioni variabili. I contatori di hop, le finestre di correlazione e la fase del movimento seguono il numero di campioni elaborati. Nessuna allocazione, lock, operazione su file o chiamata alla GUI.
- Usare `Rate` libero quando il tempo dell'host manca o non è valido. Al cambio di tempo conservare la fase. Per la sincronizzazione, una durata di q quarti dà `Hz = BPM/(60 q)`.
- Verificare in Release anche i blocchi in cui coincidono FFT e aggiornamento della correlazione. La [specifica](prodotto.md) fissa 53,3 µs al 99° percentile con 128 campioni a 48 kHz sul sistema di riferimento. Il limite è ancora da misurare.
- La fase 5 può partire da una sola banda, `u = x`, due cascate, movimento nullo, `c = 1`, mix e guadagno. Nelle fasi 6–8 inserire analisi, separazione, bande, movimento e protezioni negli stessi punti. Le prove di ascolto sul motore restano distinte da questa verifica di progetto.
