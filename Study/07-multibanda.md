# Elaborazione multibanda e bassi centrati

**Punto di partenza.** Tenere il microfono come Mid integrale. Dividere per frequenza solo il materiale da cui si ricava il Side. Si può così limitare il movimento dei bassi senza filtrare il centro.

## Opzioni per l'upmix in diretta

| Strategia | Comportamento | Costo e attesa |
| --- | --- | --- |
| Passa-alto sul solo Side | Soluzione minima per `Bass Mono`. Non consente controlli separati su medi e alti. | Un biquad ha tipicamente 5 prodotti e 4 somme per campione. Due o tre sezioni in cascata non richiedono attesa di frame. |
| Crossover Linkwitz-Riley di ordine 4 | Basso e alto si sommano con modulo piatto e fase da all-pass. Utile per applicare controlli diversi a più bande. | Due sezioni del secondo ordine per ramo nella forma classica. Stato persistente, sfasamento dipendente dalla frequenza. |
| Banco STFT | Permette maschere fini per armoniche e attacchi. | FFT, sovrapposizione e memoria per frame. Sintesi e finestre centrate possono aggiungere ritardo. Iniziare con sola analisi causale. |

La [classe LinkwitzRileyFilter di JUCE](https://docs.juce.com/develop/classjuce_1_1dsp_1_1LinkwitzRileyFilter.html) specifica la risposta della somma. Le [note di Siegfried Linkwitz](https://linkwitzlab.com/filters.htm) descrivono il crossover LR4. Modulo piatto non significa identità campione per campione. Mescolare il segnale ricombinato con un dry privo della stessa rotazione di fase può scavare lo spettro. Se si divide ulteriormente il ramo alto per ottenere tre bande, controllare la fase del ramo basso rispetto alle due nuove uscite.

## Quanto attenuare a 60 Hz

La [specifica](../docs/prodotto.md) richiede `S/M ≤ −30 dB` con un tono a 60 Hz e `Bass Mono` a 120 Hz. In regime stazionario, a 48 kHz, indicando con `q = tan(π f/Fs) / tan(π fc/Fs)` il rapporto di frequenze dopo trasformazione bilineare, il [laboratorio](laboratorio.md) restituisce questi valori teorici.

| Passa-alto | Taglio | Modulo | Guadagno a 60 Hz |
| --- | ---: | --- | ---: |
| LR4 | 120 Hz | `q⁴/(1+q⁴)` | −24,61 dB |
| LR4 | 150 Hz | `q⁴/(1+q⁴)` | −32,06 dB |
| Butterworth di ordine 6 | 120 Hz | `q⁶/√(1+q¹²)` | −36,13 dB |

Il taglio a 150 Hz mostra la sensibilità del risultato al parametro. La prova di accettazione resta a 120 Hz. Con LR4 e Side iniziale a −8 dB rispetto al Mid, la previsione è −32,61 dB. Con Side iniziale a 0 dB è −24,61 dB. Alzare `Width` da 100 a 200% aggiunge ancora 6,02 dB al Side lineare.

**Proposta.** Confrontare LR4 e Butterworth di ordine 6 sul solo Side allo stesso taglio. Con il secondo, se il livello laterale prima del filtro è +6,02 dB, il margine teorico sul tono è appena 0,10 dB. Prevedere un limite di guadagno per la banda bassa. Con modulazione nel tempo possono comparire frequenze vicine al tono. Misurare il rapporto RMS reale e osservare lo spettro.

## Prova da eseguire sul prototipo

Usare un tono a 60 Hz, poi un pad con basse sostenute. Variare la fase del movimento, provare le larghezze 0, 100 e 200%, misurare dopo l'assestamento su più cicli di movimento. Ripetere a 44,1, 48 e 96 kHz. Durante il cambio di taglio verificare picchi, scatti e stabilità dei coefficienti. Il Mid deve mantenere livello e allineamento anche quando il Side varia.
