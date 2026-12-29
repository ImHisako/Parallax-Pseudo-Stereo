# Parallax 0.2 · Parametri e stato

Questa build espone dieci controlli e un selettore di sincronizzazione. Si possono regolare, automatizzare e salvare anche a editor chiuso. **Output Gain è già udibile** sul percorso diretto. Per provare l'automazione, impostare un passaggio da 0 a −12 dB su un segnale costante. Entrambi i canali devono attenuarsi insieme. A 0 dB rimangono inalterati. Il limiter arriverà in una fase successiva, quindi mantenere margine prima di provare guadagni positivi.

La generazione dello pseudo-stereo inizierà nella fase 5. Per ora Width, Motion, Rate, Depth, Character, le protezioni e Mix preparano i valori del motore. Con Mix a zero il guadagno finale continua ad agire.

## Identificatori e valori iniziali

L'indice serve agli host VST2. Gli ID di [Parameters.h](../Source/Parameters.h) identificano i parametri nello stato e in JUCE. Conservare entrambi nei futuri aggiornamenti.

| Indice | Controllo | ID | Valori | Iniziale |
| --- | --- | --- | --- | --- |
| 0 | Width | `width` | 0–200% | 100% |
| 1 | Motion | `motion` | 0–100% | 0% |
| 2 | Rate | `rate` | 0,01–10 Hz | 0,25 Hz |
| 3 | Depth | `depth` | 0–100% | 50% |
| 4 | Character | `character` | Natural, Soft, Diffuse | Natural |
| 5 | Bass Mono | `bassMono` | 20–500 Hz | 120 Hz |
| 6 | Transient Preserve | `transientPreserve` | 0–100% | 75% |
| 7 | Mono Safe | `monoSafe` | Spento, acceso | Acceso |
| 8 | Mix | `mix` | 0–100% | 100% |
| 9 | Output Gain | `outputGain` | −24…+12 dB | 0 dB |
| 10 | Rate Sync | `rateSync` | Free, 1/1, 1/2, 1/4, 1/8, 1/16 | Free |

Le percentuali e il guadagno avanzano a passi di 0,1. Rate usa 0,01 Hz, Bass Mono 1 Hz. L'apertura iniziale del 100% è riferita al futuro segnale laterale. Il movimento parte spento.

## Tempo e transizioni

`Rate Sync` conserva la scelta ritmica e il valore di `Rate` libero separatamente. A 120 BPM le cinque divisioni corrispondono rispettivamente a 0,5, 1, 2, 4 e 8 Hz. In assenza di un tempo valido il processore usa automaticamente Rate. Tornando a Free ritrova il valore scelto. La generazione dell'oscillatore è prevista in fase 7.

Ogni blocco acquisisce i valori atomici di JUCE. Il motore avanza le rampe per campione in 20 ms, cioè 960 campioni a 48 kHz. Un cambio di bersaglio parte dal valore raggiunto in quel momento. Il guadagno varia in ampiezza lineare, Mono Safe tra 0 e 1, Rate Sync sulla frequenza effettiva. Character dispone di tre pesi separati per la dissolvenza tra profili. La rampa non richiede ritardo del segnale.

## Stato dell'istanza

Lo stato `ParallaxState` versione 1 contiene gli undici valori di `AudioProcessorValueTreeState`. Il salvataggio usa una copia dello stato. Il ripristino controlla versione, ID e valori prima di applicare l'intero insieme. Uno stato vuoto della fase 3 lascia invariati i valori correnti. La posizione di riproduzione, il BPM dell'host e le rampe in corso sono transitori.

La DLL VST2 scambia valori normalizzati e blocchi di stato con l'host. La versione VST3 usa il wrapper JUCE. La [suite di test](build.md) comprende un ripristino su una seconda istanza, una prova di automazione VST2 su Windows e la riproduzione di una curva VST3 nella DAW Ardour.
