"""Host Windows x64 indipendente dalle definizioni C++ usate dalla DLL."""

import ctypes as c
from ctypes import wintypes as win
from pathlib import Path
import sys


Int, Word, Ptr, Float = c.c_int32, c.c_ssize_t, c.c_void_p, c.c_float
Channels = c.POINTER(Float) * 2
Callback = c.CFUNCTYPE(Word, Ptr, Int, Int, Word, Ptr, Float)
Process = c.CFUNCTYPE(None, Ptr, c.POINTER(c.POINTER(Float)), c.POINTER(c.POINTER(Float)), Int)


class Effect(c.Structure):
    _fields_ = [
        ("magic", Int), ("dispatch", Callback), ("add", Process),
        ("set", Ptr), ("get", Ptr), ("programs", Int), ("params", Int),
        ("inputs", Int), ("outputs", Int), ("flags", Int),
        ("reserved", Ptr * 2), ("delay", Int), ("quality", Int * 2), ("ratio", Float),
        ("plugin", Ptr), ("host", Ptr), ("uid", Int), ("version", Int),
        ("replace", Process),
    ]


@Callback
def host(effect, opcode, index, value, data, option):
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


def check_instance(library):
    handle = library.VSTPluginMain(host)
    assert handle
    effect = handle.contents
    assert effect.magic == 0x56737450 and effect.uid == 0x50726C78
    assert (effect.inputs, effect.outputs, effect.delay) == (2, 2, 0)
    assert effect.flags & 0x11 == 0x11 and effect.replace

    def call(opcode, value=0, data=None, option=0):
        return effect.dispatch(handle, opcode, 0, value, data, option)

    assert call(0)
    try:
        name = c.create_string_buffer(32)
        assert call(45, data=name) and name.value == b"Parallax"
        assert call(58) == 2400
        test_editor(call)
        for rate in (44100, 48000, 96000):
            assert call(10, option=rate)
            assert call(11, value=128)
            assert call(12, value=1)
            test_audio(handle, effect)
            assert call(12, value=0)
    finally:
        call(1)


if __name__ == "__main__":
    if not __debug__ or c.sizeof(Ptr) != 8:
        raise RuntimeError("Usare Python x64 senza -O")
    dll = c.CDLL(str(Path(sys.argv[1]).resolve(strict=True)))
    dll.VSTPluginMain.argtypes = [Callback]
    dll.VSTPluginMain.restype = c.POINTER(Effect)
    check_instance(dll)
    check_instance(dll)
    print("Parallax VST2 x64 OK")
