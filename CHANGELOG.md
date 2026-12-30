# Parallax 1.1.0 · In sviluppo

**Live / I/O** aggiunge Neural Stereo, Artifact Guard, Live Mode, quattro scene, comandi MIDI e OSC locali e sincronizzazione tramite cartella cloud. Reference Match acquisisce anche il bilanciamento stereo per banda. I bus 5.1 e 7.1.2 consentono il posizionamento su diffusori, con LFE opzionale.

Il selettore **Spatial Mode** aggiunge il posizionamento binaurale 3D, le orbite 4D e 8D e l'ascolto Ambisonics con HRTF parametrica. Gli host che negoziano bus AmbiX del primo ordine possono anche codificare e decodificare quattro canali. Le sessioni della 1.0 e i preset XML precedenti si aprono in Stereo.

# Parallax 1.0.0

Prima release per **Windows x64**. Parallax trasforma un ingresso mono in pseudo-stereo in tempo reale. Con **Full Auto Pan** la voce può spostarsi completamente da un lato all’altro anche a editor chiuso.

## Quale archivio scaricare

| Archivio | Contenuto |
| --- | --- |
| `Parallax-1.0.0-Voicemeeter-x64.zip` | DLL VST2 per Equalizer APO, profili B1 e B2 e guida. Per Discord con Voicemeeter Banana basta questo archivio. |
| `Parallax-1.0.0-Windows-x64.zip` | Tutto il pacchetto Voicemeeter, VST3, Standalone e Parallax Mic con effetti locali o Bridge per VB-CABLE. |

Estrai lo ZIP e apri `LEGGIMI.md`. Puoi verificare i download con `SHA256SUMS.txt`.

## Funzioni principali

- Controlli di larghezza, movimento, velocità, direzione e profondità del pan.
- Protezione dei bassi e dei transienti, controllo della correlazione e ascolto mono.
- Sette preset di fabbrica, confronto A/B, curva di movimento disegnabile e salvataggio dei parametri.
- Profili Equalizer APO per Voicemeeter Banana e modalità Bridge di Parallax Mic per VB-CABLE.

## Compatibilità e limiti

Per Discord serve un client che trasmetta la voce in stereo. Disattiva **Bypass System Audio Input Processing** sul client che invia la voce. La [guida a B1 e B2](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.0.0/docs/voicemeeter.md) descrive il collegamento. Il movimento è stato confermato in chiamata su B1. B2 è stato provato in un host VST2 di test.

Distribuzione portatile, con binari senza firma digitale. Il driver sperimentale Parallax, Voicemeeter, VB-CABLE ed Equalizer APO sono esclusi dagli ZIP. La versione 1.0.0 distribuisce i binari per Windows x64. La latenza totale dipende anche da dispositivi, buffer e applicazioni.

[Guida rapida](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.0.0/docs/inizia.md) · [Codice sorgente](https://github.com/ImHisako/Parallax-Pseudo-Stereo/tree/v1.0.0) · [Compilazione e test](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.0.0/docs/build.md)
