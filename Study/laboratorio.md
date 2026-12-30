# Laboratorio di verifica su WAV

Il codice confronta quattro costruzioni DSP sui [tre ingressi mono di Parallax](../docs/prodotto.md) e misura a parte i relativi WAV stereo di riferimento. Funziona dalla radice del repository con Python 3 e NumPy. Si può incollare il blocco in un interprete o salvarlo in un file temporaneo. Non scrive audio né modifica il sistema.

## Condizioni

WAV PCM16 a 48 kHz, float64 in elaborazione, stato iniziale a zero e analisi limitata ai campioni della traccia, senza coda aggiunta. Per le misure non si normalizzano i risultati. Il picco è il massimo assoluto sui campioni dei due canali, in dBFS. Il confronto non stima la CPU del plugin. Le prove con plugin reali sono riportate [a parte](09-benchmark.md).

| Configurazione | Voce | Chitarra | Pad |
| --- | ---: | ---: | ---: |
| Riferimento stereo | 0,000 | 0,000 | 0,000 |
| Haas, 10 ms a destra | −2,920 | −4,482 | −1,540 |
| Comb, ±0,4 e 10 ms | 0,000 | 0,000 | 0,000 |
| All-pass direttamente su L/R | −2,121 | −0,786 | −2,494 |
| All-pass sul Side, Mid originale | 0,000 | 0,000 | 0,000 |

Ogni valore è `20 log10(RMS(M)/RMS(x))` in dB. Il limite di ±0,5 dB viene superato in tutte e tre le prove Haas e in tutte e tre le prove all-pass dirette. Dove il centro è preservato, il codice verifica anche il massimo errore campione per campione.

## Codice riproducibile

```python
from pathlib import Path
import wave
import numpy as np

fs = 48000
audio = Path("docs/audio")
def read(name, channels):
    with wave.open(str(audio / (name + ".wav"))) as f:
        assert (f.getframerate(), f.getnchannels(), f.getsampwidth()) == (fs, channels, 2)
        return np.frombuffer(f.readframes(f.getnframes()), "<i2").reshape(-1, channels).T / 32768.

def rms(x):
    return np.sqrt(np.mean(x*x))

def db(x):
    return 20*np.log10(max(x, 1e-14))

def delay(x, d):
    return np.r_[np.zeros(d), x[:-d]]

def cascade(x, sections):
    for d, g in sections:
        # y[n] = g*x[n] + x[n-d] - g*y[n-d]
        y = g*x + delay(x, d)
        for i in range(d, len(y)):
            y[i] -= g*y[i-d]
        x = y
    return x

def measure(tag, x, left, right):
    m, s = (left+right)/2, (left-right)/2
    rho = np.corrcoef(left, right)[0, 1]
    result = [db(rms(m)/rms(x)), db(rms(s)/rms(m)), rho,
              db(max(abs(left).max(), abs(right).max()))]
    print(tag, *("%.3f" % a for a in result))
    return np.max(np.abs(m-x))

for name in ("voce", "chitarra", "pad"):
    x, = read(name+"-mono", 1)
    l, r = read(name+"-stereo", 2)
    print(name, "delta M, S/M, rho, picco")
    assert measure("riferimento", x, l, r) == 0
    d = delay(x, 480)
    measure("Haas", x, x, d)
    assert measure("comb", x, x+.4*d, x-.4*d) < 1e-12
    a = cascade(x, [(31,.5), (73,-.6), (137,.4)])
    b = cascade(x, [(43,-.45), (89,.55), (113,-.35)])
    measure("AP-LR", x, a, b)
    s = .4*(a-b)/2
    assert measure("AP-MS", x, x+s, x-s) < 1e-12
    # Finestre consecutive di 50 ms, mute se un canale scende sotto -60 dBFS RMS.
    w = 2400
    L, R = (v[:len(v)//w*w].reshape(-1, w) for v in (l, r))
    rho = [np.corrcoef(u,v)[0,1] for u,v in zip(L,R)
           if min(rms(u),rms(v)) > .001 and min(u.std(),v.std()) > 1e-9]
    print("rho p05/p50/p95", np.round(np.percentile(rho, [5,50,95]), 3))

for fc in (120, 150):
    for f in (60, fc):
        q = np.tan(np.pi*f/fs)/np.tan(np.pi*fc/fs)
        print("LR4", fc, f, round(db(q**4/(1+q**4)), 3))

for tau_ms in (1, 25):
    a = np.exp(-1/(fs*.001*tau_ms))
    print("inv. a 2 ms", tau_ms, round(1-a**96, 4))

q = np.tan(np.pi*60/fs)/np.tan(np.pi*120/fs)
print("Butterworth 6", round(db(q**6/np.sqrt(1+q**12)), 3))
t = np.arange(fs)/fs
sine = np.sin(2*np.pi*1000*t)
for lag in (12,24):
    delayed = np.roll(sine, lag)
    print("ritardo", lag, "rho", round(np.corrcoef(sine,delayed)[0,1],3),
          "RMS mono", round(rms((sine+delayed)/2), 5))
print("ILD", round(db(1.2/.8),3), "rho", round(np.corrcoef(1.2*sine,.8*sine)[0,1],3))
```

Le prove finali calcolano la risposta teorica dei passa-alto digitali con trasformazione bilineare, la risposta al gradino dei due inseguitori e l'effetto di ritardo e bilanciamento su un tono periodico. La misura di correlazione usa Pearson sulla traccia intera e su finestre non sovrapposte dei soli riferimenti. Il valore −280 dB è il pavimento numerico della funzione `db`.

Per confrontare il futuro motore con queste prove separare sempre tre verifiche. La prima riguarda l'errore del Mid, la seconda il carattere del Side a pari volume di ascolto, la terza la capacità di elaborare ogni blocco entro la scadenza con l'ingresso microfonico attivo.
