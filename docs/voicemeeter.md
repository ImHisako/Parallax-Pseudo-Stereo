# Parallax su Voicemeeter Banana B1 e B2

Il percorso della voce è **Microfono usato → ingresso hardware di Voicemeeter Banana → B1 oppure B2 → Equalizer APO con Parallax.dll → Discord**.

Voicemeeter rimane in esecuzione per acquisire il microfono. Equalizer APO applica il VST2 al dispositivo di registrazione di Windows. Puoi chiudere entrambi gli editor dopo aver salvato. L'unico binario Parallax da usare è `Parallax.dll` x64. I due file di testo sono configurazioni facoltative. Lascia disattivato **Ascolta il dispositivo**. Non occorrono Parallax Mic, il driver Parallax, VB-CABLE o la modalità test.

## 1. Scegli un bus per la voce

Per usare [Voicemeeter Banana](https://vb-audio.com/Voicemeeter/banana.htm) solo per la voce, lascia vuota la selezione **Hardware Out → A1** in alto a destra. Se è già assegnata, usa **Remove Device Selection**. Le versioni recenti di Banana usano il [clock interno](https://voicemeeter.com/voicemeeter-updates-february-2024/) e Windows può continuare a inviare l’audio del PC direttamente alle cuffie.

Nella prima colonna **Stereo Input 1** seleziona il **microfono usato** cercando il nome che compare in Windows. Prova prima WDM. Se il nome resta rosso, seleziona lo stesso microfono nella sezione MME e usa **Menu → Restart Audio Engine**. Centra il pan e attiva **Mono** e il solo pulsante **B1** oppure **B2** fra le destinazioni. Sul master del bus scelto lascia **Normal mode**, con **Mono** e **Mute** spenti. Parlando devono muoversi gli indicatori della prima colonna e del bus.

Riserva il bus scelto alla voce. Disattiva il suo pulsante sulle altre strisce, soprattutto su quella da cui ascolti Discord. Per evitare il ritorno in cuffia puoi spegnere A1 sulla sola striscia del microfono. Per interrompere la trasmissione spegni il pulsante B1 o B2 sul microfono, oppure usa Mute in Discord.

| Pulsante sulla striscia | Dispositivo di registrazione Windows e ingresso Discord | Profilo |
| --- | --- | --- |
| B1 | Voicemeeter Out B1 | Parallax-B1.txt |
| B2 | Voicemeeter Out B2 | Parallax-B2.txt |

Con i [nomi delle versioni recenti](https://voicemeeter.com/quick-tips-voicemeeter-virtual-inputs-and-outputs-windows-10-and-up/) i profili distinguono le due porte automaticamente. Per le versioni con nomi precedenti, come VoiceMeeter Output e VoiceMeeter AUX Output, usa la selezione manuale indicata sotto.

## 2. Attiva il filtro di registrazione

1. A editor chiusi copia la nuova DLL nella cartella `VSTPlugins` dell'installazione di Equalizer APO x64. Il percorso abituale è `C:\Program Files\EqualizerAPO\VSTPlugins\Parallax.dll`. Se hai già una DLL con quel nome, conserva una copia della vecchia versione fuori da questa cartella.
2. Nel Device Selector di Equalizer APO cerca il bus sotto **Capture devices / Dispositivi di registrazione**. Attiva l'APO su quel dispositivo e segui le indicazioni di Windows. Le voci Output A1, A2 e A3 dell'integrazione hardware sono destinate alle uscite di ascolto. Evita di applicare il pan anche lì o sul microfono fisico. Se B1 o B2 non è disponibile per gli effetti di acquisizione, questa procedura non può garantire il passaggio attraverso il plugin.
3. Usa due canali a 48 kHz se disponibili. La configurazione richiede almeno due canali in ingresso e in uscita e agisce sulla coppia L/R. In presenza di più canali lascia gli altri liberi. Se un'app richiede audio grezzo o mono, l'APO può essere saltato o il movimento può sparire.
4. Copia il profilo scelto nella cartella `config` di Equalizer APO. Nell'editor di configurazione inserisci un solo comando **Include** per quel file all'inizio della configurazione principale, prima di eventuali restrizioni per dispositivo. Per esempio usa `Include: Parallax-B1.txt`. Salva. Evita di sostituire l'intero `config.txt` o di aggiungere un secondo filtro Parallax. I profili usano i comandi [Device, Stage, If e Channel](https://sourceforge.net/p/equalizerapo/wiki/Configuration%20reference/).

**Configurazione manuale** · Puoi usare la sola DLL senza importare profili. Nell'editor aggiungi un filtro Device per l'esatto ingresso di registrazione B1 o B2, limita lo stadio a capture e seleziona i canali L e R. Aggiungi un filtro VST con `Parallax.dll`. Nel plugin apri **Voicemeeter → Imposta Full Auto Pan per voce**. Applica le modifiche e salva.

### EqualizerAPO-XT

Per [EqualizerAPO-XT](https://github.com/115dkk/EqualizerAPO-XT) cambia il file da copiare al passo 4. XT cerca un nome relativo nella propria cartella `VSTPlugins`. I profili XT indicano il percorso completo della DLL, così puoi condividere la stessa installazione del plugin fra i due editor.

| Sorgente nel pacchetto Voicemeeter | Destinazione per XT |
| --- | --- |
| `Parallax.dll` | `C:\Program Files\EqualizerAPO\VSTPlugins\Parallax.dll` |
| `Voicemeeter\XT\Parallax-B1.txt` | `%LOCALAPPDATA%\EqualizerAPO-XT\config\Parallax-B1.txt` |
| `Voicemeeter\XT\Parallax-B2.txt` | `%LOCALAPPDATA%\EqualizerAPO-XT\config\Parallax-B2.txt` |

Nell'archivio completo parti dalla cartella `VST2`. Copia solo il profilo del bus desiderato nella cartella indicata da **Settings → Open configuration folder** di XT. Usa `Include: Parallax-B1.txt` oppure `Include: Parallax-B2.txt` nel `config.txt` di XT. Se la riga esiste già, riutilizzala. Puoi creare la cartella della DLL anche se usi solo XT.

**Se hai già un profilo personalizzato**, chiudi la scheda nell'editor e salva una copia del file. In un editor di testo sostituisci solo il nome dopo `Library` con il percorso assoluto tra virgolette, ad esempio `"C:\Program Files\EqualizerAPO\VSTPlugins\Parallax.dll"`. Lascia intatto `ChunkData`. Se il plugin risulta mancante, sceglierlo nuovamente dal selettore può azzerarne lo stato.

**Per esportare le regolazioni attuali**, apri la DLL nella posizione definitiva e scegli **Voicemeeter → Copia filtro XT per Out B1** o **Copia filtro XT per Out B2**. Il testo negli appunti contiene il percorso reale della DLL e lo stato corrente. Incollalo al posto del blocco precedente nel profilo. La DLL deve essere leggibile dal servizio audio. Il comando lascia invariati i file su disco.

## 3. Regola il movimento e prova Discord

I profili iniziano a destra, raggiungono sinistra dopo due secondi e tornano a destra dopo quattro. Full Auto Pan è attivo, Rate libero è a 0,25 Hz, Pan Depth e Mix sono al 100%, Output Gain è a −6,1 dB e Mono Check è spento. Per invertire il verso usa **Reverse**.

Puoi modificare la configurazione dal filtro VST e salvarla in Equalizer APO. Per riutilizzare le impostazioni su un altro bus, il menu **Voicemeeter → Copia filtro per Out B1 / B2** copia negli appunti il testo completo del filtro. Incollalo in un file di configurazione dedicato al posto del blocco precedente. Il comando non modifica il sistema o il bus attivo. I nomi personalizzati dei dispositivi richiedono di aggiornare la riga Device.

Sul client Discord che trasmette, apri **Impostazioni utente → Voce e video**. Seleziona lo stesso **Voicemeeter Out B1** o **Voicemeeter Out B2** come ingresso e le cuffie come uscita. Nelle impostazioni vocali avanzate **disattiva Bypass System Audio Input Processing** per evitare che Discord salti gli effetti di Equalizer APO. Per la prova disattiva anche Krisp, cancellazione dell’eco e controllo automatico del guadagno, se disponibili. Esci e rientra in chiamata.

Verifica che il client supporti la trasmissione della voce in stereo. Parla per almeno otto secondi a editor chiusi e verifica il movimento in cuffia dal lato ricevente. Se usi un secondo account, silenzia il suo microfono e lascia attivo l’ascolto. Escludi il filtro per confrontare la voce centrata. I misuratori di Voicemeeter sono a monte del filtro e possono restare simmetrici. Gli editor e il motore audio di Equalizer APO usano istanze distinte.

Il test automatico esegue la DLL con entrambi i profili in un host VST2 di prova. In diretta è stato misurato il pan su B1 a 48 kHz e confermato il movimento in chiamata con un client Discord abilitato allo stereo. Restano da verificare B2 in diretta e la latenza dell’intero percorso.
