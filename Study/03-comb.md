# Filtri comb complementari

**Idea.** Distribuire tra L e R le colorazioni opposte della stessa copia ritardata. La somma mantiene il centro anche se un ascoltatore sente entrambi i canali molto diversi tra loro.

## Due risposte in opposizione

Con `d[n] = x[n−D]` e guadagno reale `g`, scegliere `L = x + g d` e `R = x − g d`. Si ottengono due pettini con modulo al quadrato

```text
|HL|² = 1 + g² + 2g cos(2π f D/Fs)
|HR|² = 1 + g² − 2g cos(2π f D/Fs)
```

La media dei segnali è `x` e la somma delle potenze è costante rispetto alla frequenza, con fattore `2(1+g²)`. Sono due proprietà diverse. A g = 0,4 ogni lato oscilla tra 0,6 e 1,4, ovvero tra −4,44 e +2,92 dB. Un suono stretto in frequenza può quindi cambiare posizione con l'altezza della nota. A g = 1 un singolo lato può presentare zeri completi. Si veda [Downmix-compatible Conversion from Mono to Stereo in Time- and Frequency-Domain, DAFx 2015](https://dafx.de/paper-archive/2015/DAFx-15_submission_10.pdf).

## Esperimento e limiti

Usando gli stessi 480 campioni di ritardo dello [studio Haas](01-haas.md), con g = 0,4, il [laboratorio](laboratorio.md) misura 0,00 dB di variazione mono sui tre ingressi. I rapporti laterale/centrale risultano circa −7,96 dB. La correlazione va da 0,724 a 0,754. Questi valori non escludono una colorazione in cuffia.

A 60 Hz un ritardo puro non riduce il livello del Side a regime. Serve un [passa-alto sul Side](07-multibanda.md) per rispettare il vincolo sui bassi. In un confronto a volume equivalente regolare il livello di ascolto dopo la misura del mono.

## In diretta

Una linea da 480 float, una moltiplicazione e due operazioni di somma per campione sono sufficienti. Il percorso centrale è immediato. Il primo contributo laterale arriva dopo 10 ms. Nel caso di un impulso si sente una seconda componente di segno opposto tra i canali. Ridurre il contributo sugli attacchi, quindi confrontarlo con la cascata [all-pass](02-all-pass.md).
