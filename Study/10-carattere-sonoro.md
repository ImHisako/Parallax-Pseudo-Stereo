# Carattere sonoro di Parallax

> La parola e il pizzico arrivano dal centro. Lo spazio si apre sulle vocali e sulla coda delle corde. Sul pad la parte luminosa può attraversare il campo stereo mentre la nota bassa rimane ferma.

Questo è il carattere da cercare nel primo prototipo. Il tratto distintivo è **come cambia la larghezza durante una nota**. L'attacco mantiene una posizione precisa, poi il suono acquista spazio in funzione del materiale che rimane. Il movimento si aggiunge solo se chi suona lo desidera.

## Tre riferimenti per tarare l'ascolto

Aprire la [moodboard](../docs/moodboard.html) in locale e passare da mono a stereo nello stesso punto della traccia. I livelli misurati sui WAV sono orientativi. Raggiungerli non basta a dimostrare la stessa qualità percepita.

| Sorgente | Momento da ascoltare | Risultato cercato | Livello S/M del riferimento |
| --- | --- | --- | ---: |
| [Voce](../docs/audio/voce-stereo.wav) | Prima frase, soprattutto «last train passed» | Consonanti nitide in centro e vocali appena più ampie. Nessun ondeggiamento durante le pause. | −13,78 dB |
| [Chitarra](../docs/audio/chitarra-stereo.wav) | Dai primi pizzichi alla coda dell'accordo | Una sola pennata, con risonanza che si allarga senza saltare da un lato all'altro tra note vicine. | −10,25 dB |
| [Pad](../docs/audio/pad-stereo.wav) | Dal crescendo al rilascio, confrontando i secondi 2–3, 4–5 e 6–7 | Movimento laterale continuo della parte alta. La voce grave rimane il riferimento spaziale. | −5,14 dB |

## Scelte da portare in fase 2

- **Centro.** Usare il segnale microfonico diretto come Mid. Con `Mix` a zero, `Width` a zero o bypass, richiedere un ritorno prevedibile al doppio mono a guadagno unitario. Verificare [la differenza campione per campione](04-mid-side.md).
- **Spazio.** Partire da due cascate [all-pass](02-all-pass.md) sul ramo wet. Usare la loro differenza per il Side. Un unico valore di intensità è risultato troppo stretto sul pad e diverso dal riferimento sulla chitarra. Confrontare prima a livello di ascolto equivalente.
- **Attacco.** Provare il controllo [a due inviluppi](06-transienti.md) sul Side. L'apertura deve seguire la coda senza un salto udibile quando finisce una consonante. Ascoltare eventuali oscillazioni sugli arpeggi.
- **Movimento.** Con `Motion` a zero deve già esserci spazio. Con movimento attivo osservare il bilanciamento L/R oltre alla [correlazione](08-correlazione.md). Un semplice aumento e calo di larghezza non dimostra uno spostamento laterale. Consentire un'oscillazione libera quando manca il tempo dell'host.
- **Bassi e sicurezza.** Limitare il Side in bassa frequenza, provare le due pendenze dello [studio multibanda](07-multibanda.md) e conservare margine per i picchi. In prossimità dei limiti ridurre prima la componente laterale.

## Quando scartare una variante

Scartare una variante se rende le parole meno leggibili su un solo altoparlante, se fa percepire una seconda pennata o se costringe il musicista ad anticipare l'esecuzione per compensare il ritardo. Controllare anche i [limiti di progetto](../docs/prodotto.md) su latenza, CPU, compatibilità mono e bassi. Le misure della fase 1 sono offline. Restano da eseguire le prove al microfono, sul plugin compilato e sugli host scelti.
