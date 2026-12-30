# Effetto Haas e somma mono

**Decisione per Parallax.** Usare il ritardo su un solo canale come termine di confronto. Sul microfono in diretta può spostare la voce verso il lato che arriva per primo e svuotare alcune note quando l'ascolto torna mono.

## Cosa sente l'ascoltatore

Se un suono è seguito da una copia sufficientemente vicina nel tempo, le due componenti possono fondersi percettivamente e la prima può dominare la localizzazione. La fusione e il peso della prima sorgente sono fenomeni distinti. La soglia dipende anche da segnale, ambiente, livello relativo e successione degli stimoli. I 10 ms della prova sono una scelta sperimentale, senza valore di soglia universale. Vedi la rassegna [The Precedence Effect in Sound Localization](https://pmc.ncbi.nlm.nih.gov/articles/PMC4310855/).

## Perché il mono cambia

Per `L[n] = x[n]`, `R[n] = x[n−D]` e ritardo `T = D / Fs`, la risposta della media è

```text
Hmono(f) = (1 + exp(−j 2π f T)) / 2
|Hmono(f)| = |cos(π f T)|
```

A 48 kHz, 480 campioni equivalgono a 10 ms. I primi zeri sono a 50, 150 e 250 Hz, mentre a 100 e 200 Hz il livello torna pieno. Una voce che cambia nota attraversa picchi e buchi anche con il controllo del ritardo fermo. Ridurre il livello della copia attenua i buchi, ma accentua lo sbilanciamento tra i lati.

Nel [laboratorio](laboratorio.md) il livello RMS di `(L+R)/2` cala di 2,92 dB sulla voce, 4,48 dB sulla chitarra e 1,54 dB sul pad. Tutti e tre superano la tolleranza di ±0,5 dB. Una singola frequenza può sparire anche quando l'RMS complessivo cambia poco.

## In diretta

Un buffer circolare preallocato da 480 float occupa 1.920 byte. La lettura e la scrittura hanno costo costante per campione. Il primo canale resta immediato, il secondo è in ritardo di 10 ms. Questa differenza è udibile anche se l'host non compensa alcun blocco. Variare il ritardo in corsa introduce anche cambi di intonazione. Per il movimento provare prima una variazione continua del guadagno laterale e confrontare i [comb complementari](03-comb.md).
