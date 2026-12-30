# Decorrelazione con filtri all-pass

**Decisione per il prototipo.** Provare due cascate indipendenti sul ramo wet. Sottrarre le due uscite per generare il Side e mantenere il microfono come Mid. Questa scelta consente di confrontare le cascate senza affidare loro il centro della voce.

## Una sezione di Schroeder

Per un ritardo intero `D ≥ 1` e un coefficiente reale costante `|g| < 1` si può usare

```text
A(z) = (g + z⁻ᴰ) / (1 + g z⁻ᴰ)
y[n] = g x[n] + x[n−D] − g y[n−D]
```

Sul cerchio unitario numeratore e denominatore hanno lo stesso modulo. Cambiano fase e ritardo di gruppo. Una cascata conserva la risposta in ampiezza a regime, ma può distribuire un attacco nel tempo. Un tono singolo resta un tono con fase diversa. La decorrelazione misurata dipende dallo spettro della sorgente. Vedi [Julius O. Smith, Allpass Filters](https://www.dsprelated.com/freebooks/pasp/Allpass_Filters.html) e [Signal Decorrelation using Perceptually Informed Allpass Filters](https://dafx16.vut.cz/dafxpapers/32-DAFx-16_paper_30-PN.pdf).

## Due impieghi a confronto

Siano `a = A(x)` e `b = B(x)`. Mandando direttamente `a` e `b` a L e R, il modulo della somma normalizzata a ogni frequenza vale `|cos((φA−φB)/2)|`. Una differenza di 180° annulla quella frequenza. Nel secondo esperimento si pone `S = 0,4 (a−b)/2`, poi si decodifica con `M = x`.

| Sorgente | Variazione RMS mono con L = a, R = b | Variazione con M = x | S/M con M = x |
| --- | ---: | ---: | ---: |
| Voce | −2,12 dB | 0,00 dB | −12,09 dB |
| Chitarra | −0,79 dB | 0,00 dB | −15,77 dB |
| Pad | −2,49 dB | 0,00 dB | −11,56 dB |

[Parametri e calcolo](laboratorio.md). Le due configurazioni hanno larghezze diverse. La prova verifica il comportamento in mono. La chitarra e il pad del secondo esperimento hanno meno energia laterale dei rispettivi riferimenti. Occorre tarare il livello per sorgente prima di trarre conclusioni percettive.

## In diretta

Si può memorizzare un solo stato circolare per sezione. Letto `v = stato[n−D]`, si calcolano `y = g x + v` e il nuovo stato `x − g y`. Per sei sezioni sono 12 moltiplicazioni e 12 somme o sottrazioni per campione, esclusi indici e matrice. I sei ritardi della prova sommano 486 campioni, pari a 1.944 byte in float32. Il laboratorio usa la ricorrenza esplicita per chiarezza.

Il Mid esce subito. Le code del Side richiedono stato persistente tra blocchi. Per altre frequenze di campionamento ricalcolare i ritardi in campioni a durata costante. Durante un cambio di `Character` evitare il salto tra stati scollegati, provare una dissolvenza breve tra due rami già predisposti. Testare gli [attacchi](06-transienti.md) e il margine di picco.
