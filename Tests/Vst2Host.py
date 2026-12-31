"""Host Windows x64 indipendente dalle definizioni C++ usate dalla DLL."""

import ctypes as c
from ctypes import wintypes as win
from pathlib import Path
import math
import os
import subprocess
import sys
import tempfile


Int, Word, Ptr, Float = c.c_int32, c.c_ssize_t, c.c_void_p, c.c_float
Channels = c.POINTER(Float) * 2
Callback = c.CFUNCTYPE(Word, Ptr, Int, Int, Word, Ptr, Float)
Process = c.CFUNCTYPE(None, Ptr, c.POINTER(c.POINTER(Float)), c.POINTER(c.POINTER(Float)), Int)
SetParameter = c.CFUNCTYPE(None, Ptr, c.c_uint32, Float)
GetParameter = c.CFUNCTYPE(Float, Ptr, c.c_uint32)
events = []
tempo_info = None


class Effect(c.Structure):
    _fields_ = [
        ("magic", Int), ("dispatch", Callback), ("add", Process),
        ("set", SetParameter), ("get", GetParameter), ("programs", Int), ("params", Int),
        ("inputs", Int), ("outputs", Int), ("flags", Int),
        ("reserved", Ptr * 2), ("delay", Int), ("quality", Int * 2), ("ratio", Float),
        ("plugin", Ptr), ("host", Ptr), ("uid", Int), ("version", Int),
        ("replace", Process),
    ]


@Callback
def host(effect, opcode, index, value, data, option):
    if opcode in (0, 7, 43, 44):
        events.append((opcode, index, value))
    if opcode == 7 and tempo_info is not None:
        return c.addressof(tempo_info)
    return {1: 2400, 16: 48000, 17: 128}.get(opcode, 0)


def test_editor(call):
    user = c.WinDLL("user32", use_last_error=True)
    user.CreateWindowExW.argtypes = [win.DWORD, win.LPCWSTR, win.LPCWSTR, win.DWORD,
                                     Int, Int, Int, Int, Ptr, Ptr, Ptr, Ptr]
    user.CreateWindowExW.restype = Ptr
    user.GetWindow.argtypes = [Ptr, win.UINT]
    user.GetWindow.restype = Ptr
    user.DestroyWindow.argtypes = [Ptr]
    parent = user.CreateWindowExW(0, "STATIC", "Parallax CI", 0, 0, 0, 800, 600, None, None, None, None)
    if not parent:
        raise c.WinError(c.get_last_error())
    try:
        for _ in range(2):
            bounds = c.POINTER(c.c_int16)()
            assert call(13, data=c.byref(bounds)) and bounds[2] > 0 and bounds[3] > 0
            assert call(14, data=parent)
            assert user.GetWindow(parent, 5), "Editor non collegato alla finestra host"
            assert call(15)
            assert not user.GetWindow(parent, 5), "Editor ancora aperto"
    finally:
        user.DestroyWindow(parent)


def test_audio(handle, effect):
    for frames in (0, 1, 64, 128, 513):
        vector = Float * (frames + 1)
        left = vector(*[1.0 if i == 0 else -0.25 for i in range(frames)])
        right = vector(*[0.5 if i % 2 else -0.5 for i in range(frames)])
        inputs = Channels(left, right)
        out_l, out_r = vector(), vector()
        out_l[frames] = out_r[frames] = 123.0
        outputs = Channels(out_l, out_r)
        expected = left[:frames], right[:frames]
        effect.replace(handle, inputs, outputs, frames)
        assert (out_l[:frames], out_r[:frames]) == expected
        effect.add(handle, inputs, outputs, frames)
        assert out_l[:frames] == [2 * x for x in left[:frames]]
        assert out_r[:frames] == [2 * x for x in right[:frames]]
        assert out_l[frames] == out_r[frames] == 123.0
        effect.replace(handle, inputs, inputs, frames)
        assert (left[:frames], right[:frames]) == expected
        effect.replace(handle, Channels(left, None), outputs, frames)
        assert out_l[:frames] == out_r[:frames] == left[:frames]


def test_parameters(handle, effect, call):
    global tempo_info
    names = [b"Width", b"Motion", b"Rate", b"Depth", b"Char", b"Bass",
             b"Trans", b"Safe", b"Mix", b"OutGain", b"Sync", b"Shape", b"Phase",
             b"Human", b"OneShot", b"Trigger", b"LowMov", b"HighMov", b"MonoChk"]
    names.extend(f"Curve{i}".encode() for i in range(1, 9))
    names.extend([b"Auto", b"Match", b"RefSM", b"FullPan", b"PanDpth", b"Reverse"])
    names.extend([b"Spatial", b"Azimuth", b"Elev", b"Neural", b"Guard", b"Live", b"RefTilt", b"LFE"])
    names.extend([b"Fixed", b"VcePan"])
    names.extend([b"Scene", b"Objects", b"VceMove", b"Smart", b"Path", b"Speed"])
    names.extend([b"Size", b"Focus", b"Doppler", b"Level", b"Pitch", b"Bright", b"Rhythm"])
    names.extend([b"MainAz", b"MainEl", b"MainDst"])
    names.extend([b"AAz", b"AEl", b"ADst", b"AVol", b"ADly", b"ATune", b"ASpin"])
    names.extend([b"BAz", b"BEl", b"BDst", b"BVol", b"BDly", b"BTune", b"BSpin"])
    names.extend([b"CAz", b"CEl", b"CDst", b"CVol", b"CDly", b"CTune", b"CSpin"])
    names.extend([b"RotMode", b"RotAcc", b"RotDir", b"Turns", b"RotGo"])
    names.extend([b"Multi", b"Copies", b"MVSync", b"MVAuto"])
    for letter in "DEFGH":
        names.extend((letter + suffix).encode() for suffix in ("Az", "El", "Dst", "Vol", "Dly", "Tune", "Spin"))
    for letter in "ABCDEFGH":
        names.extend([(letter + "Tilt").encode(), (letter + "Path").encode()])
    assert effect.flags & 32 and effect.params == len(names)
    for i, expected in enumerate(names):
        name = c.create_string_buffer(8)
        assert call(8, index=i, data=name) and name.value == expected
        assert call(26, index=i)
    assert not call(26, index=effect.params)
    events.clear()
    effect.set(handle, 0, 0.75)
    effect.set(handle, 30, 1)
    assert effect.get(handle, 30) == 1
    effect.set(handle, 30, 0)
    effect.set(handle, 9, 1 / 3)  # -12 dB
    effect.set(handle, 10, 0.6)
    assert abs(effect.get(handle, 0) - 0.75) < 1e-5
    chunk = Ptr()
    size = call(23, data=c.byref(chunk))
    assert 0 < size <= 65536
    saved = c.create_string_buffer(c.string_at(chunk, size))
    effect.set(handle, 0, 0.25)
    assert not call(24, value=4, data=saved)
    assert abs(effect.get(handle, 0) - 0.25) < 1e-5
    assert call(24, value=size, data=saved)
    assert abs(effect.get(handle, 0) - 0.75) < 1e-5
    assert not events, "Automazione rimandata al mittente"
    assert call(10, option=48000) and call(11, value=128) and call(12, value=1)
    try:
        signal = (Float * 1024)(*([0.5] * 1024))
        outputs = Channels((Float * 1024)(), (Float * 1024)())
        effect.set(handle, 9, 2 / 3)  # 0 dB
        effect.replace(handle, Channels(signal, signal), outputs, 1024)
        assert events and all(event == (7, 0, 1024) for event in events), "Tempo host non richiesto"
        for channel in outputs:
            assert 0.125 < channel[0] < 0.127
            assert all(channel[i] <= channel[i + 1] for i in range(959))
            assert abs(channel[959] - 0.5) < 1e-5 and abs(channel[1023] - 0.5) < 1e-5
        # VstTimeInfo x64 con BPM valido, poi ritorno alla modalità Free.
        tempo_info = (c.c_double * 11)()
        tempo_info[4] = 120.0
        c.c_int32.from_buffer(tempo_info, 84).value = 1 << 10
        events.clear()
        effect.replace(handle, Channels(signal, signal), outputs, 128)
        assert events == [(7, 0, 1024)]
        effect.set(handle, 10, 0.0)
        events.clear()
        effect.replace(handle, Channels(signal, signal), outputs, 128)
        assert not events, "Rate libero deve funzionare senza chiamate all'host"
    finally:
        tempo_info = None
        call(12, value=0)


def test_programs(handle, effect, call):
    programs = ["Init", "Vocal Close", "Vocal Wide", "Acoustic Guitar", "Synth Pad",
                "Drum Room", "Broadcast Safe", "Extreme FX"]
    assert effect.programs == len(programs)
    for i, expected in enumerate(programs):
        name = c.create_string_buffer(24)
        assert call(29, index=i, data=name) and name.value.decode() == expected
        assert call(2, value=i) and call(3) == i
        assert abs(effect.get(handle, 0) * 200 - [100, 60, 134, 112, 145, 118, 52, 184][i]) < 0.001
    assert not call(2, value=effect.programs)
    assert call(2, value=0) and call(3) == 0


def test_stereo(handle, effect, call):
    effect.set(handle, 8, 1.0)  # Mix al 100%
    effect.set(handle, 6, 0.0)  # Misura la coda senza protezione dei transienti
    assert call(10, option=48000) and call(11, value=128) and call(12, value=1)
    try:
        assert call(52) == 28800
        impulse = (Float * 2048)(0.25)
        outputs = Channels((Float * 2048)(), (Float * 2048)())
        effect.replace(handle, Channels(impulse, impulse), outputs, len(impulse))
        left, right = outputs
        assert abs(left[0] - right[0]) > 0.001
        assert max(abs(left[i] - right[i]) for i in range(1, 2048)) > 0.01
        assert all(abs((left[i] + right[i]) / 2 - impulse[i]) < 1e-6 for i in range(2048))
        effect.set(handle, 18, 1.0)  # Mono Check, dopo la rampa
        negative = (Float * 2048)(*([-0.25] * 2048))
        effect.replace(handle, Channels(impulse, negative), outputs, len(impulse))
        assert left[1024:2048] == right[1024:2048]
        assert all(abs(left[i] + 0.125) < 1e-6 for i in range(1024, 2048))
        effect.set(handle, 18, 0.0)
        effect.set(handle, 30, 1.0)
        effect.set(handle, 41, 1.0)  # Posizione fissa con Full Auto Pan attivo
        for value, expected in ((0.0, (-0.5, 0.0)), (1.0, (0.0, -0.5)), (0.5, (-0.25, -0.25))):
            effect.set(handle, 42, value)
            effect.replace(handle, Channels(negative, negative), outputs, len(negative))
            assert all((left[j], right[j]) == expected for j in range(1024, 2048)), "Posizione voce"
        assert call(44, value=1)
        effect.replace(handle, Channels(impulse, impulse), outputs, 2048)
        assert left[512:2048] == right[512:2048] == impulse[512:2048]
        assert call(44, value=0)
        effect.set(handle, 41, 0.0)
        effect.set(handle, 30, 0.0)
        for index in (43, 44, 45, 46):
            effect.set(handle, index, 1.0)
        effect.set(handle, 47, 0.6)
        voice = (Float * 2048)(*(0.1 * math.sin(i * 0.14) for i in range(2048)))
        for _ in range(6):
            effect.replace(handle, Channels(voice, voice), outputs, len(voice))
            assert all(math.isfinite(x) and abs(x) <= 1 for x in (*left[:2048], *right[:2048]))
        assert max(abs(left[i] - right[i]) for i in range(2048)) > 0.001
        effect.set(handle, 45, 0.0)
        assert effect.get(handle, 45) == 0 and effect.get(handle, 44) == 1
        for index in (43, 44, 46, 47):
            effect.set(handle, index, 0.0)
    finally:
        call(12, value=0)


def test_reconfigure(handle, effect, call):
    """Riattiva la stessa DLL e confronta i blocchi interni di varie dimensioni."""
    for bad_rate in (0, -48000, math.nan, math.inf):
        assert not call(10, option=bad_rate)
    assert not call(11, value=0) and not call(11, value=-1)
    assert call(2, value=4)
    frames = 4101
    array = Float * (frames + 1)
    dry = array(*(0.13 * math.cos(i * 0.13) for i in range(frames)))
    for rate in (48000, 44100, 96000, 192000, 48000):
        baseline = None
        for size in (128, 1, 257, 2048):
            assert call(10, option=rate) and call(11, value=size) and call(12, value=1)
            try:
                assert effect.delay == 0 and call(52) == round(rate * 0.6)
                left, right = array(), array()
                left[frames] = right[frames] = 123
                inputs = Channels(dry, None if size == 1 else dry)
                effect.replace(handle, inputs, Channels(left, right), frames)
                assert left[frames] == right[frames] == 123
                assert all(abs((left[i] + right[i]) * 0.5 - dry[i]) < 1e-6 for i in range(frames))
                assert any(abs(left[i] - right[i]) > 0.001 for i in range(frames))
                actual = bytes(left), bytes(right)
                if baseline is None:
                    baseline = actual
                assert actual == baseline, (rate, size, "Audio dipendente dal buffer VST2")
            finally:
                assert call(12, value=0)


def test_bridge(handle, effect, call, mic):
    """Usa i due canali prodotti dal Bridge e carica la DLL Windows della build."""
    with tempfile.TemporaryDirectory() as work:
        subprocess.run([mic, "--bridge-fixture"], cwd=work, check=True, timeout=30)
        data = (Path(work) / "bridge.f32").read_bytes()
    block = Float * 480
    assert len(data) == 2 * c.sizeof(block)
    left = block.from_buffer_copy(data)
    right = block.from_buffer_copy(data, c.sizeof(block))
    assert left[:] == right[:] == [0.25] * 480
    inputs = Channels(left, right)
    l, r = block(), block()
    outputs = Channels(l, r)
    # Full Auto Pan al 100%, 1 Hz, guadagno unitario. Nessun tempo dall'host.
    for index, value in ((30, 1), (31, 1), (8, 1), (2, 0.5), (9, 2 / 3)):
        effect.set(handle, index, value)
    assert call(10, option=48000) and call(11, value=128) and call(12, value=1)
    try:
        for k in range(101):
            effect.replace(handle, inputs, outputs, 480)
            assert all(abs(a + b - 0.5) < 1e-6 for a, b in zip(l, r)), "Livello mono alterato"
            if k in (0, 100):
                assert l[0] == 0 and abs(r[0] - 0.5) < 1e-6, "Destra"
            if k == 50:
                assert r[0] == 0 and abs(l[0] - 0.5) < 1e-6, "Sinistra"
        effect.set(handle, 31, 0)  # Pan Depth a zero durante il flusso
        for _ in range(3):
            effect.replace(handle, inputs, outputs, 480)
        assert all(abs(x - 0.25) < 1e-6 for x in (*l, *r)), "Controllo dal VST2"
        effect.set(handle, 31, 1)
        for _ in range(3):
            effect.replace(handle, inputs, outputs, 480)
        assert r[-1] > 0.45 and l[-1] < 0.05, "Pan non ripristinato"
        assert call(44, value=1)
        for _ in range(2):
            effect.replace(handle, inputs, outputs, 480)
        assert l[:] == left[:] and r[:] == right[:], "Bypass del VST2"
    finally:
        call(12, value=0)


def check_instance(library, previous=None, mic=None):
    handle = library.VSTPluginMain(host)
    assert handle
    effect = handle.contents
    assert effect.magic == 0x56737450 and effect.uid == 0x50726C78
    assert (effect.inputs, effect.outputs, effect.delay) == (2, 2, 0)
    assert effect.flags & 0x11 == 0x11 and effect.replace

    def call(opcode, value=0, data=None, option=0, index=0):
        return effect.dispatch(handle, opcode, index, value, data, option)

    assert call(0)
    try:
        if "PARALLAX_VERSION" in os.environ:
            major, minor, patch = map(int, os.environ["PARALLAX_VERSION"].split("."))
            expected = (major << 16) | (minor << 8) | patch
            assert effect.version == call(49) == expected, (effect.version, call(49), expected)
        if mic is not None:
            return test_bridge(handle, effect, call, mic)
        name = c.create_string_buffer(32)
        assert call(45, data=name) and name.value == b"Parallax"
        assert call(58) == 2400
        if previous is not None:
            data, values = previous
            assert call(24, value=len(data), data=c.create_string_buffer(data))
            assert all(abs(effect.get(handle, i) - v) < 1e-5 for i, v in enumerate(values))
        test_programs(handle, effect, call)
        test_editor(call)
        effect.set(handle, 8, 0.0)  # Trasparenza del dry, anche con buffer coincidenti
        for rate in (44100, 48000, 96000):
            assert call(10, option=rate)
            assert call(11, value=128)
            assert call(12, value=1)
            test_audio(handle, effect)
            assert call(12, value=0)
        test_parameters(handle, effect, call)
        test_stereo(handle, effect, call)
        test_reconfigure(handle, effect, call)
        effect.set(handle, 0, 0.37)
        effect.set(handle, 19, 0.25)
        chunk = Ptr()
        size = call(23, data=c.byref(chunk))
        assert 0 < size <= 65536 and chunk
        return c.string_at(chunk, size), [effect.get(handle, i) for i in range(effect.params)]
    finally:
        call(1)


if __name__ == "__main__":
    if not __debug__ or c.sizeof(Ptr) != 8:
        raise RuntimeError("Usare Python x64 senza -O")
    dll = c.CDLL(str(Path(sys.argv[1]).resolve(strict=True)))
    dll.VSTPluginMain.argtypes = [Callback]
    dll.VSTPluginMain.restype = c.POINTER(Effect)
    if len(sys.argv) == 3:
        check_instance(dll, mic=sys.argv[2])
    else:
        state = check_instance(dll)
        check_instance(dll, state)
    print("Parallax VST2 x64 OK")
