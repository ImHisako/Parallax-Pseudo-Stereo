# Parallax Mic e Full Auto Pan

**Disponibilità** · Il controllo Full Auto Pan è incluso in VST2, VST3, Standalone e Parallax Mic. Per vedere un nuovo ingresso in Windows serve anche il driver Parallax Stereo Mic. L'archivio `TEMPORARY-UNSIGNED` permette una prova in un ambiente Windows di sviluppo che ammetta già driver senza firma. Non installarlo sul PC d'uso quotidiano. La validazione del flusso su hardware e in chiamata è ancora da effettuare.

## Sessione temporanea

In laboratorio estrai tutto l'archivio del driver. Avvia `ParallaxMicDev.exe`, leggi la conferma e attendi l'avvio del dispositivo. Se Windows lo rifiuta, la sessione si ferma. Lascia aperta la finestra durante l'uso. Al termine ferma il microfono, chiudi le app audio e premi **OK** nella finestra della sessione. Controlla il messaggio di rimozione. In caso di interruzione possono rimanere residui nel Driver Store da rimuovere con `ParallaxRemoveMic.exe`. Il programma non cambia le protezioni di Windows. Le istruzioni complete sono nel README allegato al driver.

## Bridge per Equalizer APO

Usa Bridge se vuoi regolare gli effetti dalla DLL VST2 in Equalizer APO. Il percorso previsto è **microfono fisico → Parallax Mic in Bridge → Parallax Send con Equalizer APO e Parallax.dll → Parallax Stereo Mic → Discord**. Il driver virtuale deve essere attivo. L'app parte sempre con microfono spento ed effetti locali selezionati.

1. In Parallax Mic scegli il microfono fisico a 48 kHz. A microfono fermo seleziona **Bridge per Equalizer APO**. I controlli locali scompaiono e le loro impostazioni restano disponibili se torni a **Effetti in Parallax Mic** nella stessa sessione.
2. Nel selettore dispositivi di Equalizer APO verifica che l'APO sia attivo sull'uscita di riproduzione **Parallax Send**. Usa il nome dell'uscita mostrato da Parallax Mic, che Windows può localizzare. Nell'editor limita il filtro a quella singola uscita con [Device](https://sourceforge.net/p/equalizerapo/wiki/Configuration%20reference/). Evita di applicare la stessa DLL anche al microfono fisico o all'ingresso virtuale.
3. Aggiungi un solo filtro VST con `VST2/Parallax.dll` x64. Per il movimento completo della voce, nel plugin imposta **Output Gain −6,1 dB**, **Full Auto Pan** attivo, **Mix** e **Pan Depth** al 100%, **Shape** su Sine, **Rate** libero a 0,25 Hz e **Mono Check** spento. Applica le modifiche in Equalizer APO. Per usare i normali controlli di ampiezza e movimento disattiva Full Auto Pan.
4. Premi **Avvia microfono** e lascia Parallax Mic aperto, anche ridotto a icona. In Discord scegli **Parallax Stereo Mic** come ingresso e le cuffie come uscita. I due indicatori di Bridge misurano il segnale prima degli effetti e devono muoversi insieme. Per cambiare modalità premi **Ferma microfono**.

Il primo canale fisico viene copiato a 0 dB su L e R, senza passare dal processore locale. I campioni oltre il fondo scala vengono limitati a ±1, quelli non finiti o denormalizzati vengono azzerati. Bridge non aggiunge buffer o ritardo. Il guadagno del preset voce, il pan e il limitatore del plugin locale sono esclusi. Le impostazioni del VST2 rimangono indipendenti.

**Verifica in ascolto** · Concorda una prova in cuffia. Con il filtro VST escluso la voce deve restare al centro. Con il filtro attivo deve passare da destra a sinistra e tornare a destra in quattro secondi. Se non cambia, controlla il dispositivo selezionato e la configurazione dell'APO. In Bridge l'app trasmette anche quando il filtro manca o è in bypass. L'app non può confermare che l'APO sia attivo. Dopo aver ricreato il dispositivo temporaneo ricontrolla l'associazione.

## Voce su Discord con effetti locali

Con il dispositivo Parallax attivo su Windows x64, il percorso è Razer Seiren V2 Pro → Parallax Mic → Parallax Send → Parallax Stereo Mic → client Discord con trasmissione stereo. Non servono cavi audio virtuali di terzi, DAW o Equalizer APO. Il plugin VST da solo elabora i canali forniti dal suo host e non crea dispositivi di Windows.

1. Apri `Mic/ParallaxMic.exe`. Scegli il microfono fisico, con ingresso a 48 kHz. L'app legge il primo canale. Controlla la destinazione prima di avviare. Se il driver manca o le uscite Parallax sono ambigue, il pulsante rimane disattivato. Dopo aver sistemato i dispositivi premi **Aggiorna**.
2. Premi **Avvia microfono**. Prima di aprire il flusso Parallax controlla anche il [nome dell'adattatore Windows](https://learn.microsoft.com/en-us/windows/win32/coreaudio/pkey-deviceinterface-friendlyname) associato all'uscita. L'app resta in esecuzione anche se ridotta a icona. Premi **Ferma microfono** o chiudi la finestra per interrompere la cattura. L'app non si avvia in ascolto e non salva l'audio.
3. In Discord scegli **Parallax Stereo Mic** come ingresso e le tue cuffie come uscita. I nomi possono includere un prefisso localizzato. Riserva l'uscita virtuale Parallax all'app. Ogni suono inviato a quell'uscita può entrare nella chiamata.
4. Per la verifica remota usa cuffie stereo, un ricevente che abbia entrambi i canali attivi e una chiamata di prova concordata. Se la voce rimane al centro, verifica che **Mono Check** sia spento e che il client conservi due canali anche per la voce in trasmissione. Disattiva per la prova eventuali elaborazioni che uniscono i canali. Il grafico di Parallax mostra il segnale prima di Discord.

## Disinstallare il driver

1. Premi **Ferma microfono**. Chiudi le altre app che usano il dispositivo virtuale, compreso Discord.
2. Premi **Disinstalla driver**. Puoi anche aprire direttamente `ParallaxRemoveMic.exe` dalla cartella `Mic` o dal pacchetto del driver. Se non trova componenti Parallax, il programma lo segnala e termina.
3. Autorizza la richiesta di Windows. Controlla l'elenco dei dispositivi e dei pacchetti `oem*.inf` riconosciuti. Per procedere scegli **Sì**. La scelta predefinita è **No**.
4. Se Windows chiede un riavvio, eseguilo quando puoi. In caso di pacchetto ancora in uso chiudi le app audio e riapri il programma di rimozione. In Parallax Mic premi **Aggiorna**.

La rimozione riguarda l'adattatore virtuale e i relativi pacchetti. Lascia installati il microfono fisico, l'app Parallax, i plugin e i preset. Non riavvia automaticamente Windows.

## Movimento della voce

All'apertura Parallax Mic attiva **Full Auto Pan**, con **Pan Depth** e **Mix** al 100%, **Shape** su Sine, **Rate** a 0,25 Hz, **One Shot** spento e **Output Gain** a −6,1 dB. Nei plugin e in Standalone va attivato manualmente. Le modifiche dei parametri si possono salvare con il comando di salvataggio dei preset. I programmi di fabbrica e i vecchi preset ripristinano il normale pseudo-stereo.

| Tempo | 0 s | 1 s | 2 s | 3 s | 4 s |
| --- | --- | --- | --- | --- | --- |
| Posizione | Destra | Centro | Sinistra | Centro | Destra |

- **Rate** regola i cicli al secondo. A 0,5 Hz si va da un estremo all'altro in un secondo. **Reverse** scambia destra e sinistra. **Pan Depth** a zero centra la voce. **Mix** conserva una parte del segnale originale se ridotto.
- Sine e Triangle raggiungono entrambi gli estremi. Square passa rapidamente fra i due. Random e Draw seguono i propri valori. Humanize, Rate Sync e One Shot usano lo stesso orologio del plugin.
- Full Auto Pan lavora su tutta la voce, bassi compresi. Con un ingresso stereo usa la media dei canali per la parte elaborata. A Mix pieno applica i guadagni `1 − p` e `1 + p` alla voce, con `p` compreso fra −1 e 1. Mantiene costante la media mono prima del limitatore. Ai lati un canale può raggiungere il doppio dell'ampiezza iniziale, da cui il margine di 6,1 dB. Mono Check centra l'ascolto e anche il segnale inviato.
- La latenza dichiarata del processore è di zero campioni. Al percorso della chiamata si aggiungono i buffer WASAPI, la coda del driver (soglia di partenza di 384 frame, 8 ms a 48 kHz), l'elaborazione del client e la rete. Il tempo effettivo va misurato su hardware.
- Il driver espone due canali PCM a 16 bit e 48 kHz. Il collegamento è silenzioso senza dati. Dopo uno stop i campioni residui vengono scartati. L'app usa WASAPI condiviso e non modifica i dispositivi predefiniti.
