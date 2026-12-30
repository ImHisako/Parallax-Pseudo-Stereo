# Parallax Stereo Mic · prova temporanea su Windows x64

Il pacchetto **TEMPORARY-UNSIGNED** è riservato allo sviluppo. Il driver, il catalogo e i programmi di gestione sono privi di firma digitale, anche di test. Non richiedono un certificato EV. Windows x64 normalmente rifiuta un driver kernel senza firma. La prova richiede un ambiente di laboratorio dove Windows consenta già il caricamento. Con Integrità della memoria attiva Microsoft non supporta i binari kernel senza firma. Vedi [driver senza firma in sviluppo](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/installing-an-unsigned-driver-during-development-and-test) e [requisiti di Integrità della memoria](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/the-testsigning-boot-configuration-option).

Parallax non modifica le impostazioni di avvio, Secure Boot, Integrità della memoria, i certificati o le regole di firma. Se Windows rifiuta il pacchetto, il programma riporta l'errore e si ferma. Una sessione di Parallax e la configurazione di avvio di Windows sono indipendenti.

La pre-release 0.8.2 per Windows x64 contiene il driver WaveRT con versione INF `0.8.2.0`, gli strumenti di gestione e le licenze. Questa revisione aggiorna il pacchetto per [Parallax 1.3.0](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/v1.3.0) e mantiene il percorso audio della 0.8.1. La build verifica i file senza installare il driver. Scarica l'app di controllo dal pacchetto completo di Parallax. Per Equalizer APO con Voicemeeter B1 o B2 basta la DLL.

## Come funziona la prova

1. Estrai l'intero archivio del driver in una cartella locale dedicata. Usa l'app `Mic/ParallaxMic.exe` dell'archivio Windows Release della stessa build. Non eseguire il pacchetto di sviluppo sul PC di uso quotidiano.
2. Per la sola verifica dei file, esegui `.\ParallaxMicDev.exe --verify` dalla cartella estratta. Esce con codice 0 se i file corrispondono alla build. Questa verifica è locale, senza elevazione o installazione. I digest incorporati consentono di riconoscere file mescolati o alterati e non autenticano l'editore.
3. Per la prova in laboratorio apri `ParallaxMicDev.exe`. Windows chiede i privilegi amministrativi. Leggi la conferma prima di procedere. Se esiste già un dispositivo o un pacchetto Parallax riconosciuto, la prova si ferma senza aggiornarlo.
4. Attendi il messaggio di avvio del dispositivo. Lascia aperta la finestra, apri Parallax Mic e premi **Aggiorna**. Seleziona il microfono fisico a 48 kHz e premi **Avvia microfono**. In Discord scegli **Parallax Stereo Mic** come ingresso e le cuffie come uscita.
5. Al termine premi **Ferma microfono**, chiudi le app collegate al dispositivo e premi **OK** nella finestra della prova. Attendi l'esito della rimozione.

## Durata e recupero

La prova usa un unico dispositivo software con ID hardware `Parallax\StereoMicDev` e servizio a richiesta `ParallaxMicDev`. Il programma verifica l'avvio del nodo e la corrispondenza dell'INF assegnato. La [durata del dispositivo](https://learn.microsoft.com/en-us/windows/win32/api/swdevice/nf-swdevice-swdevicesetlifetime) coincide con quella dell'handle del programma. La [chiusura](https://learn.microsoft.com/en-us/windows/win32/api/swdevice/nf-swdevice-swdeviceclose) chiede a Windows di scollegarlo in modo asincrono. Non viene configurato un avvio automatico.

Il deposito nel Driver Store è una modifica reale. Alla chiusura normale, anche se il dispositivo non è partito, il programma tenta la rimozione del solo pacchetto aggiunto dalla sessione e dell'eventuale nodo corrispondente. Se l'inventario cambia, si ferma per evitare di rimuovere altro. Dopo un'interruzione, un riavvio o una rimozione incompleta possono restare file o una voce inattiva. Controlla l'elenco con **ParallaxRemoveMic.exe** prima di una nuova prova. Il riavvio da solo non garantisce la pulizia del Driver Store.

## Percorso audio

Il driver è una modifica del [Simple Audio Sample di Microsoft](https://github.com/microsoft/Windows-driver-samples/tree/bc620750290b6bd463a8168ade5e54255ab9cac7/audio/simpleaudiosample) per Windows 10 dalla build 19041 e Windows 11 x64. Le modifiche al campione sono distribuite secondo la licenza Microsoft Public License allegata. Il progetto compila i sorgenti Microsoft fissati tramite SHA-256 e usa il WDK 10.0.26100.6584 come dipendenza di build.

La scheda Parallax Stereo Mic espone un'uscita virtuale e un ingresso di acquisizione stereo PCM16 a 48 kHz. Solo l'audio inviato a questa uscita viene trasportato verso l'ingresso. Tenere l'uscita dedicata a Parallax. Qualunque altra applicazione che vi invii audio può essere ascoltata da chi usa il microfono virtuale. L'INF impedisce che i due dispositivi siano selezionati automaticamente come predefiniti. Non esiste un collegamento alla riproduzione generale del PC.

Il generatore di segnale e il salvataggio su disco del campione sono esclusi. La coda contiene al massimo 4.096 frame. Attende almeno 384 frame prima di iniziare o riprendere la lettura. Usa silenzio quando non ci sono dati e scarta la cronologia dopo stop, overflow o protezione del flusso. Il driver non effettua elaborazione vocale, accessi di rete o acquisizione diretta dal dispositivo fisico.

Le due topologie collegano direttamente i pin. Sono stati rimossi i controlli hardware simulati del campione e i metadati relativi al posizionamento di un array fisico. In modalità condivisa il [motore di Windows gestisce volume e mute](https://learn.microsoft.com/en-us/windows/win32/coreaudio/endpoint-volume-controls). Per interrompere la cattura alla sorgente usare **Ferma microfono** in Parallax Mic.

## Disinstallazione

Ferma il microfono, chiudi le app che usano il dispositivo e apri `ParallaxRemoveMic.exe` oppure **Disinstalla driver** in Parallax Mic. Autorizza Windows e verifica l'elenco prima di confermare. Il programma cerca i dispositivi di classe MEDIA con ID e servizio corrispondenti al dispositivo temporaneo o al modello originale `ROOT\ParallaxMic`. Riconosce anche i nodi Parallax residui con servizio assente. Riconosce anche pacchetti residui tramite nome originale dell'INF, classe, produttore, modello e servizio.

Il programma ricontrolla l'elenco e usa [DiUninstallDevice](https://learn.microsoft.com/en-us/windows/win32/api/newdev/nf-newdev-diuninstalldevice) per i dispositivi e [SetupUninstallOEMInf](https://learn.microsoft.com/en-us/windows/win32/api/setupapi/nf-setupapi-setupuninstalloeminfw) senza rimozione forzata per i pacchetti. Se richiesto, riavvia Windows e ripeti l'operazione per i pacchetti ancora in uso. Non vengono rimossi i plugin o i preset.

## Build

Dalla radice del repository esegui `pwsh -File Driver/build.ps1 -Temporary` per ottenere `build/mic/temporary-unsigned`. La CI controlla gli eseguibili, il catalogo, gli hash e la corrispondenza dell'INF. Non installa il driver. Senza il parametro `-Temporary` rimane disponibile il pacchetto originale con ID `ROOT\ParallaxMic` in `build/mic/unsigned`, privo del programma di avvio temporaneo. Per distribuire il driver occorrono la [firma richiesta da Windows](https://learn.microsoft.com/windows-hardware/drivers/install/driver-signing) e la validazione su hardware.
