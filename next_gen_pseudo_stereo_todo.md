# Next-Gen Pseudo-Stereo Plugin — To-Do List da Zero a Uno

> Parallax deve trasformare **in tempo reale (real-time)** il segnale di un microfono mono in pseudo-stereo. Chi parla, canta o suona deve poter ascoltare o trasmettere subito il risultato, regolando larghezza e movimento destra-sinistra senza interruzioni e preservando la compatibilità mono.

---

## Fase 0 — Definire il prodotto

[Specifica di prodotto e obiettivi della versione 1.0](docs/prodotto.md) · [Moodboard e confronti mono/stereo](docs/moodboard.html)

- [x] Scegliere il nome provvisorio del plugin.
- [x] Definire il posizionamento: widener intelligente, upmixer mono, o entrambi.
- [x] Scegliere i casi d'uso principali per il monitoraggio e la trasmissione in diretta di voce, chitarra acustica, synth e batteria.
- [x] Definire i formati di uscita: VST3, AU, AAX, CLAP. VST2 solo legacy.
- [x] Decidere il target: Windows, macOS Intel, macOS Apple Silicon, Linux opzionale.
- [x] Definire il budget CPU massimo per istanza.
- [x] Fissare a 0 campioni la latenza aggiunta dal plugin durante l'uso in tempo reale.
- [x] Scrivere una frase che descriva il suono in modo chiaro.
- [x] Creare una moodboard e 3 reference audio.
- [x] Definire i criteri di successo: largo, naturale, mono-safe, zero artefatti.

---

## Fase 1 — Ricerca e basi DSP

[Studi per categoria, confronti e prove riproducibili](Study/README.md)

- [x] Studiare l'effetto Haas e i suoi limiti in mono.
- [x] Studiare la decorrelazione con filtri all-pass.
- [x] Studiare i filtri comb complementari.
- [x] Studiare la codifica mid/side.
- [x] Studiare la generazione parametric stereo: IC, ILD, ITD.
- [x] Studiare la separazione transienti/tonale.
- [x] Studiare l'elaborazione multibanda.
- [x] Studiare i metodi di rilevamento della correlazione.
- [ ] Ascoltare e analizzare Zynaptiq WIDE come benchmark.
  - Analisi della documentazione completata. Resta l'ascolto delle due modalità di somma mono.
- [ ] Ascoltare Wider, bx_stereomaker, Stereo Touch e Ozone Imager.
  - [Ascoltati e misurati Wider 2 e Stereo Touch](Study/09-benchmark.md) su voce, chitarra e pad. Restano bx_stereomaker e Ozone Imager.
- [x] Annotare cosa manca a ciascuno.
- [x] Definire il carattere sonoro distintivo del plugin.
- [x] Salvare in una cartella Study tutte le cose apprese per categoria in files .md

---

## Fase 2 — Architettura del segnale

[Architettura e punti di misura](docs/architettura.md) · [Schema a blocchi](docs/schema-segnale.svg) · [Verifica dell'ordine](docs/verifica-architettura.md)

Le spunte della fase 2 riguardano il progetto del segnale. Implementazione e prove sul plugin sono previste nelle fasi successive.

- [x] Disegnare lo schema a blocchi completo.
- [x] Definire l'ingresso: mono, stereo, o entrambi.
- [x] Definire il percorso dry.
- [x] Definire il percorso wet.
- [x] Inserire il modulo di analisi FFT.
- [x] Inserire il rilevatore di transienti.
- [x] Inserire il separatore transienti/tonale.
- [x] Inserire il decorrelatore multibanda.
- [x] Inserire il generatore di movimento spaziale.
- [x] Inserire il filtro bass-mono.
- [x] Inserire il controllo di correlazione.
- [x] Inserire il limiter di sicurezza.
- [x] Inserire il mixer dry/wet finale.
- [x] Verificare l'ordine degli stadi su carta.
- [x] Definire i punti di campionamento per il meters.

---

## Fase 3 — Setup del progetto

[Workflow GitHub Actions](.github/workflows/build.yml) · [Guida alle build e ai test](docs/build.md) · [Esecuzione verificata, 3 job riusciti](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52594353943)

Il setup avviene sui runner GitHub. Windows x64 è la piattaforma di sviluppo, Linux serve alla prova del VST3 in Ardour. Le build macOS Intel e Apple Silicon sono rinviate alla fine del progetto. AU resta configurato in CMake per macOS. I file compilati vengono copiati nella directory della build e non modificano le cartelle dei plugin installati sul computer.

- [x] Ogni singola cosa che va fatta per il setup del progetto sarà fatta da github dal suo workflow per buildare e testare.
- [x] Installare JUCE 8.
- [x] Installare CMake e un compilatore aggiornato.
- [x] Installare Visual Studio o Xcode.
- [x] Creare il repository Git.
- [x] Creare il progetto con `juce_add_plugin`.
- [x] Impostare `FORMATS VST3 AU Standalone`.
- [x] Impostare `IS_SYNTH FALSE` e `NEEDS_MIDI_INPUT FALSE`.
- [x] Configurare `COPY_PLUGIN_AFTER_BUILD TRUE`.
- [x] Creare la struttura cartelle: Source, DSP, GUI, Tests, Presets.
- [x] Aggiungere `.gitignore` per build e file generati.
- [x] Configurare una build Debug e una Release.
- [x] Compilare e caricare anche la DLL VST2 x64 per gli host legacy su Windows, con test audio e dell'editor in CI.
  - [Debug](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52594353943/job/162743716573) e [Release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52594353943/job/162743717001) hanno superato la prova con un host indipendente. Il file per Equalizer APO è `VST2/Parallax.dll`. Il monitoraggio in diretta dentro Equalizer APO resta da verificare.
- [x] Verificare che il plugin vuoto si apra nel DAW.
  - [Ardour 8 su Ubuntu, Release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52594353943/job/162743716967) ha caricato Parallax VST3 sul master stereo di una sessione a 48 kHz con backend Dummy. L'editor è stato creato e chiuso separatamente in CTest. Restano da provare il monitoraggio con microfono e l'interfaccia nella DAW.

---

## Fase 4 — Parametri e stato

[Parametri, sincronizzazione e formato dello stato](docs/parametri.md) · [Test di integrazione](docs/build.md) · [Windows Debug, Windows Release e Ardour superati](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52597581963)

- [x] Definire `Width` da 0 a 200%.
- [x] Definire `Motion` da 0 a 100%.
- [x] Definire `Rate` sincronizzabile al tempo.
- [x] Definire `Depth` del movimento.
- [x] Definire `Character` per il tipo di decorrelazione.
- [x] Definire `Bass Mono` con frequenza regolabile.
- [x] Definire `Transient Preserve`.
- [x] Definire `Mono Safe`.
- [x] Definire `Mix` dry/wet.
- [x] Definire `Output Gain`.
- [x] Implementare `AudioProcessorValueTreeState`.
- [x] Aggiungere smoothing a tutti i parametri.
- [x] Salvare e ripristinare lo stato correttamente.
- [x] Verificare l'automazione nel DAW.
  - [Ardour 8 con il VST3 a 48 kHz](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52597581963/job/162754813355) ha riprodotto la curva di Output Gain. Dopo salvataggio, chiusura e riapertura della sessione, il test ha ritrovato Width al 150% e i due livelli della curva.
  - Il guadagno comune è già udibile per verificare le rampe. Gli altri controlli preparano i valori del motore per le fasi successive. La prova in diretta su Equalizer APO resta da eseguire.

---

## Fase 5 — Prototipo DSP minimo

[Prototipo e misure](docs/prototipo.md) · [Goniometro](docs/fase-5/goniometro.png) · [GitHub Actions, 3 job riusciti](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52600226254)

Parallax 0.3.0, commit `39112fc`. Le build Windows x64 Debug e Release includono VST2, VST3 e Standalone. Ardour ha verificato il VST3 sul master, l'automazione e il ripristino della sessione. Le prove locali sullo stesso nucleo DSP con profilo Natural a 48 kHz hanno rilevato l'impulso sul primo campione e un rapporto Side/Mid di −60,69 dB a 60 Hz a regime.

| Sorgente | Ingresso mono | Parallax 0.3 | Somma mono |
| --- | --- | --- | --- |
| Voce | [Originale](docs/audio/voce-mono.wav) | [Stereo](docs/fase-5/voce-parallax.wav) | [Somma](docs/fase-5/voce-somma.wav) |
| Chitarra | [Originale](docs/audio/chitarra-mono.wav) | [Stereo](docs/fase-5/chitarra-parallax.wav) | [Somma](docs/fase-5/chitarra-somma.wav) |
| Pad | [Originale](docs/audio/pad-mono.wav) | [Stereo](docs/fase-5/pad-parallax.wav) | [Somma](docs/fase-5/pad-somma.wav) |

- [x] Implementare il passaggio mono a due canali.
- [x] Implementare una cascata di 3–5 all-pass per canale.
- [x] Usare coefficienti diversi per L e R.
- [x] Implementare il mix dry/wet.
- [x] Implementare il guadagno di uscita.
- [ ] Provare il prototipo in tempo reale con un microfono e monitoraggio in cuffia, senza registrazione preventiva.
  - Prova rinviata. I render locali e il backend Dummy di Ardour non utilizzano il microfono.
- [x] Testare su una voce parlata.
- [x] Testare su una chitarra acustica.
- [x] Testare su un synth pad.
- [x] Verificare che non ci siano click.
  - Nessun click evidente nei tre ascolti offline. Il test stereo controlla le transizioni di Width, Mix, Character, Bass Mono e bypass con due dimensioni di blocco.
- [x] Verificare che non ci siano clipping.
  - Picco più alto dei tre render a −3,31 dBFS. Il test a fondo scala con guadagno di +12 dB verifica i picchi campionati. Restano da valutare quelli intercampione.
- [x] Controllare la fase con un goniometro.
- [x] Ascoltare la somma mono.

---

## Fase 6 — Analisi e intelligenza

Parallax 0.4.0, commit [`bc7cfa5`](https://github.com/ImHisako/Parallax-Pseudo-Stereo/commit/bc7cfa5aa0783e076de03d1b746fecca44ca88b6). [Un'unica esecuzione di GitHub Actions alla fine della fase 8](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52603652031), con tre job superati.

- [Windows x64 Debug](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52603652031/job/162775717082) e [Release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52603652031/job/162775716541) hanno compilato VST2, VST3 e Standalone e superato CTest. [Pacchetto Release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52603652031/artifacts/18179454780) disponibile per 14 giorni. La prova della DLL usa un host di test indipendente. La verifica dal vivo con Equalizer APO rimane rinviata.
- [Linux Release e Ardour 8](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52603652031/job/162775717303) hanno verificato il VST3, l'automazione, la riapertura della sessione e il ripristino di Width e del primo nodo di Draw. macOS resta rinviato.

- [x] Implementare la FFT a blocchi con overlap.
- [x] Implementare il rilevatore di transienti.
- [x] Implementare la separazione transienti/tonale.
- [x] Implementare la decorrelazione per banda.
- [x] Implementare la misura della correlazione L/R.
- [x] Implementare la classificazione base della sorgente.
- [x] Salvare i parametri di analisi in struct dedicate.
- [x] Applicare la decorrelazione solo dove serve.
- [x] Tenere i transienti coerenti e centrati.
  - Surrogato di un attacco percussivo a 48 kHz, primi 10 ms. Alzando Transient Preserve da 0 a 75 e 100%, il rapporto Side/Mid passa da −22,00 a −34,02 e −75,72 dB. Resta utile il confronto su una registrazione di batteria.
- [x] Ridurre automaticamente la larghezza se la correlazione è troppo bassa.
- [x] Verificare l'assenza di pompare.
  - Con un tono a 1 kHz e movimento spento, dopo 500 ms la variazione del livello laterale su 30 finestre da 50 ms è inferiore a 0,001 dB. Nessun pompaggio evidente ascoltando separatamente i canali dei tre render offline. Il risultato riguarda i segnali provati.

---

## Fase 7 — Movimento spaziale

[Parametri e uso di Draw e One Shot](docs/parametri.md) · [Elaborazione su due bande](docs/motore-adattivo.md)

- [x] Implementare un LFO con forme: sine, triangle, square, random.
- [x] Implementare la sincronizzazione al tempo.
- [x] Implementare valori ritmici: 1/1, 1/2, 1/4, 1/8, 1/16.
- [x] Implementare il fase offset tra L e R.
- [x] Implementare traiettorie disegnabili.
- [x] Implementare l'umanizzazione.
- [x] Implementare la modalità one-shot per transizioni.
- [x] Implementare il movimento per banda.
- [x] Verificare che il basso non si muova.
  - Tono a 60 Hz, Bass Mono a 120 Hz, Width al 200%, Diffuse, onda quadra a 10 Hz e movimento massimo in entrambe le bande. Il rapporto Side/Mid a regime misura −33,28 dB a 44,1 kHz, −33,65 dB a 48 kHz e −32,39 dB a 96 kHz. Tutti sotto la soglia di −30 dB.
- [x] Verificare che il movimento non causi instabilità.
  - I test stereo e adaptive sono passati. A 44,1, 48 e 96 kHz, cambiando forma, fase, movimento e bypass, le uscite a blocchi di 31 e 512 campioni coincidono. Nessun campione non finito o fuori dal fondo scala nelle prove di stress.

---

## Fase 8 — Sicurezza mono e loudness

[Confronto interattivo offline](docs/fasi-6-8/confronto.html) · [Goniometro](docs/fasi-6-8/goniometro.png) · [Metodo di verifica e limiti](docs/motore-adattivo.md)

Render offline a 48 kHz con i parametri iniziali, movimento spento e guadagno unitario. I link seguenti rimandano alle prove locali.

| Sorgente | Parallax 0.4 | Riascolto mono | Correlazione L/R | Picco campionato |
| --- | --- | --- | --- | --- |
| Voce | [Stereo](docs/fasi-6-8/voce-parallax.wav) | [Somma](docs/fasi-6-8/voce-somma.wav) | 0,963 | −4,10 dBFS |
| Chitarra | [Stereo](docs/fasi-6-8/chitarra-parallax.wav) | [Somma](docs/fasi-6-8/chitarra-somma.wav) | 0,975 | −4,96 dBFS |
| Pad | [Stereo](docs/fasi-6-8/pad-parallax.wav) | [Somma](docs/fasi-6-8/pad-somma.wav) | 0,938 | −10,72 dBFS |

- [x] Implementare il filtro bass-mono.
- [x] Implementare il controllo adattivo della larghezza.
- [x] Implementare il mono check con ascolto forzato.
- [x] Implementare un correlation meter.
- [x] Implementare un limiter di sicurezza sull'uscita.
- [x] Verificare che la somma L+R non perda energia.
  - Errore assoluto massimo sul Mid in virgola mobile di 1,49 × 10⁻⁸. Tutti e tre i WAV PCM16 della somma (L + R) / 2 sono identici byte per byte ai rispettivi originali mono. L'attenuazione comune del limiter in sovraccarico può modificare il livello.
- [ ] Verificare su auricolari, monitor e smartphone.
  - Aprire la pagina di confronto nel browser del dispositivo. Passare da Originale a Parallax e Somma mono sullo stesso tratto. Annotare dispositivo, percorso audio, passaggio e variazioni di timbro o posizione percepite.
- [ ] Verificare su un sistema mono reale.
  - Usare il percorso mono fisico anche per il render stereo e confrontarlo con l'originale a livelli comparabili. Il pulsante di ascolto mono simula la somma elettrica.
- [x] Documentare i limiti del processo.

---

## Fase 9 — Interfaccia utente

Parallax 0.5.0, ramo `codex/fasi-9-10`, commit [`72b1381`](https://github.com/ImHisako/Parallax-Pseudo-Stereo/commit/72b13819a71e0723ab7528a909eff85adaa6788e). Compilazione e prove delle fasi 9 e 10 avviate solo alla fine della fase 10. Dopo la correzione del display Linux e del ripristino dello stato VST3, [GitHub Actions ha superato tutti e tre i job](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52611270980).

[Guida all'editor](docs/editor-preset.md) · [Windows x64 Debug](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52611270980/job/162801832292) · [Windows x64 Release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52611270980/job/162801832212) · [Pacchetto Release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52611270980/artifacts/18181604009)

Gli archivi Windows contengono VST2, VST3, Standalone e l'anteprima `Preview/Parallax-2x.png`. La DLL è stata caricata in un host di prova. Il monitoraggio in tempo reale con Equalizer APO e le build macOS rimangono rinviati.

- [x] Disegnare il layout: header, controlli principali, meters.
- [x] Creare una UI vettoriale scalabile.
- [x] Aggiungere [Italiano e English nelle impostazioni dell'editor](docs/editor-preset.md#lingua-delleditor). Verificati in WSL il cambio immediato in due istanze, il salvataggio per utente, la riapertura, il menu Live e la barra Voicemeeter. Lo stato della sessione rimane identico e il cambio lingua genera zero notifiche all'host. Provati clic, Invio, frecce ed Esc a 832, 1.040 e 1.664 pixel.
- [ ] Verificare su Windows x64 il menu della lingua nella DLL VST2 con Equalizer APO e nel VST3 con una DAW.
- [x] Aggiungere un goniometro.
- [x] Aggiungere uno spettro in tempo reale.
- [x] Aggiungere un correlation meter.
- [x] Aggiungere un indicatore di riduzione larghezza.
- [x] Implementare resize della finestra.
- [x] Implementare preset browser.
  - Con la [correzione del secondo clic](https://github.com/ImHisako/Parallax-Pseudo-Stereo/commit/128827cbcc10bdc4d24955efedc5a7ff389e6db9), il selettore chiude la lista senza richiamare un preset. Il test `editor_presets` verifica parametri e annullamento. In WSL sono riuscite 24 prove di chiusura e successiva selezione più 24 chiusure su Personalizzato con Full Auto Pan e uscita a −6,1 dB. Nessuna notifica di modifica dei parametri in queste ultime 24 prove. Eventi JUCE simulati a 832, 1.040 e 1.664 pixel di larghezza.
- [x] Implementare A/B compare.
- [x] Implementare undo/redo.
- [x] Implementare tooltip.
- [x] Verificare il contrasto e l'accessibilità.
  - Rapporto minimo 8,51 a 1 sulle coppie di testo e sfondo della palette sottoposte al test. Verificati nome, suggerimento, ordine del focus, contorno del focus e modifica della curva da tastiera. La prova con un lettore di schermo resta da fare.
- [x] Testare su schermi HiDPI.
  - [CTest Linux](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52611270980/job/162801831701) ha aperto la finestra JUCE su Xvfb 3840 × 2160 a circa 192 dpi con Openbox. Verificate le dimensioni logiche 832 × 576, 1040 × 720 e 1664 × 1152, più la rasterizzazione al 200%. Nessuna prova fisica su più monitor.

---

## Fase 10 — Preset e modalità automatiche

[Guida ai preset e a Reference Match](docs/editor-preset.md) · [Banca XML incorporata](Presets/Factory.xml) · [Sette preset XML da estrarre e aprire singolarmente](docs/fasi-9-10/Parallax-0.5-preset-XML.zip)

Render locali del nucleo DSP a 48 kHz con i parametri della banca, senza BPM dell'host. La misura di errore sul centro tiene conto di Output Gain. Per Drum Room è stato usato un singolo impulso percussivo sintetico. La prova su una registrazione di batteria resta distinta.

| Preset e ascolto stereo | Sorgente | Correlazione L/R | Side/Mid (dB) | Picco (dBFS) | Errore massimo Mid |
| --- | --- | ---: | ---: | ---: | ---: |
| [Vocal Close](docs/fasi-9-10/vocal-close.wav) | voce | 0,996 | -27,25 | -4,26 | 1,5e-08 |
| [Vocal Wide](docs/fasi-9-10/vocal-wide.wav) | voce | 0,950 | -15,87 | -4,02 | 1,5e-08 |
| [Acoustic Guitar](docs/fasi-9-10/acoustic-guitar.wav) | chitarra | 0,974 | -18,67 | -4,92 | 1,5e-08 |
| [Synth Pad](docs/fasi-9-10/synth-pad.wav) | pad | 0,869 | -11,54 | -10,30 | 7,5e-09 |
| [Drum Room](docs/fasi-9-10/drum-room.wav) | impulso | 1,000 | -50,49 | -7,10 | 7,5e-09 |
| [Broadcast Safe](docs/fasi-9-10/broadcast-safe.wav) | voce | 0,998 | -30,97 | -5,27 | 1,5e-08 |
| [Extreme FX](docs/fasi-9-10/extreme-fx.wav) | pad | 0,761 | -8,68 | -12,20 | 3,7e-09 |

- [x] Creare preset Vocal Close.
- [x] Creare preset Vocal Wide.
- [x] Creare preset Acoustic Guitar.
- [x] Creare preset Synth Pad.
- [x] Creare preset Drum Room.
- [x] Creare preset Broadcast Safe.
- [x] Creare preset Extreme FX.
- [x] Implementare la modalità Auto.
- [x] Implementare il reference matching opzionale.
- [x] Salvare i preset in formato XML o JSON.
- [x] Verificare il richiamo dei preset nel DAW.
  - [Ardour 8 con il VST3 a 48 kHz](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52611270980/job/162801831701) ha caricato Synth Pad, controllato Motion al 48% e riprodotto l'automazione di Output Gain. Dopo salvataggio, chiusura, riapertura e ripresa dell'audio, il test ha ritrovato Motion al 48%, Width modificato dal 145 al 150%, il primo punto di Draw a −50% e la curva di guadagno. La prima versione ricaricava il valore di fabbrica di Width. La correzione dà precedenza allo stato completo della sessione quando l'host invia il programma durante l'apertura.

---

## Fase 11 — Ottimizzazione

Parallax 0.6.0, ramo `codex/fase-11`, commit [`8472a23`](https://github.com/ImHisako/Parallax-Pseudo-Stereo/commit/8472a23191ce7652012d3454ba3795f4d5e0a976). Compilazione e test avviati alla fine della fase. [GitHub Actions](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52614562429) ha superato i tre job Windows x64 Debug e Release e Ubuntu Release.

[Pacchetto Windows Release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52614562429/artifacts/18183892728) · [Ottimizzazioni e protocollo](docs/ottimizzazione.md) · [Risultati completi e confronto con la 0.5](docs/fase-11/risultati.md)

In Ardour 8 con 20 VST3, backend Dummy silenzioso e buffer da 1.024 campioni a 48 kHz, il carico medio è stato dell'11,85% con picco del 13,65%. Con segnale sintetico a 48 kHz e blocchi da 128 campioni, il p99 per chiamata JUCE con 20 istanze è stato di 36,10 µs su Windows Server e 20,78 µs su Linux. Nessun gruppo di istanze ha superato il tempo disponibile sui runner.

Sul Ryzen 5 3600X con Windows 11 Pro, il solo DSP ha ridotto la mediana del 44–46% con 20 istanze attive rispetto alla 0.5. Il p99 di 86,7–87,4 µs resta sopra l'obiettivo di 53,33 µs. Sono stati osservati 1 e 6 gruppi fuori tempo su 22.500 nelle due prove. Restano da verificare il plugin completo su Windows 10 e 11 e la continuità in diretta. Apple Silicon resta rinviato insieme a macOS.

La suite Linux Release ha verificato il callback e la latenza dichiarata di 0 campioni con un impulso in ingresso. Nessuna allocazione, rilascio o acquisizione di lock intercettata nelle chiamate misurate. I test DSP su Core 2 Conroe emulato con QEMU sono superati. Resta la prova su hardware datato.

- [x] Profilare la CPU su una sessione con 20 istanze.
- [x] Ottimizzare i loop DSP.
- [x] Usare SIMD dove possibile.
- [x] Evitare allocazioni nel thread audio.
- [x] Preallocare tutti i buffer.
- [x] Verificare che non ci siano lock nel process.
- [x] Ridurre il costo della FFT se non necessaria.
- [x] Implementare il bypass efficiente.
- [x] Verificare la latenza dichiarata.
- [ ] Testare su CPU vecchie.
- [ ] Testare su Apple Silicon.
- [ ] Testare su Windows 10 e 11.

---

## Fase 12 — Test e QA

Parallax 0.7.0 · Ramo `codex/fase-12` · [Funzionalità congelate per la 1.0 e protocollo QA](docs/qa.md)

Compilazione e test avviati a fine fase. La [prima esecuzione](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52617619861) ha evidenziato che Pedalboard su Windows richiede il file del modulo x64 contenuto nella cartella VST3. Corretto il percorso nello script, la [verifica finale](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52618811704) sul commit [`1cb8941`](https://github.com/ImHisako/Parallax-Pseudo-Stereo/commit/1cb8941649e6188a691ae5e8f81a88bc5446e519) ha superato tutti i job.

[Pacchetto Windows x64 Release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52618811704/artifacts/18186890943) · [Pacchetto Debug](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52618811704/artifacts/18186706042)

| Ambiente | Risultato |
| --- | --- |
| [Windows Debug](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52618811704/job/162827723029) | 11/11 test CTest, inclusa la DLL VST2 in un host indipendente. |
| [Windows Release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52618811704/job/162827722543) | 11/11 test CTest. Pedalboard ha caricato il modulo VST3, elaborato audio a tre frequenze e ripristinato lo stato su una seconda istanza. |
| [Ubuntu Release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52618811704/job/162827723139) | 10/10 test CTest. Ardour 8, unica DAW di riferimento per questa fase, ha verificato preset, automazione durante la riproduzione, salvataggio, chiusura e riapertura del progetto. |

Il test di stabilità su ciascun runner Release ha elaborato 2 ore di audio offline a 48 kHz, pari a 345.600.000 campioni per canale in 1.583.998 blocchi. Con editor chiuso e senza BPM, 6.646 secondi con effetto attivo e 554 in bypass. Errore massimo sul Mid di 7,45e-9, picco assoluto di 0,220258 e salto massimo di 0,0233861. Il rapporto Windows è incluso in `Profile/soak.txt`. Verificati anche il reset senza code e la protezione dai valori subnormali, non finiti o estremi.

Con 20 istanze JUCE a 48 kHz e 128 campioni, il p99 per chiamata è stato di 25,60 µs su Windows Server 2025 (AMD EPYC 9V45) e 26,09 µs su Ubuntu 24.04 (AMD EPYC 9V74), senza gruppi oltre il tempo disponibile. In Ardour 8 su backend Dummy silenzioso, con 20 VST3 e buffer da 1.024 campioni, il carico medio è stato del 14,62% e il picco del 17,54%.

Resta rinviato il monitoraggio fisico con il microfono, anche in Equalizer APO. Il test accelerato non misura gli xrun della scheda audio. Restano separati i limiti di copertura hardware e di prestazioni sul Ryzen descritti nella fase 11.

- [x] Test funzionale su ogni DAW target.
- [x] Test di automazione dei parametri.
- [x] Test di salvataggio e riapertura progetto.
- [x] Test di cambio sample rate.
- [x] Test di cambio buffer size.
- [x] Test mono, stereo e doppio mono.
- [x] Test di segnali estremi: silenzio, full scale, DC.
- [x] Test di denormal.
- [ ] Verificare in diretta la continuità del segnale con editor chiuso, cambi di parametri e bypass, anche senza sincronizzazione alla DAW.
- [x] Test di stabilità a lungo termine.
- [x] Test di compatibilità con plugin host diversi.
- [x] Correggere i bug critici.
- [x] Congelare le feature per la versione 1.0.

---

## Estensione richiesta dopo la fase 12 — Parallax Mic e Full Auto Pan

- [x] Integrare Full Auto Pan, Pan Depth e Reverse nel motore condiviso e nell'editor, mantenendo gli ID esistenti.
- [x] Aggiungere [Posizione fissa e Voice Pan](docs/editor-preset.md#posizione-della-voce) con Solo L, Centro e Solo R. Verificati in locale 16/16 test Release in WSL, incluse le rampe di 20 ms, la somma mono, le uscite multicanale, i preset precedenti e il ripristino dello stato. A 44,1, 48 e 96 kHz il canale escluso è a zero dopo la rampa. Nel render di voce a 48 kHz con guadagno di −6,1 dB, il massimo errore sul Mid è 2,98 × 10⁻⁸.
- [ ] Provare Posizione fissa dal vivo con microfono, DLL VST2 in Equalizer APO e ricevitore stereo.
- [x] Aggiungere Parallax Mic per Windows con ingresso mono a 48 kHz, destinazione stereo dedicata e avvio manuale.
- [x] Implementare il driver WaveRT Parallax Stereo Mic con coda stereo, silenzio in assenza di dati e invalidazione dopo stop.
- [x] Documentare [uso, livelli e limiti per Discord](docs/microfono.md).
- [x] Aggiungere **Disinstalla driver** e `ParallaxRemoveMic.exe` con anteprima e conferma, selezione di Parallax e nessuna rimozione forzata.
- [x] Verificare i filtri di rimozione con dati simulati, il confronto dell'INF generato con quattro varianti estranee (produttore, hardware, servizio e classe) e la scansione locale di Windows in sola lettura.
- [x] Verificare su [GitHub Actions](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52625548458) il pan completo, le migrazioni dei vecchi preset, la coda PCM, il programma di rimozione e i pacchetti Windows. Commit `f552768`, 15/15 test in Windows Debug e Release, 11/11 in Linux Release. Superate le prove VST2, VST3 con Full Auto Pan, Ardour e le due ore di segnale offline del processore.
- [x] Compilare il driver x64 e verificare INF e catalogo con [InfVerif e Inf2Cat su GitHub Actions](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52625548458/job/162850606072).
- [x] Verificare su [voce di esempio](docs/audio/voce-parallax-full-pan.wav) il ciclo destra → sinistra → destra attraverso DSP e coda PCM16. Su 312.000 frame a 48 kHz lo scarto massimo della media mono rispetto alla sorgente con il guadagno previsto è inferiore a mezzo passo PCM.
- [x] Aggiungere una sessione di sviluppo senza firma con identificativo separato, chiusura del dispositivo e pulizia del pacchetto su richiesta, senza modifiche alle protezioni di Windows.
- [x] Verificare con sette casi simulati la gestione della sessione, degli errori di avvio e della rimozione incompleta.
- [x] Verificare la [build temporanea x64 su GitHub Actions](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52629697963/job/162864613878). Il driver e i due eseguibili sono senza firma, il catalogo ha zero firmatari. Il controllo ha accettato il pacchetto integro e respinto la copia con INF alterato, senza installare nulla.
- [x] Ripetere i controlli locali su entrambi gli INF, temporaneo e originale. Il programma di rimozione riconosce i due modelli e respinge per ciascuno le varianti con produttore, hardware, servizio o classe diversi.
- [x] Verificare [tutte le build e i test del commit `28026d4`](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52629697963). Superati 16/16 test in Windows Debug, 16/16 in Windows Release e 12/12 in Linux Release. Confermati Full Auto Pan in VST3, la sessione Ardour e due ore di segnale offline in entrambe le build Release.
- [x] Aggiungere Bridge in Parallax Mic con invio mono su L e R a 48 kHz, senza effetti o guadagno locali, e conservare la modalità con effetti integrati. Il test `microphone_bridge` verifica il primo campione, i blocchi variabili, il livello e il ritorno al preset precedente.
- [x] Verificare in [Windows Debug](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52632129417/job/162872892134) il cambio modalità a microfono fermo, il segnale diretto e il percorso in tempo reale. Il test `bridge_vst2` ha inviato il blocco di Bridge alla DLL del pacchetto in un host di prova e ha confermato il ciclo destra → sinistra → destra, Pan Depth e bypass.
- [x] Documentare [come applicare Parallax una sola volta su Parallax Send in Equalizer APO](docs/microfono.md#bridge-per-equalizer-apo).
- [x] Compilare e testare Bridge e i pacchetti su [GitHub Actions, commit `2a3f83a`](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52632129417). Superati 18/18 test in Windows Debug, 18/18 in Windows Release e 13/13 in Linux Release. Confermati i test offline di due ore del processore, VST3, Ardour e le verifiche del pacchetto WaveRT. Usare `Mic/ParallaxMic.exe` e `VST2/Parallax.dll` dello stesso archivio Windows Release.
- [x] Verificare negli INF di [VB-CABLE](https://vb-audio.com/Cable/) Pack 43 e 46 i nomi di CABLE Input e CABLE Output e la presenza della porta separata CABLE In 16 Ch nel Pack 46.
- [x] Aggiungere VB-CABLE standard come alternativa al driver Parallax con effetti locali e in Bridge. I [test con porte simulate su Windows](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52636119849/job/162886181418) confermano la selezione delle porte, il blocco dei ritorni audio e la gestione del cavo scollegato.
- [x] Verificare localmente `MicRouting` con porte simulate e leggere gli endpoint Windows senza aprire flussi. Il Razer viene riconosciuto come ingresso mono e, con i due driver virtuali assenti, non viene scelta alcuna uscita fisica.
- [x] Documentare [i collegamenti con Discord ed Equalizer APO per entrambi i driver](docs/microfono.md#vb-cable-per-windows).
- [x] Compilare e testare la selezione di VB-CABLE su [GitHub Actions, commit `a8f1970`](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52636119849). Superati 19/19 test in Windows Debug, 19/19 in Windows Release e 14/14 in Linux Release. Confermati i test di Bridge con la DLL VST2, VST3, Ardour e le due ore di segnale offline in entrambe le build Release.
- [x] Verificare che Voicemeeter Banana esponga B1 e B2 come dispositivi di registrazione e distinguere questi ingressi dagli insert hardware A di Equalizer APO.
- [x] Aggiungere alla DLL VST2 l'esportazione dei filtri per B1 e B2 con le impostazioni correnti, senza aprire microfoni o processi esterni. Il test `voicemeeter_vst2` in [Windows Debug](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52640219904/job/162900024609) ha caricato i due profili nell'host di prova. A editor chiuso ha verificato il pan indipendente, il ripristino di Reverse su B2, la somma mono e il bypass a 44,1, 48 e 96 kHz.
- [x] Documentare [la configurazione dei bus B1/B2 e il funzionamento a editor chiuso](docs/voicemeeter.md), senza dipendenze da VB-CABLE o Parallax Mic.
- [x] Aggiungere i [profili B1/B2 per EqualizerAPO-XT](docs/voicemeeter.md#equalizerapo-xt) e la copia del filtro con il percorso della DLL caricata. Verificati in Windows x64 Release i percorsi con spazi e caratteri Unicode, lo stato identico ai profili classici e i due file con ConfigCheck 2.121. La prova in chiamata con XT resta da eseguire.
- [x] Compilare e testare il percorso VST2 a editor chiuso su [GitHub Actions, commit `a30d39b`](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52640219904). Superati 20/20 test in Windows Debug, 20/20 in Windows Release e 14/14 in Linux Release. Il [pacchetto Parallax-Voicemeeter-Banana-x64](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52640219904/artifacts/18195885311) contiene la sola `Parallax.dll` come binario, la licenza, i due profili e la guida.
- [x] Verificare in diretta Razer Seiren V2 Pro → Voicemeeter Banana → B1 → Equalizer APO con Parallax. A 48 kHz la misura su B1 ha mostrato una prevalenza alternata di circa 25 dB a destra e 24 dB a sinistra a due secondi di distanza. L’utente ha confermato il movimento in chiamata dopo la verifica di **Bypass System Audio Input Processing**. [Guida alla configurazione](README.md#voce-stereo-su-discord-con-voicemeeter-banana).
- [ ] Ripetere la prova dal vivo su B2, misurare la latenza dell’intero percorso e verificare la separazione L/R ricevuta in Discord a editor chiusi su entrambi i bus.
- [ ] Provare con VB-CABLE installato il percorso Razer → Parallax Mic → CABLE Input → CABLE Output → Discord, con effetti locali e in Bridge. Misurare latenza e separazione L/R.
- [ ] Confermare sul PC che Equalizer APO elabori Parallax Send, verificare gli effetti e il bypass della DLL durante una chiamata stereo.
- [ ] Provare in un laboratorio Windows compatibile il caricamento effettivo, la chiusura, la gestione di un'interruzione e la rimozione dei residui.
- [ ] Ottenere la firma Microsoft per il pacchetto del driver e verificarne l'installazione e rimozione in un ambiente Windows dedicato.
- [ ] Provare con il Razer Seiren V2 Pro e il client Discord stereo, misurare la latenza effettiva e verificare i due canali dall'altro capo della chiamata.

---

## Fase 13 — Packaging e distribuzione

- [x] Creare il [logo di Parallax](docs/brand/Parallax.png) e l'[icona senza scritta](docs/brand/Parallax-icon.png) nei colori dell'editor. Verificati i due PNG da 1.254 × 1.254 pixel con trasparenza.
- [x] Incorporare l'icona senza scritta nella barra dell'editor, a sinistra del nome Parallax. Le finestre condividono due miniature per evitare di decodificare il PNG a ogni ridisegno. Verificate le anteprime JUCE in locale su Linux a 832, 1.040 e 1.664 pixel di larghezza.
- [ ] Completare l'identità visiva.
- [ ] Scrivere il manuale utente.
- [ ] Preparare installer Windows.
- [ ] Firmare i binari.
- [ ] Preparare le build VST3, AU, AAX e CLAP.
- [x] Preparare il [changelog di Parallax 1.0.0](CHANGELOG.md) e la [guida rapida per Windows x64](docs/inizia.md) inclusa nei due ZIP.
- [x] Verificare con file di prova la struttura dei due archivi, i checksum e il rifiuto di pacchetti incompleti se mancano il profilo B2 o il modulo VST3.
- [x] Verificare [la build 1.0.0 su GitHub Actions](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52651987279). Superati 20/20 test Windows Debug, 20/20 Windows Release e 14/14 Linux Release, le prove VST2 e VST3, Ardour e le due ore di segnale offline in entrambe le configurazioni Release.
- [x] Pubblicare [Parallax 1.0.0](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/v1.0.0) sul commit `2d42cb8` di main tramite il [workflow di release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52653218577). Scaricati e verificati i due ZIP Windows x64, i checksum SHA-256, l’architettura dei binari e la corrispondenza della DLL e dei profili B1/B2. Distribuzione portatile senza firma, con driver sperimentale escluso.
- [x] Verificare [la build 1.1.0 su GitHub Actions](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52794449505). Superati 22 test su 22 in Windows x64 Debug, 22 su 22 in Release e 16 su 16 in Linux Release. Su Windows Server 2025 con AMD EPYC 9V74, a 48 kHz e 128 campioni, con 20 istanze JUCE ed editor chiuso, il p99 per istanza è stato dello 0,746% in 8D e dello 0,859% in Ambisonics. Nessun gruppo fuori tempo nella prova offline.
- [x] Pubblicare [Parallax 1.1.0](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/v1.1.0) dal commit `42f4709` con il [workflow di release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52796046392). Verificati entrambi gli ZIP scaricati, gli SHA-256, l'architettura x64 e la corrispondenza della DLL e dei profili B1/B2.
- [x] Pubblicare separatamente [Parallax Stereo Mic 0.8.0](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/driver-v0.8.0) come pre-release sperimentale senza firma sullo stesso commit. Il [workflow di pubblicazione](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52796986515) ha uniformato il nome del catalogo generato su Windows. Verificati lo SHA-256 dello ZIP scaricato, la versione INF `0.8.0.0`, i binari x64 e i digest di SYS, INF e CAT incorporati nel gestore. Restano da provare installazione, acquisizione e rimozione in laboratorio.
- [ ] Pianificare il lancio.
- [ ] Pianificare la roadmap 1.1.

---

## Fase 14 — Roadmap next-gen

Nella [build Windows x64 del commit 5787905](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52781275370/job/163370543571) sono passati 21 test in Debug e 21 in Release. Su runner windows-2025 con AMD EPYC 7763, 48 kHz, 128 campioni ed editor chiuso, il p99 per istanza JUCE su 20 istanze è stato di 26,3 µs in 8D (0,986%) e 31,0 µs in Ambisonics (1,163%). Il p99 complessivo è stato di 481,9 e 399,7 µs rispettivamente. Nessun gruppo oltre i 2,667 ms nei 22.500 blocchi per modalità. Il VST3 in Pedalboard ha riportato 0 campioni di latenza. Le prove locali sul Ryzen riportate nella guida hanno avuto alcuni sforamenti.

Su Windows Release la prova di 128 aperture e selezioni, partendo da Personalizzato, ha misurato una mediana di 18,6 µs e un p99 di 53,9 µs fino all'applicazione dei parametri. Il test esclude il ridisegno. In WSL sono riuscite anche 24 selezioni con eventi del mouse simulati a 40 ms di distanza alle larghezze di 832, 1.040 e 1.664 pixel.

- [x] Integrare nella versione di sviluppo 1.1 il posizionamento 3D con HRTF parametrica e le orbite 4D e 8D. [Guida e verifiche offline](docs/spaziale.md).
- [x] Implementare e provare nel processore JUCE la codifica e decodifica AmbiX del primo ordine e il monitoraggio binaurale su bus stereo.
- [ ] Verificare bus AmbiX e automazione in DAW, ascolto in cuffia e microfono dal vivo con editor aperto e chiuso.
- [x] Rientrare nel budget CPU del 2% per chiamata al 99° percentile con 20 istanze di 8D e Ambisonics nella [prova JUCE offline](docs/spaziale.md).
- [ ] Verificare 20 istanze senza interruzioni in diretta.
- [x] Integrare un modello neurale per la generazione parametric stereo. [Rete locale a due bande con pesi addestrati su descrittori sintetici](Study/train_stereo.py).
- [x] Implementare il transient-preserving decorrelator. Verificata la protezione prima e dopo gli all-pass con un impulso.
- [x] Implementare il reference matching. Acquisizione Side/Mid globale e bilanciamento delle due bande con Reference Tilt.
- [x] Implementare l'uscita immersiva 5.1 e il bed PCM 7.1.2 per Dolby Atmos Renderer. Testati i layout JUCE, le altezze, la mandata LFE e il bypass a 44,1, 48 e 96 kHz.
- [x] Implementare il controllo via MIDI. Porta esterna selezionabile, CC e Program Change provati con messaggi simulati.
- [x] Implementare il controllo via OSC. Verificato un messaggio UDP su loopback a editor chiuso.
- [x] Implementare la modalità live performance come estensione del motore real-time della versione 1.0. Quattro scene e percorso a inviluppi senza FFT audio.
- [x] Implementare il cloud preset sync tramite cartella replicata dal client cloud. Verificati due processori sulla stessa cartella locale e il recupero da XML non valido.
- [x] Implementare l'analisi adattiva della sorgente. Verificata la regolazione di Auto per banda.
- [x] Implementare la riduzione automatica degli artefatti. Con Artifact Guard l'energia della coda laterale sul test di impulso è il 6,35% del valore senza protezione.
- [x] Aggiungere la [Scena 3D interattiva](docs/scena-3d.md) per cuffie. Verificati trascinamento, annullamento, sei traiettorie e interfaccia italiana e inglese.
- [x] Implementare Voice Object Engine con interruttore indipendente. Verificati i ritardi delle tre copie, il richiamo del preset e la somma mono.
- [x] Rendere il movimento controllato dalla voce attivabile e disattivabile anche con Voce 3D e copie spente. Verificate risposta a tono e brillantezza, uscita laterale e cessazione della modulazione.
- [x] Integrare la protezione adattiva in tre bande. Verificati attenuazione del Side e limiti di picco sui campioni.
- [x] Aggiungere [sei rotazioni della voce principale](docs/scena-3d.md#rotazione-della-voce-principale) con velocità, accelerazione, verso e numero di giri. Verificati l'arco breve a ±179°, il passaggio originale, il riavvio, i due versi, i cambi di modalità e la migrazione da stato 8 e preset 6.
- [x] Correggere Bass Mono sui [segnali misti nelle modalità spaziali](docs/scena-3d.md#build-di-sviluppo-con-rotazioni-e-calibrazione). Con 60 Hz e 1 kHz il valore peggiore fra quattro percorsi e quattro frequenze di campionamento è −40,38 dB nella banda 50–70 Hz rispetto al centro a 60 Hz.
- [x] Ripristinare Larghezza, Bassi mono e protezioni quando la scena sostituisce Full Auto Pan. Provati i tre interruttori della scena e il caso della sola Protezione adattiva.
- [x] Aggiungere [Voice Calibration](docs/editor-preset.md#calibrazione-vocale) con suggerimenti locali dopo quattro secondi. Verificati silenzio, DC, sovraccarico, due spettri diversi, analisi a editor chiuso, audio invariato prima della conferma, applicazione in Stereo e in Scena 3D e annullamento.
- [x] Integrare [Multi-Voice Spatial Engine](docs/scena-3d.md#multi-voice-spatial-engine) con otto modalità, fino a otto copie, regolazioni per sorgente e mappa animata. Verificati percorsi, ritardo della copia H, somma mono, rampe, ripristino A–C, stato 9 e preset 7 in ingresso, nuovo stato 10 e preset 8.
- [x] Ottimizzare [Multi-Voice con otto copie e venti istanze](docs/scena-3d.md#multi-voice-ottimizzato-su-windows-x64). Nel profilo JUCE Release a 48 kHz e 128 campioni su Ryzen 5 3600X, p99 per istanza di 51,9 µs (1,946%) con scheduling predefinito. Il confronto del DSP su 960.000 coppie L/R è identico bit per bit. In Windows x64 superati 22 test su 22 e la prova esterna del VST3 con la copia H isolata.
- [ ] Provare le otto modalità con microfono in cuffia e in DAW su Windows. Verificare trasmissione stereo e continuità con venti istanze e otto copie. Nella misura offline con scheduling predefinito 13 gruppi su 22.500 hanno superato la scadenza.
- [ ] Provare con microfono in cuffia le sei rotazioni e i suggerimenti su più voci. Verificare anche la direzione nei medio-bassi, i cambi di verso e la continuità con 20 istanze in DAW su Windows.
- [x] Ottimizzare il decorrelatore SSE2 con alternativa scalare e misurare la scena completa con 20 istanze. Confrontati 384.000 campioni stereo con la 1.2.0 a scena spenta.
- [x] Portare la scena completa entro il 2% al p99 per istanza e verificare l'assenza di blocchi fuori tempo con 20 istanze del processore JUCE Windows x64. Nel [job Release su AMD EPYC 9V74](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52855017612/job/163621937941) il p99 è 1,496% e tutti i 22.500 gruppi rientrano nella scadenza.
- [ ] Ripetere la misura del plugin su Windows x64 con il Ryzen 5 3600X di riferimento in DAW. Il solo DSP nativo è entro il budget nelle tre prove, con alcuni gruppi fuori tempo. JUCE in WSL supera il 2% al p99.
- [ ] Provare in DAW e in cuffia con microfono dal vivo la posizione, le copie e le transizioni del movimento vocale, anche a editor chiuso.
- [ ] Verificare su DAW e diffusori fisici il bed nel Dolby Atmos Renderer. Oggetti, metadati e master Atmos richiedono strumenti esterni.
- [ ] Provare con un controller MIDI fisico e una cartella cloud replicata fra due computer.
- [ ] Ascoltare a livelli confrontabili il modello e le protezioni su registrazioni reali di voce, chitarra, pad e batteria.

La [guida Live / I/O](docs/live.md) descrive i percorsi e i limiti del [commit 8afd42e](https://github.com/ImHisako/Parallax-Pseudo-Stereo/commit/8afd42e2a07346e692f0cc7ba36fa36ec29f0e64). In WSL sono passati tutti i 16 test Release. Su Ryzen 5 3600X, 48 kHz, 128 campioni e 20 istanze JUCE, il p99 per istanza con Neural Stereo, Artifact Guard e Auto è stato 1,55%. Con Live Mode è stato 1,79%. Nessun gruppo fuori tempo. I render offline di voce, chitarra e pad a 48 kHz hanno conservato il Mid entro 1,5 × 10⁻⁸ a guadagno unitario. Sulla voce il rapporto Side/Mid è passato da −17,20 dB con Init a −22,43 dB con Neural Stereo e a −28,78 dB aggiungendo Auto e Artifact Guard.

---

## Misure della fase 14 su GitHub Actions

La [build del commit 8afd42e](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52791838983) ha superato i quattro job. Passati 22 test su 22 in Windows x64 Debug e Release, 16 su 16 su Ubuntu e le verifiche di Pedalboard e Ardour. La prova di stabilità ha elaborato 7.200 secondi di segnale offline. Il VST3 ha dichiarato zero campioni di latenza.

Su windows-2025 con Intel Xeon Platinum 8573C, JUCE Release, 48 kHz, 128 campioni ed editor chiuso, il p99 per istanza su 20 processori è stato 1,046% in 8D, 1,088% in Ambisonics, 1,556% in Neural Stereo con Auto e Artifact Guard e 1,421% aggiungendo Live Mode. Un gruppo su 22.500 ha superato i 2,667 ms in Live Mode, con durata massima di 4,350 ms. Nessuno nelle altre tre configurazioni. Restano aperte le verifiche di continuità in diretta.

## Checklist finale prima del rilascio

- [ ] Il plugin suona bene su voce, chitarra, synth e batteria.
- [ ] La somma mono è stabile e senza cancellazioni evidenti.
- [ ] Il basso resta centrato.
- [ ] Non ci sono click durante il movimento.
- [ ] La CPU è sotto controllo.
- [ ] I preset sono coerenti.
- [ ] Il manuale è chiaro.
- [ ] L'installer funziona su sistemi puliti.
- [ ] Il lancio è pianificato.

---

## Note tecniche rapide

- La pseudo-stereofonia non ricostruisce una vera immagine spaziale: crea decorrelazione percepita.
- Il delay Haas è economico ma rischioso in mono.
- Gli all-pass mantengono piatta l'ampiezza e sono più sicuri.
- La separazione transienti/tonale evita lo smearing.
- Il controllo adattivo della correlazione è obbligatorio per un prodotto moderno.
- La versione 1.0 deve essere semplice e solida, non piena di feature.

---

## Riferimenti utili

- Zynaptiq WIDE — elaborazione spettrale e resintesi per mono-to-stereo.
- Polyverse Wider — pseudo-stereo mono-compatibile.
- Brainworx bx_stereomaker — upmix mid/side.
- JUCE 8 — framework per plugin audio.
- Parametric Stereo Generation — approccio neurale al mono-to-stereo.
