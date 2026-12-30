# Fase 11 · Misure di Parallax 0.6.0

## Protocollo

Le prove usano il [profilo riproducibile](../ottimizzazione.md) di Parallax. Il preset Synth Pad mantiene attivi il movimento e l'analisi con l'editor chiuso. I blocchi da 128 campioni a 48 kHz concedono 2.666,67 µs all'intero gruppo. Il limite per una chiamata al 99° percentile è il 2% del blocco, cioè 53,33 µs.

Ogni misura attiva copre 10 secondi di riscaldamento e 60 secondi di segnale sintetico offline, con 22.500 blocchi per istanza. Con 20 istanze si ottengono 450.000 chiamate sullo stesso thread. Il bypass usa 1 secondo di riscaldamento e 5 secondi di misura, pari a 1.875 blocchi per istanza. I tempi includono le eventuali sospensioni del thread da parte del sistema. Le colonne con i tempi sono in microsecondi. Gli sforamenti contano i gruppi che superano il tempo disponibile per blocco. Servirà una prova con dispositivo fisico per misurare le interruzioni udibili.

## Confronto del solo DSP sul Ryzen 5 3600X

Windows 11 Pro x64, build 26300. Il confronto esclude il processore JUCE e l'host. Lo stesso [programma](../../Tests/Profile.cpp) è stato compilato con GCC 15.2.0 e le opzioni `-std=c++17 -O3 -march=x86-64 -DNDEBUG -DPARALLAX_CORE_ONLY=1` contro il DSP della 0.5.0 (`72b1381`) e quello della 0.6.0 (`8472a23`). Due ripetizioni alternate, nello stesso ordine per entrambe. Il carico degli altri processi è variabile.

| Versione e prova | Istanze | Mediana | p99 | p99 % blocco | p99 gruppo | Max gruppo | Sforamenti |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0.5 A | 1 | 41,4 | 302,2 | 11,333 | 302,2 | 3.294,4 | 1 |
| 0.6 A | 1 | 25,5 | 133,3 | 4,999 | 133,3 | 1.452,5 | 0 |
| 0.5 B | 1 | 35,5 | 129,5 | 4,856 | 129,5 | 493,7 | 0 |
| 0.6 B | 1 | 19,9 | 77,5 | 2,906 | 77,5 | 491,8 | 0 |
| 0.5 A | 20 | 38,5 | 163,8 | 6,143 | 1.895,3 | 22.793,3 | 89 |
| 0.6 A | 20 | 20,6 | 86,7 | 3,251 | 994,9 | 4.204,5 | 1 |
| 0.5 B | 20 | 36,6 | 128,7 | 4,826 | 1.445,9 | 6.684,4 | 22 |
| 0.6 B | 20 | 20,5 | 87,4 | 3,278 | 1.015,8 | 3.204,9 | 6 |
| 0.5 A in bypass | 20 | 36,3 | 120,1 | 4,504 | 1.356,2 | 2.673,9 | 1 |
| 0.6 A in bypass | 20 | 2,0 | 4,8 | 0,180 | 145,9 | 372,9 | 0 |
| 0.5 B in bypass | 20 | 36,7 | 138,9 | 5,209 | 1.429,7 | 3.972,7 | 1 |
| 0.6 B in bypass | 20 | 2,0 | 4,9 | 0,184 | 164,8 | 340,4 | 0 |

Con 20 istanze attive la mediana per chiamata scende del 46,5% nella prima coppia e del 44,0% nella seconda. In bypass la riduzione è circa il 94,5%. Il p99 per istanza attiva rimane sopra l'obiettivo in tutte e quattro le misure della 0.6. In una prova aggiuntiva con il solo processo di misura assegnato alla CPU logica 8 il p99 è 100,7 µs con una istanza e 83,3 µs con venti. Sono stati osservati 23 gruppi fuori tempo su 22.500 con venti istanze. L'affinità fissa non ha risolto il problema.

## Verifica del segnale

[Render](../../Tests/Render.cpp) del DSP in virgola mobile, impostazioni iniziali, sorgente mono PCM16 a 48 kHz. La differenza fra versioni considera entrambi i canali. L'errore sul Mid è il massimo di `abs((L + R) / 2 - ingresso)`. I file sono rimasti locali.

| Sorgente | Campioni | Differenza max 0.5 → 0.6 | Errore max Mid | Picco dBFS | Correlazione L/R |
| --- | ---: | ---: | ---: | ---: | ---: |
| Voce | 312.000 | 5,96e-8 | 1,49e-8 | -4,0967 | 0,96256 |
| Chitarra | 384.000 | 2,98e-8 | 1,49e-8 | -4,9588 | 0,97467 |
| Synth pad | 432.000 | 2,98e-8 | 7,45e-9 | -10,7199 | 0,93817 |

Tutti i campioni sono finiti. In questi render il picco rimane sotto 0 dBFS e l'errore sul Mid rimane sotto 1e-6.

## Processore JUCE in GitHub Actions

[Build 52614562429](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52614562429) del commit [8472a23](https://github.com/ImHisako/Parallax-Pseudo-Stereo/commit/8472a23191ce7652012d3454ba3795f4d5e0a976). Le misure usano la configurazione Release. Il profilo chiama direttamente il processore JUCE. Ogni istanza riceve il proprio buffer con due toni e rumore. I runner condivisi e i compilatori differiscono dalla macchina di riferimento.

[Ubuntu 24.04](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52614562429/job/162813145513) · Intel Xeon 6975P-C · Clang.

| Istanze | Mediana | p99 | p99 % blocco | p99 gruppo | Max gruppo | Sforamenti |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 13,720 | 21,022 | 0,788 | 21,022 | 39,087 | 0 |
| 20 | 13,749 | 20,779 | 0,779 | 292,743 | 445,906 | 0 |
| 20 in bypass | 1,418 | 1,517 | 0,057 | 36,267 | 40,669 | 0 |

[Windows Server 2025 x64](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52614562429/job/162813146098) · Intel Xeon Platinum 8573C · Visual Studio. JUCE riporta la stringa `Windows 11` sul runner `windows-2025`. Per la copertura si considera la piattaforma del runner.

| Istanze | Mediana | p99 | p99 % blocco | p99 gruppo | Max gruppo | Sforamenti |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 18,600 | 34,900 | 1,309 | 34,900 | 242,400 | 0 |
| 20 | 18,700 | 36,100 | 1,354 | 544,600 | 757,400 | 0 |
| 20 in bypass | 2,800 | 4,500 | 0,169 | 86,400 | 91,900 | 0 |

Il p99 sul processore JUCE è entro il 2% su entrambi i runner. Per accertare il rispetto del limite sul Ryzen occorre ancora ripetere la misura con `Profile/ParallaxProfile.exe` dell'[archivio Release](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52614562429/artifacts/18183892728) sulla macchina di riferimento.

## Sessione con venti VST3 in Ardour

Ardour 8 su Ubuntu 24.04, stesso Xeon. La [prova di sessione](../../Tests/ArdourProfile.lua) ha caricato 20 VST3 Release sul master con backend Dummy a 48 kHz e buffer di 1.024 campioni. Dopo 10 secondi di riscaldamento, 240 letture a intervalli di 250 ms hanno dato un carico DSP del motore pari a **11,852% in media e 13,651% di picco**. Il trasporto è avanzato di 2.869.248 campioni.

La sessione ha ingresso silenzioso e include il lavoro della DAW. Il motore salta la FFT su finestre nulle. Il profilo a 128 campioni con segnale sintetico qui sopra misura il costo dell'elaborazione attiva. In una seconda sessione la CI ha verificato automazione, preset e ripristino dello stato VST3.

## Latenza e controlli in tempo reale

La build ha superato i tre job di GitHub Actions, compreso [Windows Debug](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52614562429/job/162813146041). Il [test del callback](../../Tests/RealtimeTests.cpp) conferma la latenza dichiarata di 0 campioni. L'impulso sul Mid coincide con l'ingresso in 1→2 e 2→2 a 44,1, 48 e 96 kHz con buffer da 1, 31, 128, 512 e 2.048 campioni. I controlli sulla DLL VST2 indicano anch'essi latenza zero. I driver e il dispositivo fisico restano fuori dalla misura.

Nelle chiamate sorvegliate le intercettazioni di allocazioni e rilasci C++ sono rimaste a zero. Su Linux i controlli hanno riguardato anche le funzioni C e i lock POSIX collegati al test. Restano esterni i lock interni alle librerie dinamiche e agli host. Le FFT SSE2 e scalare concordano con la DFT di riferimento alle tolleranze del [test numerico](../../Tests/FourierTests.cpp). Sotto QEMU il modello Core 2 Conroe ha superato i test delle due FFT e del motore adattivo.

## Prove da completare

La compatibilità delle istruzioni in emulazione va affiancata a misure su CPU fisiche datate. Resta da provare il plugin completo sulle edizioni desktop Windows 10 e 11. Su Windows 11 Pro è stato eseguito il confronto del solo DSP. Apple Silicon resta rinviato insieme a macOS. Il monitoraggio dal vivo con Equalizer APO è rinviato su richiesta.
