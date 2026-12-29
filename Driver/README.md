# Parallax Stereo Mic · driver x64 di sviluppo

**Pacchetto privo di firma Microsoft.** Non è un installer. Non installare il pacchetto di sviluppo sul PC di uso quotidiano. La distribuzione richiede la [firma del driver per Windows](https://learn.microsoft.com/windows-hardware/drivers/install/driver-signing) e la verifica su hardware. Lasciare invariate le protezioni di Windows. Non sono inclusi certificati da importare.

Il driver è una modifica del [Simple Audio Sample di Microsoft](https://github.com/microsoft/Windows-driver-samples/tree/bc620750290b6bd463a8168ade5e54255ab9cac7/audio/simpleaudiosample) per Windows 10 dalla build 19041 e Windows 11 x64. Le modifiche al campione sono distribuite secondo la licenza Microsoft Public License allegata. Il progetto compila i sorgenti Microsoft fissati tramite SHA-256 e usa il WDK 10.0.26100.6584 come dipendenza di build.

La scheda `ROOT\ParallaxMic` espone un'uscita virtuale e un ingresso di acquisizione stereo PCM16 a 48 kHz. Solo l'audio inviato a questa uscita viene trasportato verso l'ingresso. Tenere l'uscita dedicata a Parallax. Qualunque altra applicazione che vi invii audio può essere ascoltata da chi usa il microfono virtuale. L'INF impedisce che i due dispositivi siano selezionati automaticamente come predefiniti. Non esiste un collegamento alla riproduzione generale del PC.

Il generatore di segnale e il salvataggio su disco del campione sono esclusi. La coda contiene al massimo 4.096 frame. Attende almeno 384 frame prima di iniziare o riprendere la lettura. Usa silenzio quando non ci sono dati e scarta la cronologia dopo stop, overflow o protezione del flusso. Il driver non effettua elaborazione vocale, accessi di rete o acquisizione diretta dal dispositivo fisico.

Per compilare dalla radice del repository usare `pwsh -File Driver/build.ps1`. I file vengono prodotti in `build/mic/unsigned`. Convalidare il dispositivo firmato in un ambiente Windows dedicato prima della distribuzione. Una verifica dell'INF e del catalogo non certifica il funzionamento fisico.
