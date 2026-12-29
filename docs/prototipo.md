# Parallax 0.3 · Primo prototipo pseudo-stereo

Impostare `Character` su Natural, `Width` e `Mix` al 100%, `Bass Mono` a 120 Hz e `Output Gain` a 0 dB. Per confrontare con l'originale portare Mix a zero. Il guadagno finale resta attivo. Con un microfono su un solo canale usare un bus mono oppure duplicare il canale a monte della DLL VST2, che espone un ingresso stereo.

## Percorso del segnale

Il [processore JUCE](../Source/PluginProcessor.cpp) duplica l'ingresso mono sui due canali oppure conserva entrambi i canali stereo. Il [motore DSP](../DSP/PseudoStereo.h) usa il centro `x = (L + R) / 2` per ricavare l'aggiunta laterale. A riposo, due ingressi perfettamente in opposizione hanno centro nullo e non producono ulteriore apertura.

Le due cascate all-pass A e B usano `y[n] = g · x[n] + x[n−D] − g · y[n−D]` e stati indipendenti. Le prime tre coppie riprendono il laboratorio iniziale. I ritardi sono espressi in campioni a 48 kHz e si ridimensionano alla frequenza dell'host.

| Sezione | D di A | g di A | D di B | g di B |
| --- | ---: | ---: | ---: | ---: |
| 1 | 31 | 0,50 | 43 | −0,45 |
| 2 | 73 | −0,60 | 89 | 0,55 |
| 3 | 137 | 0,40 | 113 | −0,35 |
| 4 | 59 | −0,32 | 67 | 0,38 |
| 5 | 101 | 0,51 | 127 | −0,47 |

Natural preleva dopo tre sezioni con intensità 0,40. Soft usa quattro sezioni e 0,27. Diffuse usa cinque sezioni e 0,55. Il processore aggiorna tutte le sezioni, anche con Mix a zero, e dissolve fra i tre risultati in 20 ms. Il filtro Butterworth di sesto ordine agisce soltanto sul Side generato. In questo modo Bass Mono preserva anche i bassi stereo presenti nella sorgente.

Per un profilo di intensità k, prima della protezione si ottiene

```text
s = passa_alto(k · (A(x) − B(x)) / 2)
d = (Mix / 100) · (Width / 100) · s
G = 10^(Output Gain / 20)
Lout = G · (L + d)
Rout = G · (R − d)
```

L'aggiunta si cancella nella media dei due canali. Il centro passa dal primo campione. La coda dichiarata di 0,6 s copre il decadimento dei filtri e non aggiunge latenza. Gli anelli di ritardo vengono allocati in preparazione. Il bypass richiesto al processore passa gradualmente al segnale originale in 10 ms. Se un host smette di chiamare il plugin, la transizione dipende dall'host.

Per evitare sovraccarichi, il motore limita prima l'aggiunta laterale in base al margine disponibile. Se il segnale diretto con il guadagno scelto supera da solo il fondo scala, riduce L e R insieme. L'attacco agisce sul campione presente e il rilascio ha una costante di 50 ms. Questa protezione è preliminare. Può cambiare il livello del centro sotto sovraccarico e non misura i picchi intercampione.

## Misure offline

I tre WAV mono locali sono a 48 kHz e 16 bit. Il renderer usa il codice DSP del plugin a parametri costanti, con stato iniziale azzerato e durata uguale all'ingresso. I risultati si riferiscono al profilo iniziale indicato sopra. Il picco è il massimo assoluto dei due canali. La correlazione riguarda l'intero file.

| Segnale | Correlazione L/R | Side/Mid RMS | Picco | Errore massimo della media |
| --- | ---: | ---: | ---: | ---: |
| Voce parlata | 0,885 | −12,09 dB | −3,31 dBFS | 1,49 × 10⁻⁸ |
| Chitarra acustica | 0,951 | −15,86 dB | −4,79 dBFS | 1,49 × 10⁻⁸ |
| Synth pad | 0,870 | −11,56 dB | −10,58 dBFS | 7,45 × 10⁻⁹ |

Su tutti i file la variazione RMS della somma mono è 0,000 dB all'arrotondamento indicato. Dopo conversione a PCM16 ogni campione della media calcolata in virgola mobile coincide con l'originale. Nel goniometro la distribuzione è prevalentemente verticale, con la chitarra più stretta e il pad relativamente più aperto. Nessuna delle tre tracce raggiunge il fondo scala.

All'ascolto dei file, il parlato conserva le consonanti e le pause, i pizzichi restano distinti e il pad mantiene un decadimento continuo. Non sono emersi click evidenti sui tre esempi. La prova in cuffia con microfono dal vivo è rinviata.

## Riprodurre le misure

Dopo la [build con i test](build.md), il comando seguente usa Python con NumPy e Pillow e cerca `voce-mono.wav`, `chitarra-mono.wav` e `pad-mono.wav` in `docs/audio`. È possibile indicare un'altra cartella con `--source`. Le registrazioni di prova restano locali.

```powershell
python Tests/measure.py build/Tests/Release/ParallaxRender.exe --out docs/fase-5
```

Il comando genera il goniometro, tre WAV stereo e tre somme mono. Il test CTest `stereo` usa il processore JUCE a 44,1, 48 e 96 kHz con segnali sintetici. Verifica impulso, scalatura del Side, bassi a 60 Hz, silenzio dopo la reinizializzazione e fondo scala con guadagno a +12 dB. Ripete la stessa automazione con blocchi da 31 e 512 campioni e confronta le uscite. Sui toni a 997 e 701 Hz di ampiezza 0,1 controlla che il salto fra campioni adiacenti resti sotto 0,05 anche durante i cambi di profilo e bypass. Questa soglia riguarda quel segnale di prova.

Il motore è ancora a banda singola. Movimento, separazione dei transienti e riduzione automatica della larghezza in base alla correlazione restano per le fasi successive.
