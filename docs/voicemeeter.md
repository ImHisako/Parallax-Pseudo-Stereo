# Parallax su Voicemeeter Banana B1 e B2

Il percorso della voce è **Razer Seiren V2 Pro → ingresso hardware di Voicemeeter Banana → B1 oppure B2 → Equalizer APO con Parallax.dll → Discord**.

Voicemeeter rimane in esecuzione per acquisire il microfono. Equalizer APO applica il VST2 al dispositivo di registrazione di Windows. Puoi chiudere entrambi gli editor dopo aver salvato. L'unico binario Parallax da usare è `Parallax.dll` x64. I due file di testo sono configurazioni facoltative. Lascia disattivato **Ascolta il dispositivo**. Non occorrono Parallax Mic, il driver Parallax, VB-CABLE o la modalità test.

## 1. Scegli un bus per la voce

In [Voicemeeter Banana](https://vb-audio.com/Voicemeeter/banana.htm) scegli le cuffie come dispositivo hardware A1. Nella prima striscia di ingresso fisico seleziona il Razer, centra il pan e attiva **B1** oppure **B2**. Verifica sui misuratori che la voce sia presente su L e R. Se arriva da un solo lato, usa Mono sulla striscia del microfono per centrarla. Lascia il bus di uscita in modalità normale, stereo.

Riserva il bus scelto alla voce. Disattiva il suo pulsante sulle altre strisce, soprattutto su quella da cui ascolti Discord. Per evitare il ritorno in cuffia puoi spegnere A1 sulla sola striscia del Razer. Per interrompere la trasmissione spegni il pulsante B1 o B2 sul microfono, oppure usa Mute in Discord.

| Pulsante sulla striscia | Dispositivo di registrazione Windows e ingresso Discord | Profilo |
| --- | --- | --- |
| B1 | Voicemeeter Out B1 | Parallax-B1.txt |
| B2 | Voicemeeter Out B2 | Parallax-B2.txt |

Con i [nomi delle versioni recenti](https://voicemeeter.com/quick-tips-voicemeeter-virtual-inputs-and-outputs-windows-10-and-up/) i profili distinguono le due porte automaticamente. Per le versioni con nomi precedenti, come VoiceMeeter Output e VoiceMeeter AUX Output, usa la selezione manuale indicata sotto.

## 2. Attiva il filtro di registrazione

1. A editor chiusi copia la nuova DLL nella cartella `VSTPlugins` dell'installazione di Equalizer APO x64. Il percorso abituale è `C:\Program Files\EqualizerAPO\VSTPlugins\Parallax.dll`. Se hai già una DLL con quel nome, conserva una copia della vecchia versione fuori da questa cartella.
2. Nel Device Selector di Equalizer APO cerca il bus sotto **Capture devices / Dispositivi di registrazione**. Attiva l'APO su quel dispositivo e segui le indicazioni di Windows. Le voci Output A1, A2 e A3 dell'integrazione hardware sono destinate alle uscite di ascolto. Evita di applicare il pan anche lì o sul Razer. Se B1 o B2 non è disponibile per gli effetti di acquisizione, questa procedura non può garantire il passaggio attraverso il plugin.
3. Usa due canali a 48 kHz se disponibili. La configurazione richiede almeno due canali in ingresso e in uscita e agisce sulla coppia L/R. In presenza di più canali lascia gli altri liberi. Se un'app richiede audio grezzo o mono, l'APO può essere saltato o il movimento può sparire.
4. Copia il profilo scelto nella cartella `config` di Equalizer APO. Nell'editor di configurazione inserisci un solo comando **Include** per quel file all'inizio della configurazione principale, prima di eventuali restrizioni per dispositivo. Per esempio usa `Include: Parallax-B1.txt`. Salva. Evita di sostituire l'intero `config.txt` o di aggiungere un secondo filtro Parallax. I profili usano i comandi [Device, Stage, If e Channel](https://sourceforge.net/p/equalizerapo/wiki/Configuration%20reference/).

**Configurazione manuale** · Puoi usare la sola DLL senza importare profili. Nell'editor aggiungi un filtro Device per l'esatto ingresso di registrazione B1 o B2, limita lo stadio a capture e seleziona i canali L e R. Aggiungi un filtro VST con `Parallax.dll`. Nel plugin apri **Voicemeeter → Imposta Full Auto Pan per voce**. Applica le modifiche e salva.

## 3. Regola il movimento e prova Discord

I profili iniziano a destra, raggiungono sinistra dopo due secondi e tornano a destra dopo quattro. Full Auto Pan è attivo, Rate libero è a 0,25 Hz, Pan Depth e Mix sono al 100%, Output Gain è a −6,1 dB e Mono Check è spento. Per invertire il verso usa **Reverse**.

Puoi modificare la configurazione dal filtro VST e salvarla in Equalizer APO. Per riutilizzare le impostazioni su un altro bus, il menu **Voicemeeter → Copia filtro per Out B1 / B2** copia negli appunti il testo completo del filtro. Incollalo in un file di configurazione dedicato al posto del blocco precedente. Il comando non modifica il sistema o il bus attivo. I nomi personalizzati dei dispositivi richiedono di aggiornare la riga Device.

In Discord seleziona lo stesso **Voicemeeter Out B1** o **Voicemeeter Out B2** come ingresso e le cuffie come uscita. Verifica in una chiamata concordata con ascolto stereo che il pan prosegua a editor chiusi. Escludi il filtro per confrontare la voce centrata. I misuratori di Voicemeeter sono a monte del filtro e possono restare simmetrici. Gli editor e il motore audio di Equalizer APO usano istanze distinte.

Il test automatico esegue la DLL con lo stato dei profili in un host VST2 di prova. Restano da verificare la compatibilità dell'APO con il driver installato, la latenza effettiva e la conservazione dei due canali da parte del client Discord.
