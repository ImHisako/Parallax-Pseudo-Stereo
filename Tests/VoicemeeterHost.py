"""VST2 x64. Riproduce il passaggio di stato dall'editor al motore di Equalizer APO.

Non apre il microfono, non installa APO e non richiede dispositivi Voicemeeter.
"""
import base64
import ctypes as c
from contextlib import contextmanager, ExitStack
import math
from pathlib import Path
import sys

from Vst2Host import Callback, Channels, Effect, Float, Ptr, host, test_editor


def read_profile(folder, bus, xt=False):
    profile_dir = folder / "Voicemeeter"
    if xt:
        profile_dir /= "XT"
    lines = (profile_dir / f"Parallax-{bus}.txt").read_text(encoding="utf-8").splitlines()
    assert len(lines) == 7
    assert lines[:4] == [f"Device: Voicemeeter Out {bus}", "Stage: capture",
                         "If: inputChannelCount >= 2 and outputChannelCount >= 2", "Channel: L R"]
    assert lines[5:] == ["Channel: all", "EndIf:"]
    prefix = (r'VSTPlugin: Library "C:\Program Files\EqualizerAPO\VSTPlugins\Parallax.dll" ChunkData "'
              if xt else "VSTPlugin: Library Parallax.dll ChunkData ")
    assert lines[4].startswith(prefix)
    payload = lines[4][len(prefix):]
    if xt:
        assert payload.endswith('"')
        payload = payload[:-1]
    state = base64.b64decode(payload, validate=True)
    assert 8 < len(state) <= 65536
    # Device accetta solo nomi contenenti tutte le parole del criterio.
    words = lines[0].partition(":")[2].lower().split()
    for candidate in ("B1", "B2", "B3", "A1", "A2"):
        label = f"Voicemeeter Out {candidate} (VB-Audio Voicemeeter VAIO)".lower()
        assert all(word in label for word in words) == (candidate == bus)
    return state


@contextmanager
def instance(dll, state, rate):
    handle = dll.VSTPluginMain(host)
    assert handle
    effect = handle.contents
    assert (effect.inputs, effect.outputs, effect.delay) == (2, 2, 0)

    def call(opcode, value=0, data=None, option=0, index=0):
        return effect.dispatch(handle, opcode, index, value, data, option)

    assert call(0)
    try:
        assert call(10, option=rate) and call(11, value=512)
        assert call(24, index=1, value=len(state), data=c.create_string_buffer(state))
        assert effect.get(handle, 30) == 1 and effect.get(handle, 31) == 1
        assert effect.get(handle, 8) == 1 and effect.get(handle, 18) == 0
        assert abs(effect.get(handle, 9) * 36 - 24 + 6.1) < 0.001
        yield handle, effect, call
    finally:
        call(1)


def configure(dll, state):
    with instance(dll, state, 48000) as (handle, effect, call):
        assert effect.get(handle, 32) == 0
        test_editor(call)  # Due aperture e chiusure, poi modifica e salvataggio.
        effect.set(handle, 32, 1)
        data = Ptr()
        size = call(23, index=1, data=c.byref(data))
        assert 0 < size <= 65536 and data
        return c.string_at(data, size)


def processing(dll, profiles, rate, reverse_b2):
    gain = 10 ** (-6.1 / 20)
    with ExitStack() as stack:
        # Le istanze audio non ricevono mai effEditOpen. I due bus convivono.
        buses = []
        block = Float * 512
        for i, state in enumerate(profiles):
            handle, effect, call = stack.enter_context(instance(dll, state, rate))
            assert effect.get(handle, 32) == int(i == 1 and reverse_b2)
            assert call(12, value=1)
            call(71)  # effStartProcess, opzionale
            amplitude = 0.25 if i == 0 else -0.5
            signal = block(*([amplitude] * 512))
            buses.append((handle, effect, call, amplitude, signal, Channels(block(), block())))
        t = 0
        for target in range(5):
            while t <= target * rate:
                n = min(512, target * rate + 1 - t)
                for i, (handle, effect, _, x, signal, out) in enumerate(buses):
                    effect.replace(handle, Channels(signal, signal), out, n)
                    for j in (0, n - 1):
                        left, right = out[0][j], out[1][j]
                        assert math.isclose((left + right) * 0.5, x * gain, abs_tol=1e-6)
                    if t + n == target * rate + 1:
                        if target in (1, 3):
                            assert abs(left - right) < 1e-5, (rate, i, target, left, right)
                        else:
                            right_only = (target != 2) != (i == 1 and reverse_b2)
                            assert (left if right_only else right) == 0, (rate, i, target, left, right)
                t += n
        for handle, effect, call, _, signal, out in buses:
            assert call(44, value=1)
            for _ in range(3):
                effect.replace(handle, Channels(signal, signal), out, 512)
            assert out[0][:512] == out[1][:512] == signal[:]
            call(72)  # effStopProcess
            assert call(12, value=0)


if __name__ == "__main__":
    if not __debug__ or c.sizeof(Ptr) != 8:
        raise RuntimeError("Usare Python x64 senza -O")
    root = Path(sys.argv[1]).resolve(strict=True)
    assert not list(root.rglob("*.exe"))
    assert list(root.rglob("*.dll")) == [root / "Parallax.dll"]
    dll = c.CDLL(str(root / "Parallax.dll"))
    dll.VSTPluginMain.argtypes = [Callback]
    dll.VSTPluginMain.restype = c.POINTER(Effect)
    b1, b2 = (read_profile(root, name) for name in ("B1", "B2"))
    xt = tuple(read_profile(root, name, xt=True) for name in ("B1", "B2"))
    assert xt == (b1, b2), "ChunkData diverso nei profili XT"
    processing(dll, xt, 48000, False)
    processing(dll, (b1, b2), 48000, False)
    edited = configure(dll, b2)
    for rate in (44100, 48000, 96000):
        processing(dll, (b1, edited), rate, True)
    print("VOICEMEETER_OK profiles=B1,B2,XT-B1,XT-B2 editor=closed state=restored isolation=ok")
