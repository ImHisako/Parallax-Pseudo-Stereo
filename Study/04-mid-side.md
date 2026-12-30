# Mid/Side e protezione mono

**Convenzione di Parallax.** La somma mono è una media. Con due copie identiche a livello unitario si deve riottenere il segnale di partenza. Altri strumenti possono distribuire diversamente i fattori di guadagno. La relazione somma/differenza è spiegata nella [guida M/S di iZotope](https://izotope.com/community/blog/what-is-midside-processing).

```text
Codifica    M = (L+R)/2      S = (L−R)/2
Decodifica  L = M+S          R = M−S
```

Su un doppio mono il Side è nullo. Moltiplicarlo per qualunque `Width` continua a dare zero. L'upmix richiede la generazione di un nuovo segnale laterale.

## Applicazione a Width e Mix

Per il microfono usare `M = x` e generare `S0` con due [all-pass](02-all-pass.md) o un [ritardo](03-comb.md). Chiamando `w = Width / 100` e `m` la frazione wet in [0,1], un mix lineare tra dry doppio mono e wet con lo stesso centro si riduce a

```text
S = m w S0
L = x + S
R = x − S
```

Anche quando m e w cambiano a ogni campione, la media è x se si usa lo stesso S nei due rami. A mix nullo o larghezza nulla L e R coincidono. A 200% si raddoppia il Side rispetto a 100%, con possibili picchi più alti. Una dissolvenza a potenza costante convenzionale farebbe salire il livello del centro di circa 3 dB a metà corsa, dato che i due Mid coincidono.

## In diretta e verifica

Con il guadagno combinato già pronto bastano un prodotto, una somma e una sottrazione per campione, senza stato aggiuntivo o attesa. Smussare i controlli, applicare `Output Gain` in comune e controllare il picco di entrambi i lati. Un limiter collegato conserva la proporzione tra i canali, ma il suo guadagno modifica anche M. Con due limiter indipendenti parte del Side può passare nel Mid.

Nel [laboratorio](laboratorio.md) si sottrae l'ingresso dalla media in ogni campione. Il residuo massimo sulle tre coppie WAV di riferimento è zero. Per il prototipo confrontare a guadagno unitario, limiter inattivo, senza riallineare eventuali ritardi prima della misura di latenza. Ripetere con automazione e in bypass. Ascoltare anche i canali singoli.
