# Correlazione e controllo adattivo

**Decisione.** Usare la correlazione per governare la larghezza e affiancarle una misura diretta dell'errore mono, del bilanciamento e del livello laterale nei bassi. Nessun singolo numero copre i quattro fenomeni.

## Cosa calcolare

| Misura | Interpretazione | Impiego |
| --- | --- | --- |
| Pearson a ritardo zero | Covarianza divisa per il prodotto delle deviazioni standard. Conserva il segno e rimuove la media. | Confronto delle clip e controllo rapido su finestre brevi. |
| Prodotto scalare normalizzato | `ΣLR / √(ΣL² ΣR²)`. Coincide con Pearson se le due medie sono nulle. | Economico in diretta. La componente continua influenza il risultato. |
| Correlazione incrociata a più ritardi | Cerca la posizione di un massimo su copie traslate. | Utile per diagnosticare un ritardo. Un picco alto a ritardo diverso da zero non garantisce una buona media L/R. |
| Coerenza spettrale al quadrato | `|Pxy|²/(Pxx Pyy)`, da spettri mediati su più segmenti. | Localizza legami tra canali per banda, ma non distingue da sola segnali in fase e in opposizione. |

Riferimenti per [Pearson](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.mstats.pearsonr.html) e per la [coerenza stimata con Welch](https://docs.scipy.org/doc/scipy/reference/generated/scipy.signal.coherence.html). Per un singolo spettro senza media il rapporto di coerenza tende banalmente a 1 dove c'è energia in entrambi i canali.

## Una relazione utile per il controllo

Con `L = M + S`, `R = M − S`, segnali centrati e varianze `PM, PS`, la covarianza L/R vale `PM − PS`. Se M e S sono anche incorrelati, allora

```text
rho = (PM − PS) / (PM + PS)
PS / PM = (1 − rho) / (1 + rho)
```

Per esempio `rho = 0,6` corrisponde in queste condizioni a `S/M = −6,02 dB`. Con movimento o pan la covarianza M/S può essere diversa da zero e il rapporto non si ricava più dalla sola correlazione. Nel [laboratorio](laboratorio.md) un tono spostato di mezzo periodo ha correlazione −1 e scompare in mono. Nei [test di Wider](09-benchmark.md) è possibile avere correlazione prossima a zero e Mid intatto.

## Cosa nasconde una media lunga

Sui tre WAV stereo della moodboard sono stati calcolati i percentili di Pearson su finestre consecutive di 50 ms, 2.400 campioni a 48 kHz. Escluse le finestre con un canale a −60 dBFS RMS o meno, oppure con varianza quasi nulla.

| Riferimento | Traccia intera | 5° percentile | Mediana | 95° percentile |
| --- | ---: | ---: | ---: | ---: |
| Voce | 0,920 | 0,870 | 0,990 | 1,000 |
| Chitarra | 0,828 | 0,546 | 0,697 | 0,928 |
| Pad | 0,531 | 0,475 | 0,654 | 0,757 |

La correlazione dell'intera traccia dà più peso alle porzioni energetiche. I percentili danno un voto a ciascuna finestra valida. Questi valori descrivono tre esempi e non fissano una soglia di sicurezza universale.

## Proposta per la diretta

1. Aggiornare le somme di L, R, L², R² e LR in precisione doppia. Una finestra mobile richiede una coppia di campioni storici per posizione e lavoro costante a ogni campione. A 48 kHz e 50 ms bastano 19.200 byte per la storia float32. In alternativa usare medie esponenziali con stato costante e ricalibrare le soglie.
2. Calcolare il rapporto a intervalli costanti in campioni, indipendenti dalla dimensione dei blocchi. Con silenzio, DC o un canale privo di energia segnalare misura non valida. Evitare divisioni per zero e impedire che il silenzio provochi un aumento di larghezza.
3. Per la prima prova simulare una riduzione quando `rho < 0,10` persiste per 50 ms e consentire il recupero sopra 0,25. Smussare il guadagno del solo Side con riduzione più rapida del recupero. Queste soglie di progetto vanno tarate ascoltando un pad modulato e pause nel parlato.
4. Misurare all'uscita e applicare la correzione ai campioni successivi. La reazione ha inerzia, il Mid resta immediato. Un picco breve richiede una protezione distinta. Verificare che il guadagno non oscilli quando la correlazione attraversa la soglia.

Per individuare cancellazioni misurare anche `RMS(M−x)/RMS(x)` con percorsi allineati e guadagno unitario. Per la diagnosi in banda riutilizzare i dati già presenti nei crossover. Una ricerca esaustiva su ritardi e frequenze sarebbe più costosa del controllo proposto.
