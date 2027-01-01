# Parallax per Windows x64

Con l'ingranaggio **IT / EN** in alto a destra puoi passare dall'italiano all'inglese. La lingua resta memorizzata per le aperture successive.

Per fermare la voce su un lato, premi **Solo L** o **Solo R** in **Spazio e uscita**. Premi **Centro** per sentirla su entrambi i lati o trascina il punto per regolare la posizione. Per tornare al movimento precedente disattiva **Posizione fissa**. Il percorso fino all'ascoltatore deve essere stereo.

Premi **Live / I/O** a destra per mostrare i [controlli avanzati, le scene e le connessioni](live.md). Premi **Misuratori** per tornare alla vista iniziale.

Estrai tutto lo ZIP in una cartella. Se aggiorni una versione precedente, chiudi le applicazioni che usano il plugin e conserva una copia della vecchia versione. Scegli un solo percorso per elaborare la voce.

## Scena 3D

Apri [Scena 3D](scena-3d.md) accanto a **Live / I/O**. Disattiva **Posizione fissa** e usa le cuffie. Attiva **Movimento vocale** per controllare la voce con il parlato. Un secondo clic ferma la modulazione senza modificare gli altri interruttori. Attiva **Voice Object Engine** per aggiungere le copie A, B e C. Con **Protezione adattiva** limiti gli eccessi laterali in tre bande.

Per sentire la voce da quattro direzioni, apri **Scena 3D → Multi-Voice** e scegli **Quad Orbit**. Per otto copie prova **Chaos** e imposta il numero di copie a otto. Seleziona **Spento** per tornare alla scena precedente. Per far girare la sola voce principale, attiva **Voce 3D** e scegli **Rotazione → Orbita infinita**.

In **Assistente → Calibra voce** premi **Avvia analisi** e parla per quattro secondi. Leggi i suggerimenti per larghezza, movimento e protezioni. Premi **Applica suggerimenti** per usarli.

## Audio in cuffia dalla versione 1.1

Nel pannello centrale seleziona **Spatial Mode**. Con **3D Binaural** posizioni la voce usando Azimuth ed Elevation. **4D Orbit** gira a quota fissa e **8D Orbit** varia anche l'altezza con Depth. Prova Rate a 0,25 Hz per un giro ogni quattro secondi. **Ambisonics** su uscita stereo riproduce la scena in cuffia. Per ascoltare di nuovo Full Auto Pan torna a **Stereo**.

## Voicemeeter Banana ed Equalizer APO

Nell’archivio Voicemeeter la DLL e la cartella `Voicemeeter` sono nella radice. Nell’archivio completo sono dentro `VST2`.

1. In Banana seleziona il microfono in **Stereo Input 1**. Attiva **Mono** e **B1** sulla sua striscia, disattiva B1 su tutte le altre e lascia **Mono** spento sul master B1. Per lasciare a Windows l’audio del PC puoi usare Banana recente con **Hardware Out → A1** vuoto.
2. Nel Device Selector di Equalizer APO attiva **Voicemeeter Out B1** sotto **Capture devices**. Verifica che il dispositivo di registrazione abbia due canali a 48 kHz. Riavvia se richiesto.
3. Copia `Parallax.dll` in `C:\Program Files\EqualizerAPO\VSTPlugins`. Per Equalizer APO copia `Voicemeeter\Parallax-B1.txt` in `C:\Program Files\EqualizerAPO\config`. Per **EqualizerAPO-XT** copia invece `Voicemeeter\XT\Parallax-B1.txt` in `%LOCALAPPDATA%\EqualizerAPO-XT\config`. Se hai personalizzato il profilo, conserva una copia e modifica solo il percorso della DLL dopo `Library`.
4. Inserisci `Include: Parallax-B1.txt` all’inizio di `config.txt`, prima di ogni filtro `Device:`. Salva. Il profilo carica la DLL e attiva Full Auto Pan.
5. In Discord scegli **Voicemeeter Out B1** come ingresso e le cuffie come uscita. Disattiva **Bypass System Audio Input Processing** nelle impostazioni vocali avanzate e rientra in chiamata. Il client deve trasmettere la voce in stereo.
6. Lascia Banana attivo. Chiudi gli editor e parla per otto secondi. Chi ascolta in cuffia dovrebbe sentire la voce andare da destra a sinistra e tornare a destra ogni quattro secondi. Per fermare il movimento, disattiva Full Auto Pan nel filtro e salva.

Per B2 usa il profilo e il dispositivo corrispondenti. La guida `Voicemeeter\README.md` descrive come esportare le regolazioni dalla DLL per ciascuna versione di Equalizer APO.

## Altri percorsi nell’archivio completo

- **VST3** — Copia l’intera cartella `VST3\Parallax.vst3` in `C:\Program Files\Common Files\VST3`. Ripeti la scansione nella DAW e inserisci Parallax su una traccia con uscita stereo.
- **Standalone** — Avvia `Standalone\Parallax.exe`. Nelle impostazioni audio scegli l’ingresso e le cuffie stereo. Inizia a volume basso per evitare il ritorno del microfono.
- **Parallax Mic** — Per VB-CABLE apri `Mic\ParallaxMic.exe`, scegli il microfono e VB-CABLE. Usa gli effetti locali oppure Bridge per gli effetti su CABLE Input. In Discord seleziona CABLE Output. Segui `Mic\microfono.md` per i dettagli.

Per tornare alla situazione precedente rimuovi il comando Include aggiunto, salva la configurazione e chiudi gli host prima di rimuovere i file che hai copiato.

## Sorgenti e licenze

I binari sono privi di firma digitale. Questi percorsi non richiedono il driver sperimentale o la modalità test di Windows. Le licenze sono in `LICENSE`, `licenses` e accanto alla DLL VST2.

[Sorgenti e dipendenze della versione 1.0.0](https://github.com/ImHisako/Parallax-Pseudo-Stereo/tree/v1.0.0) · [Editor e preset](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.0.0/docs/editor-preset.md) · [Parametri](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/v1.0.0/docs/parametri.md)
