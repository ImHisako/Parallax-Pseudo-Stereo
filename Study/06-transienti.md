# Transienti, componenti tonali e attacchi

**Scopo.** Lasciare la punta del pizzico e le consonanti vicino al centro. Aprire il suono quando l'attacco è passato. Un rilevatore di attacchi fornisce un controllo di guadagno. Una separazione spettrale può invece assegnare alle due componenti porzioni diverse dello stesso istante.

## Tre possibili metodi

| Metodo | Che cosa distingue | Ritardo e costo |
| --- | --- | --- |
| Due inviluppi | Un aumento rapido rispetto al livello recente. Utile per attacchi isolati. | Due stati e pochi prodotti per campione e banda. Nessun campione futuro, ma la rilevazione non è istantanea. |
| Flusso spettrale positivo | Energia nuova per frequenza anche quando l'RMS complessivo cambia poco. | Una FFT da N punti ogni H campioni, circa `O(N log N / H)` per campione. Una finestra causale si aggiorna ogni H campioni e contiene storia passata. |
| Separazione armonico-percussiva (HPSS) | Una mediana nel tempo favorisce righe armoniche persistenti. Una mediana tra frequenze favorisce eventi verticali a larga banda. | Servono più spettri, mediane e, per separare l'audio, sintesi. La mediana temporale centrata richiede dati futuri. |

Riferimenti tecnici per gli [inseguitori di inviluppo](https://www.musicdsp.org/en/latest/Analysis/136-envelope-follower-with-different-attack-and-release.html), il [flusso spettrale positivo](https://audiolabs-erlangen.de/resources/MIR/FMP/C6/C6S1_NoveltySpectral.html) e le [mediane di Fitzgerald](https://dafx.de/paper-archive/2010/DAFx10/DerryFitzGerald_DAFx10_P15.pdf).

## Prova causale proposta

Su `u = |x|` aggiornare due medie esponenziali `e ← e + (1−a)(u−e)`, con `a = exp(−1/(Fs τ))`. Qui τ in secondi misura il tempo per coprire il 63,2% di un gradino. Con 1 ms e 25 ms, dopo 2 ms su un gradino unitario i due inviluppi valgono 0,8647 e 0,0769. Il [laboratorio](laboratorio.md) verifica questi numeri. Tempi e soglie sono ipotesi per gli ascolti.

Un possibile controllo continuo è `aT = clamp((veloce−lento)/(veloce+ε), 0, 1)`. Sotto il rumore di fondo sospendere il rapporto. Smussare il ritorno verso zero, quindi applicare `S' = S (1−P aT)` con P, intensità di `Transient Preserve`, tra zero e uno. Applicarlo al Side già generato attenua anche eventuali code precedenti. Provarlo con due pizzichi ravvicinati per sentire se il secondo chiude lo spazio del primo.

Questo rilevatore confonde un crescendo rapido con un transiente e può perdere un cambio di nota a livello stabile. Come confronto, un flusso spettrale su 512 campioni con passo 128 a 48 kHz vede 10,67 ms di storia e produce una stima ogni 2,67 ms. Una mediana centrata su 9 frame richiederebbe 4 passi futuri, altri 10,67 ms. Per la diretta usare stime basate solo sul passato e tenere l'analisi fuori dal percorso che determina la consegna del Mid.

## Quando serve separare davvero

Detti H e P gli spettri mediani armonico e percussivo, si può costruire una maschera morbida `WH = H²/(H²+P²+ε)` e la complementare `WP = 1−WH`. Applicate allo stesso spettro complesso, le due parti si ricombinano prima di qualsiasi modifica. Fruscii, sibilanti e piatti sostenuti non seguono sempre questa distinzione. Per la 1.0 confrontare prima l'inviluppo per banda con il flusso spettrale usato solo per controllo.

## Verifica proposta

Sulla [chitarra](../docs/audio/chitarra-mono.wav) confrontare il rapporto S/M nei primi 10 ms di ciascun pizzico e nei 100 ms successivi con e senza protezione. Sul [parlato](../docs/audio/voce-mono.wav) controllare le consonanti. Sul [pad](../docs/audio/pad-mono.wav) evitare che il crescendo faccia pulsare la larghezza. Un singolo attacco all'inizio di un blocco e lo stesso attacco alla fine devono produrre lo stesso risultato a parità di storia.
