# Parallax Stereo Mic · driver x64 di sviluppo

**Pacchetto privo di firma Microsoft.** Non è un installer. Non installare il pacchetto di sviluppo sul PC di uso quotidiano. La distribuzione richiede la [firma del driver per Windows](https://learn.microsoft.com/windows-hardware/drivers/install/driver-signing) e la verifica su hardware. Lasciare invariate le protezioni di Windows. Non sono inclusi certificati da importare.

Il driver è una modifica del [Simple Audio Sample di Microsoft](https://github.com/microsoft/Windows-driver-samples/tree/bc620750290b6bd463a8168ade5e54255ab9cac7/audio/simpleaudiosample) per Windows 10 dalla build 19041 e Windows 11 x64. Le modifiche al campione sono distribuite secondo la licenza Microsoft Public License allegata. Il progetto compila i sorgenti Microsoft fissati tramite SHA-256 e usa il WDK 10.0.26100.6584 come dipendenza di build.

La scheda `ROOT\ParallaxMic` espone un'uscita virtuale e un ingresso di acquisizione stereo PCM16 a 48 kHz. Solo l'audio inviato a questa uscita viene trasportato verso l'ingresso. Tenere l'uscita dedicata a Parallax. Qualunque altra applicazione che vi invii audio può essere ascoltata da chi usa il microfono virtuale. L'INF impedisce che i due dispositivi siano selezionati automaticamente come predefiniti. Non esiste un collegamento alla riproduzione generale del PC.

Il generatore di segnale e il salvataggio su disco del campione sono esclusi. La coda contiene al massimo 4.096 frame. Attende almeno 384 frame prima di iniziare o riprendere la lettura. Usa silenzio quando non ci sono dati e scarta la cronologia dopo stop, overflow o protezione del flusso. Il driver non effettua elaborazione vocale, accessi di rete o acquisizione diretta dal dispositivo fisico.

Le due topologie collegano direttamente i pin. Sono stati rimossi i controlli hardware simulati del campione e i metadati relativi al posizionamento di un array fisico. In modalità condivisa il [motore di Windows gestisce volume e mute](https://learn.microsoft.com/en-us/windows/win32/coreaudio/endpoint-volume-controls). Per interrompere la cattura alla sorgente usare **Ferma microfono** in Parallax Mic.

Per la prima installazione del futuro pacchetto firmato serve [creare una sola istanza del dispositivo root](https://learn.microsoft.com/en-us/windows-hardware/drivers/devtest/devcon-install) con ID hardware `ROOT\ParallaxMic` e associarle `ParallaxMic.inf`. Il semplice deposito del pacchetto nel Driver Store non crea il dispositivo. Gli aggiornamenti devono riutilizzare l'istanza. Verificare che Windows esponga entrambe le direzioni a 48 kHz, che [la scelta automatica dei dispositivi predefiniti](https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/pkey-audiodevice-neversetasdefaultendpoint) escluda entrambe le direzioni e che arresto, mute, ripresa, sospensione e rimozione non espongano audio residuo.

## Disinstallazione

Ferma il microfono, chiudi le app che usano il dispositivo e apri `ParallaxRemoveMic.exe` oppure **Disinstalla driver** in Parallax Mic. Autorizza Windows e verifica l'elenco prima di confermare. Il programma cerca i dispositivi di classe MEDIA con ID hardware esatto `ROOT\ParallaxMic` e servizio ParallaxMic o assente. Riconosce anche pacchetti residui tramite nome originale dell'INF, classe, produttore, modello e servizio.

Il programma ricontrolla l'elenco e usa [DiUninstallDevice](https://learn.microsoft.com/en-us/windows/win32/api/newdev/nf-newdev-diuninstalldevice) per i dispositivi e [SetupUninstallOEMInf](https://learn.microsoft.com/en-us/windows/win32/api/setupapi/nf-setupapi-setupuninstalloeminfw) senza rimozione forzata per i pacchetti. Se richiesto, riavvia Windows e ripeti l'operazione per i pacchetti ancora in uso. Non vengono rimossi i plugin o i preset.

Per compilare dalla radice del repository usare `pwsh -File Driver/build.ps1`. I file vengono prodotti in `build/mic/unsigned`. Convalidare il dispositivo firmato in un ambiente Windows dedicato prima della distribuzione. Una verifica dell'INF e del catalogo non certifica il funzionamento fisico.
