# Parallax · Studi DSP per l'uso in diretta

Come dare spazio a un microfono senza ritardare la voce o indebolirla in mono? La soluzione da provare per prima conserva il microfono come Mid e genera soltanto la componente laterale. Il [laboratorio](laboratorio.md) verifica la ricostruzione del Mid sui tre file della [specifica](../docs/prodotto.md). L'ascolto dal vivo e la misura della CPU richiedono il prototipo.

## Guide per categoria

| Studio | Domanda pratica |
| --- | --- |
| [01 · Effetto Haas](01-haas.md) | Dove compaiono le cancellazioni con 10 ms di ritardo? |
| [02 · All-pass](02-all-pass.md) | Perché due canali a risposta piatta possono perdere livello in mono? |
| [03 · Comb complementari](03-comb.md) | Quando due colorazioni opposte si annullano nel downmix? |
| [04 · Mid/Side](04-mid-side.md) | Come regolare larghezza e mix preservando il microfono? |
| [05 · Stereo parametrico](05-stereo-parametrico.md) | Come distinguere l'apertura dallo spostamento a destra e sinistra? |
| [06 · Transienti e parte tonale](06-transienti.md) | Come proteggere il pizzico senza aspettare campioni futuri? |
| [07 · Multibanda](07-multibanda.md) | Quale attenuazione serve per stabilizzare il basso? |
| [08 · Correlazione](08-correlazione.md) | Quando una singola misura L/R può trarre in inganno? |
| [09 · Confronto tra plugin](09-benchmark.md) | Cosa offrono i cinque riferimenti e quali risultati si possono verificare? |
| [10 · Carattere sonoro](10-carattere-sonoro.md) | Cosa ascoltare su voce, chitarra e pad prima di scegliere una variante? |
| [Laboratorio riproducibile](laboratorio.md) | Come ripetere i calcoli sui WAV con Python e NumPy? |

## Come interpretare le prove

Le formule e i risultati numerici sono distinti dalle impostazioni proposte per il futuro motore. I tre WAV della [moodboard](../docs/moodboard.html) indicano il risultato desiderato. Gli unici prodotti terzi di cui sono state ascoltate e misurate le uscite sono Wider 2 e Stereo Touch. Per WIDE, bx_stereomaker e Ozone Imager il confronto è documentale. Gli [esempi audio](../README.md#esempi-audio-e-preset) permettono di confrontare le versioni di Parallax.

Convenzioni comuni a tutte le schede — `x` è il microfono mono, `Fs` la frequenza di campionamento, `M = (L+R)/2` il centro e `S = (L−R)/2` la componente laterale. Salvo indicazioni diverse, i rapporti di livello in dB sono calcolati con `20 log10(RMS(a)/RMS(b))`.
