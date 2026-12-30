# Verifica di progetto · Fase 2

[Architettura completa](architettura.md) · [Schema a blocchi](schema-segnale.svg) · [Criteri di successo](prodotto.md)

La verifica riguarda l'ordine degli stadi, la causalità e le relazioni tra campioni. Per isolare il mixer si usa come Side di prova la differenza dei WAV stereo della moodboard. I risultati numerici non sono misure di un plugin compilato.

## Perché gli stadi sono in questo ordine

| Confine | Verifica e conseguenza |
| --- | --- |
| Ingresso → dry e analisi | B e x si leggono prima di scrivere L/R. Un impulso sul microfono può raggiungere il Mid al campione 0, anche se la prima stima del flusso spettrale richiede 640 campioni. |
| Inviluppi e FFT → separatore | Gli inviluppi operano sui campioni correnti. Una stima FFT appena chiusa diventa disponibile dal campione successivo. Lo stato iniziale consente di iniziare subito senza riempire un buffer di uscita. |
| Separatore → all-pass | Con `P = 0` si ritrova `H + T = x_b`. Con `P = 1` entra soltanto H. L'attenuazione precede gli stati ricorsivi, quindi non azzera la coda del pizzico precedente. |
| Decorrelazione e movimento → Bass Mono | La modulazione può generare nuove componenti in frequenza. Il passa-alto riceve la somma di tutte le bande già modulate. Il centro resta fuori da questi filtri. |
| Bass Mono → Width → Mix | La larghezza e il mix possono azzerare anche la coda del filtro. Il dry viene aggiunto una sola volta. La correzione di correlazione modifica il solo Side generato. |
| Mix → guadagno → protezione | Il picco dipende dal livello finale. Conservare B e d separati fino alla protezione permette di ridurre il contributo laterale prima del centro, anche con due ingressi diversi. |
| Protezione → misura → monitoraggio | P5 vede la coppia limitata. Applicare il mono check prima di P5 renderebbe artificialmente uguali i canali, invalidando il controllo. P6 misura ciò che riceve veramente l'host. |
| P5 → controllo → Width | Il ciclo di controllo attraversa uno stato. La misura chiusa in n influenza al più presto n+1. Nessuno stadio deve attendere la propria uscita corrente. |
| Monitoraggio → bypass | In bypass completo si consegna la coppia originale B. Con `Mix = 0` si passa ancora da guadagno e limiter. I due comandi hanno effetti distinti. |

## Risultati dei calcoli

Per ogni istante, `Lmix + Rmix = B_L + d + B_R − d = 2x`. Anche dopo la riduzione del Side, `(Y_L + Y_R)/2 = g G x`. L'identità col microfono vale quindi a guadagno unitario e limiter inattivo. Con un ingresso stereo rimane anche l'eventuale differenza originale tra i canali.

| Caso | Dato verificato |
| --- | --- |
| Voce, chitarra e pad con variazioni di m, w e c | Su 1.128.000 campioni, errore massimo del Mid a P3 pari a circa `1,39 × 10⁻¹⁷` in float64. |
| Ingresso mono 0,9, d = 0,4 e G = 1 | Senza protezione L arriverebbe a 1,3. Il limite h scende a 0,25. Si ottengono L = 1 e R = 0,8, mantenendo il centro a 0,9. |
| Ingresso mono 0,8, d = 0,3 e G = 2 | Il solo centro supera il tetto. Il fattore h arriva a 0 e g a 0,625. Entrambi i canali arrivano a 1. Il campione successivo a basso livello verifica il rilascio graduale. |
| Silenzio e segnali in opposizione | Con d nullo e stato scarico, nessuna divisione per zero. I valori L = 0,7 e R = −0,7 restano invariati a guadagno unitario. |
| Blocchi uniformi e irregolari, incluso un blocco vuoto | Sullo stesso flusso di 1.024 campioni le finestre terminano dopo 512, 640, 768 e 896 campioni e alla fine del flusso. |
| Passa-alto Butterworth di ordine 6 a 120 Hz | Attenuazione teorica di circa 36,13 dB a 60 Hz a 44,1, 48 e 96 kHz. Un Side iniziale pari al Mid e poi raddoppiato ha solo circa 0,10 dB di margine rispetto al limite di −30 dB. |

Nel codice il valore d è già comprensivo di `Mix`, `Width` e correzione adattiva. Per il limite h si usa la versione istantanea. Il test di schedulazione verifica quali campioni chiudono un frame, senza eseguire una FFT.

## Riproduzione

Eseguire il blocco con Python 3 e NumPy dalla radice del repository. Si leggono i WAV senza modificarli. Ogni asserzione verifica un vincolo della tabella.

```python
import math
import wave
from pathlib import Path
import numpy as np

fs = 48000
alpha = math.exp(-1 / (fs * .05))

def uscita(b, d, G, last=1.):
    # B e d restano disponibili separatamente in P3
    base, extra = G * np.array(b), G * d
    room = max(0., 1. - max(abs(base)))
    h = min(1., room / abs(extra)) if extra else 1.
    v = base + np.array([h * extra, -h * extra])
    g = min(1. / max(1., max(abs(v))), 1. - (1. - last) * alpha)
    return g * v, h, g

for pair, d, G in [((.9,.9),.4,1.), ((.8,.8),.3,2.), ((.7,-.7),0.,1.),
                   ((.6,.2),-.3,1.), ((0.,0.),0.,1.)]:
    y,h,g = uscita(pair,d,G)
    assert np.isfinite(y).all() and max(abs(y)) <= 1.+1e-14
    assert abs(y.mean() - g*G*np.mean(pair)) < 1e-14
    print(pair, np.round(y, 4), round(h, 4), round(g, 4))

_,_,g0 = uscita((.8,.8),.3,2.)
_,_,g1 = uscita((.1,.1),0.,1.,g0)
assert g0 < g1 < 1.

# Le matrici di monitoraggio non fanno parte del rilevatore di correlazione.
B = np.array([.6,.2])
y,_,_ = uscita(B,.15,.8)
mono = np.full(2,y.mean())
assert np.allclose(mono, [.32,.32])
def monitor(Y, dry, check, bypass):
    heard = (1-check)*Y + check*Y.mean()
    return (1-bypass)*heard + bypass*dry

assert np.allclose(monitor(y,B,1.,0.),mono)
assert np.allclose(monitor(y,B,1.,1.),B)
assert np.allclose(monitor(y,B,0.,0.),y)
assert np.allclose(uscita(B,0.,.8)[0], .8*B)
for rate in (44100,48000,96000):
    q = math.tan(math.pi*60/rate) / math.tan(math.pi*120/rate)
    hp = q**6/math.sqrt(1+q**12)
    print(rate, "Hz, HP a 60 Hz", round(20*math.log10(hp),3), "dB")
    assert 20*math.log10(2*hp) <= -30

for name in ("voce", "chitarra", "pad"):
    def read(kind, count):
        with wave.open(str(Path("docs/audio") / f"{name}-{kind}.wav")) as f:
            assert (f.getframerate(),f.getsampwidth(),f.getnchannels()) == (fs,2,count)
            return np.frombuffer(f.readframes(f.getnframes()),"<i2").reshape(-1,count).T / 32768.
    x, = read("mono",1)
    l,r = read("stereo",2)
    s0 = (l-r)/2
    t = np.arange(len(x))/fs
    m = (.5+.5*np.cos(2*np.pi*.7*t))
    w = 1+np.sin(2*np.pi*.39*t)
    c = .75+.25*np.sin(2*np.pi*.1*t)
    d = m*w*c*s0
    err = np.max(np.abs(((x+d)+(x-d))/2-x))
    assert err < 1e-12
    print(name, len(x), "%.3g" % err)

# La pianificazione usa indici di campione, non il numero di blocchi.
def frame_ends(blocks):
    seen, result = 0, []
    for size in blocks:
        result.extend(n for n in range(seen+1, seen+size+1) if n>=512 and n%128==0)
        seen += size
    return result

assert frame_ends([128]*8) == frame_ends([1,0,510,200,313]) == [512,640,768,896,1024]
```

## Verifiche che richiedono il prototipo

Restano da misurare sul motore la latenza effettiva, il tempo CPU per blocco, il rapporto S/M a 60 Hz con movimento attivo e il comportamento del controllo con contenuti reali. Confrontare lo stesso ingresso a blocchi diversi e controllare campione per campione che le uscite coincidano a parità di automazione. Ascoltare attacchi, cambi di taglio, rilascio del limiter e bypass in cuffia e in mono. Per i risultati delle fasi successive, consultare le [misure delle prestazioni](fase-11/risultati.md) e le [verifiche di compatibilità](qa.md).
