# Parallax 0.7 · Verifica della versione 1.0

**Estensione 0.8** · Il documento descrive la baseline 0.7. La richiesta successiva di [Full Auto Pan e microfono virtuale](microfono.md) estende il contratto a 33 controlli e allo stato v4. Nessuno dei 30 indici precedenti cambia. La verifica del driver firmato e della trasmissione in Discord rimane separata dai test della 0.7.

## Funzionalità congelate

La fase 12 fissa le funzionalità della 1.0. Restano consentiti correzioni, ottimizzazioni che preservano il risultato audio, prove di compatibilità e lavoro di distribuzione. La numerazione 0.7 identifica la build di sviluppo. La pubblicazione della 1.0 richiede ancora la verifica delle piattaforme e la preparazione dei pacchetti.

- **Segnale**. Ingressi mono o stereo, uscita stereo, centro preservato, due bande, protezione dei transienti, controllo della correlazione, bassi centrati e latenza aggiunta zero. La DLL VST2 usa il layout fisso 2→2 e accetta anche l'ingresso sinistro duplicato.
- **Controlli**. I 30 [parametri](parametri.md) mantengono gli ID e l'ordine VST2. Rimangono le cinque forme di movimento, il tempo libero o sincronizzato, la modalità Auto, Reference Match e Mono Check. I controlli nuovi sono rimandati alle versioni successive.
- **Stato**. Il formato di sessione è `ParallaxState` versione 3 con migrazione delle versioni 1 e 2. La banca comprende Init e sette preset di fabbrica. File XML, confronto A/B, cronologia ed editor seguono la [guida ai preset](editor-preset.md).
- **Formati**. La CI produce VST2, VST3 e Standalone per Windows x64. La validazione VST3 su Linux usa Ardour 8. La copertura macOS rimane rinviata. Gli altri formati previsti per la distribuzione sono separati dal perimetro delle funzioni audio.

## Correzioni per la continuità del segnale

Quando l'host chiama `reset()` il processore scarta code, storico di analisi e correlazione, fase del movimento, stime e riduzioni di guadagno. La prima lettura del meter richiede una nuova finestra di segnale. Gli anelli di ritardo e correlazione vengono riutilizzati senza riallocazioni. Restano i valori dei controlli, le rampe di automazione e la configurazione dei bus. Un cambio della posizione del trasporto provoca questo comportamento solo se l'host invia il reset.

Il processore converte in zero NaN, infiniti e ingressi subnormali anche in bypass. Il solo percorso interno limita gli ingressi finiti anomali a ±2³² per evitare overflow nelle somme e nelle potenze della FFT. Il segnale diretto a bypass completo conserva i valori finiti normali anche sopra 0 dBFS. La protezione dai denormal resta attiva nel callback JUCE.

## Prove automatiche

Il [workflow](../.github/workflows/build.yml) interrompe la build in caso di errore funzionale. I controlli numerici usano campioni generati in memoria. Nessuna prova apre un microfono.

| Prova | Condizioni e criterio |
| --- | --- |
| [Contratto con l'host](../Tests/QualityTests.cpp) | Gli ID attesi sono indipendenti dalla tabella del plugin. Per ciascun indice si verifica l'automazione con cinque valori normalizzati e blocchi audio tra le modifiche. I massimi dei 30 parametri vengono ripristinati su una seconda istanza. |
| [Cambio di configurazione](../Tests/QualityTests.cpp) | Stessa istanza a 44,1, 48, 88,2, 96, 176,4 e 192 kHz, poi ritorno a 48 e 44,1 kHz. Confronto esatto tra mono e doppio mono, tra blocchi fissi e variabili da 0 a 2.049 campioni e tra stereo appena preparato e stereo dopo reset. Errore massimo ammesso sul Mid di 1e-6. |
| [Segnali estremi](../Tests/QualityTests.cpp) | Silenzio, DC, ±1, opposizione di fase, float subnormali, NaN, infiniti, sovraccarico e successivo ritorno a un segnale ordinario. La rappresentazione binaria delle uscite rivela eventuali subnormali anche se la CPU li tratterebbe come zero durante i calcoli. |
| [Callback](../Tests/RealtimeTests.cpp) | Gli stessi controlli su memoria e lock usati nella [fase 11](ottimizzazione.md) sorvegliano anche il reset. |
| [DLL VST2](../Tests/Vst2Host.py) | L'host indipendente apre la DLL e il suo editor. Verifica blocchi di 4.101 campioni suddivisi con capacità 1, 128, 257 e 2.048, ingresso R assente, latenza e ripristino dello stato dopo distruzione dell'istanza. |
| [VST3 Windows](../Tests/Vst3Host.py) | [Pedalboard](https://spotify.github.io/pedalboard/reference/pedalboard.html) carica il modulo x64 del bundle Release. Elabora doppio mono e stereo, varia Width e Motion, salva lo stato e lo applica a una nuova istanza. Controlla segnale, latenza e parametri. |
| [Ardour 8](../Tests/Ardour.lua) | Il VST3 viene inserito sul master stereo. Durante la riproduzione il test legge il guadagno automatizzato. Dopo salvataggio, chiusura e riapertura verifica preset, Width, Motion, primo nodo Draw e curva di guadagno. Backend Dummy senza ingresso fisico. |
| [Stabilità](../Tests/Soak.cpp) | Le build Release elaborano 345.600.000 campioni per canale, equivalenti a due ore a 48 kHz, senza reset, editor o BPM. La dimensione dei blocchi varia da 1 a 1.024. Cambiano sei parametri ogni secondo e il bypass interviene ogni 13 secondi. Controlli su livello, errore del Mid, continuità, presenza del Side e ritorno al dry. |

Per la prova prolungata, il salto massimo tra campioni consecutivi deve restare entro 0,15 sullo specifico segnale di prova. Il limite è una misura di regressione e non stabilisce l'udibilità di un click. Il rapporto `SOAK_OK` indica durata audio, numero di campioni e blocchi, secondi attivi e in bypass, picco, errore massimo sul Mid e salto massimo. È incluso in `Profile/soak.txt` nell'archivio Windows Release. L'elaborazione è accelerata e non misura gli xrun del driver, le pause del sistema o la stabilità di due ore di monitoraggio fisico.

## Riproduzione delle prove su Windows

Dopo la [build Release](build.md), dalla radice del progetto con Python 3.12 x64 e una directory di build locale.

Su Windows [lo scanner di Pedalboard 0.9.26](https://github.com/spotify/pedalboard/blob/05e8f0b3c4851e77485d7e842dc0355b44106471/pedalboard/juce_overrides/juce_PatchedVST3PluginFormat.cpp) accetta un file con estensione VST3. Lo script seleziona `Contents/x86_64-win/Parallax.vst3` nella cartella passata come argomento. Per l'installazione in una DAW conservare la cartella completa.

```powershell
ctest --test-dir build -C Release --output-on-failure --no-tests=error
.\build\Tests\Release\ParallaxSoak.exe
py -3.12 -m venv build\qa-env
.\build\qa-env\Scripts\python.exe -m pip install --only-binary=:all: --require-hashes -r Tests\requirements-vst3.txt
.\build\qa-env\Scripts\python.exe Tests\Vst3Host.py build\stage\Release\VST3\Parallax.vst3
```

## Verifica in diretta separata

Usare un percorso monitorato in cuffia con ingresso microfonico. Provare prima il dry, poi alternare l'effetto e il bypass. Con l'editor chiuso e senza BPM dell'host, variare Width, Motion e Mix. Annotare dispositivo, host, sistema operativo, frequenza, buffer, durata e interruzioni. Verificare a parte la DLL nel filtro VST di Equalizer APO. Il superamento delle prove offline non certifica questi percorsi.
