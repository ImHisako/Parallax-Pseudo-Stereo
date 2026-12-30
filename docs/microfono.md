# Parallax Mic e Full Auto Pan

**Voicemeeter Banana** · Se usi già B1 o B2, puoi [caricare la sola DLL in Equalizer APO](https://github.com/ImHisako/Parallax-Pseudo-Stereo/blob/main/docs/voicemeeter.md). La guida e i profili sono inclusi nella cartella `VST2/Voicemeeter` della build Windows. Per quel percorso puoi lasciare chiusa Parallax Mic.

Parallax Mic può inviare la voce a **VB-CABLE** oppure al driver sperimentale Parallax. Scegli il driver a microfono fermo. In entrambi i casi puoi elaborare la voce direttamente in Parallax Mic o scegliere Bridge per controllare gli effetti dal plugin VST2.

| Driver | Uscita di Parallax Mic e dispositivo per Equalizer APO | Ingresso di Discord |
| --- | --- | --- |
| VB-CABLE standard | CABLE Input | CABLE Output |
| Driver Parallax | Parallax Send | Parallax Stereo Mic |

## VB-CABLE per Windows

1. Installa separatamente [VB-CABLE standard dal sito di VB-Audio](https://vb-audio.com/Cable/) seguendo le istruzioni del produttore e riavvia Windows. Per questo percorso bastano il cavo e l'archivio Windows Release di Parallax. Puoi lasciare disinstallato il driver Parallax. Non serve la modalità test.
2. Nelle impostazioni audio di Windows verifica che **CABLE Input** in riproduzione e **CABLE Output** in registrazione siano attivi. Per la prova usa due canali a 48 kHz su entrambe le porte. Lascia i nomi originali. Seleziona le cuffie come uscita predefinita e come uscita di Discord. Riserva CABLE Input alla voce per evitare di inviare nella chiamata audio di sistema o le voci degli altri utenti.
3. Apri `Mic/ParallaxMic.exe`, seleziona il **microfono usato** a 48 kHz e scegli **VB-CABLE** come destinazione. Premi **Aggiorna** se hai installato il driver con l'app già aperta. All'apertura Parallax Mic sceglie VB-CABLE se è l'unico driver disponibile. Se sono presenti entrambi, mantiene la preferenza iniziale per il driver Parallax. Durante la sessione **Aggiorna** conserva la scelta.
4. Per il pan integrato scegli **Effetti in Parallax Mic**. Per regolare gli effetti dal VST2 segui la sezione Bridge. Premi **Avvia microfono** e lascia aperta l'app. In Discord scegli **CABLE Output (VB-Audio Virtual Cable)**. Per cambiare driver o modalità premi **Ferma microfono**.

Se l'avvio è disabilitato, verifica la presenza di una sola coppia di porte stereo del cavo standard. La destinazione a 16 canali **CABLE In 16 Ch** e i pacchetti A+B, C+D e Hi-Fi sono distinti. Parallax Mic esclude il ritorno del cavo dagli ingressi per evitare feedback. L'app non installa, riconfigura o rimuove VB-CABLE. Il percorso su hardware e la separazione L/R in chiamata richiedono ancora una prova.

## Sessione temporanea con il solo driver Parallax

In laboratorio estrai tutto l'archivio del driver. Avvia `ParallaxMicDev.exe`, leggi la conferma e attendi l'avvio del dispositivo. Se Windows lo rifiuta, la sessione si ferma. Lascia aperta la finestra durante l'uso. Al termine ferma il microfono, chiudi le app audio e premi **OK** nella finestra della sessione. Controlla il messaggio di rimozione. In caso di interruzione possono rimanere residui nel Driver Store da rimuovere con `ParallaxRemoveMic.exe`. Il programma non cambia le protezioni di Windows. Le istruzioni complete sono nel README allegato al driver.

## Bridge per Equalizer APO

Usa Bridge se vuoi regolare gli effetti dalla DLL VST2 in Equalizer APO. Con VB-CABLE il percorso è **Microfono usato → Parallax Mic in Bridge → CABLE Input con Equalizer APO e Parallax.dll → CABLE Output → Discord**. Se il microfono è mono, Bridge duplica il segnale sui due canali prima che Parallax applichi il pan. Il driver virtuale deve essere attivo. L'app parte sempre con microfono spento ed effetti locali selezionati.

1. In Parallax Mic scegli il microfono fisico a 48 kHz. A microfono fermo seleziona **Bridge per Equalizer APO**. I controlli locali scompaiono e le loro impostazioni restano disponibili se torni a **Effetti in Parallax Mic** nella stessa sessione.
2. Nel selettore dispositivi di Equalizer APO verifica che l'APO sia attivo sull'uscita di riproduzione **CABLE Input** per VB-CABLE o **Parallax Send** per il driver Parallax. Usa il nome dell'uscita mostrato da Parallax Mic, che Windows può localizzare. Nell'editor limita il filtro a quella singola uscita con [Device](https://sourceforge.net/p/equalizerapo/wiki/Configuration%20reference/). Evita di applicare la stessa DLL anche al microfono fisico o all'ingresso virtuale.
3. Aggiungi un solo filtro VST con `VST2/Parallax.dll` x64. Per il movimento completo della voce, nel plugin imposta **Output Gain −6,1 dB**, **Full Auto Pan** attivo, **Mix** e **Pan Depth** al 100%, **Shape** su Sine, **Rate** libero a 0,25 Hz e **Mono Check** spento. Applica le modifiche in Equalizer APO. Per usare i normali controlli di ampiezza e movimento disattiva Full Auto Pan.
4. Premi **Avvia microfono** e lascia Parallax Mic aperto, anche ridotto a icona. In Discord scegli **CABLE Output** per VB-CABLE o **Parallax Stereo Mic** per il driver Parallax come ingresso e le cuffie come uscita. I due indicatori di Bridge misurano il segnale prima degli effetti e devono muoversi insieme. Per cambiare modalità premi **Ferma microfono**.

Il primo canale fisico viene copiato a 0 dB su L e R, senza passare dal processore locale. I campioni oltre il fondo scala vengono limitati a ±1, quelli non finiti o denormalizzati vengono azzerati. Bridge non aggiunge buffer o ritardo. Il guadagno del preset voce, il pan e il limitatore del plugin locale sono esclusi. Le impostazioni del VST2 rimangono indipendenti.

**Verifica in ascolto** · Concorda una prova in cuffia. Con il filtro VST escluso la voce deve restare al centro. Con il filtro attivo deve passare da destra a sinistra e tornare a destra in quattro secondi. Se non cambia, controlla il dispositivo selezionato e la configurazione dell'APO. In Bridge l'app trasmette anche quando il filtro manca o è in bypass. L'app non può confermare che l'APO sia attivo. Dopo aver ricreato il dispositivo temporaneo ricontrolla l'associazione.

## Voce su Discord con effetti locali

Con **Effetti in Parallax Mic** il pan è integrato nell'app. Evita di attivare contemporaneamente la DLL sull'uscita del driver. Puoi usare questa modalità senza Equalizer APO con entrambi i driver.

1. Apri `Mic/ParallaxMic.exe`. Scegli il microfono fisico, con ingresso a 48 kHz. L'app legge il primo canale. Controlla la destinazione prima di avviare. Se il driver manca o le porte sono ambigue, il pulsante rimane disattivato. Dopo aver sistemato i dispositivi premi **Aggiorna**.
2. Premi **Avvia microfono**. Prima di aprire il flusso Parallax controlla anche il [nome dell'adattatore Windows](https://learn.microsoft.com/en-us/windows/win32/coreaudio/pkey-deviceinterface-friendlyname) associato all'uscita. L'app resta in esecuzione anche se ridotta a icona. Premi **Ferma microfono** o chiudi la finestra per interrompere la cattura. L'app non si avvia in ascolto e non salva l'audio.
3. In Discord scegli **CABLE Output** per VB-CABLE o **Parallax Stereo Mic** per il driver Parallax come ingresso e le tue cuffie come uscita. I nomi possono includere un prefisso localizzato. Riserva l'uscita virtuale all'app. Ogni suono inviato a quell'uscita può entrare nella chiamata.
4. Per la verifica remota usa cuffie stereo, un ricevente che abbia entrambi i canali attivi e una chiamata di prova concordata. Se la voce rimane al centro, verifica che **Mono Check** sia spento e che il client conservi due canali anche per la voce in trasmissione. Disattiva per la prova eventuali elaborazioni che uniscono i canali. Il grafico di Parallax mostra il segnale prima di Discord.

## Disinstallare il driver Parallax

1. Premi **Ferma microfono**. Chiudi le altre app che usano il dispositivo virtuale, compreso Discord.
2. Seleziona **Driver Parallax** e premi **Disinstalla driver**. Il pulsante è nascosto quando scegli VB-CABLE. Puoi anche aprire direttamente `ParallaxRemoveMic.exe` dalla cartella `Mic` o dal pacchetto del driver. Se non trova componenti Parallax, il programma lo segnala e termina.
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
- La latenza dichiarata del processore è di zero campioni. Al percorso della chiamata si aggiungono i buffer WASAPI, i buffer del driver scelto, l'elaborazione del client e la rete. Il tempo effettivo va misurato su hardware.
- Il driver Parallax espone due canali PCM a 16 bit e 48 kHz con una soglia di partenza di 384 frame (8 ms). Questa soglia riguarda solo il driver Parallax. Il collegamento è silenzioso senza dati. Dopo uno stop i campioni residui vengono scartati. L'app usa WASAPI condiviso e non modifica i dispositivi predefiniti.
