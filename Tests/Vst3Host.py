"""Test del bundle VST3 Windows prodotto da CMake in un host esterno."""

from pathlib import Path
import sys

import numpy as np
from pedalboard import load_plugin


def param(effect, name):
    key = name.lower()
    matches = [p for k, p in effect.parameters.items() if k == key or k.startswith(key + "_")]
    assert len(matches) == 1, (name, list(effect.parameters))
    return matches[0]


def render(effect, source, rate, size, reset):
    y = effect.process(source.copy(), sample_rate=rate, buffer_size=size, reset=reset)
    assert effect.reported_latency_samples == 0
    assert y.shape == source.shape and np.isfinite(y).all() and np.abs(y).max() <= 1
    error = np.max(np.abs(y.mean(axis=0) - source.mean(axis=0)))
    assert error < 1e-6, (rate, size, error)
    return y


def verify(bundle):
    # Il filtro Windows di Pedalboard 0.9.26 richiede un file .vst3.
    # Apri il modulo x64 in sede senza modificare il bundle per le DAW.
    module = bundle / "Contents" / "x86_64-win" / "Parallax.vst3"
    assert module.is_file(), module
    effect = load_plugin(str(module))
    assert effect.is_effect and not effect.is_instrument
    t = np.arange(16387, dtype=np.float64)
    x = (0.09 * np.cos(0.13 * t) + 0.04 * np.sin(0.37 * t)).astype(np.float32)
    dual = np.stack((x, x))
    stereo = np.stack((x, np.roll(x, 31) * 0.5))
    for rate, size in ((44100, 64), (48000, 127), (96000, 512), (48000, 128)):
        y = render(effect, dual, rate, size, True)
        assert np.max(np.abs(y[0] - y[1])) > 0.001, "VST3 inattivo"
        y = render(effect, stereo, rate, size, False)
        assert np.max(np.abs(y - stereo)) > 0.0001, "Segnale stereo non processato"

    param(effect, "Width").raw_value = 0.0
    dry = render(effect, stereo, 48000, 128, False)
    assert np.max(np.abs(dry[:, 2048:] - stereo[:, 2048:])) < 1e-6, "Width zero"
    param(effect, "Width").raw_value = 0.75
    param(effect, "Motion").raw_value = 0.45
    wet = render(effect, dual, 48000, 128, False)
    assert np.max(np.abs(wet[0, 2048:] - wet[1, 2048:])) > 0.001
    state = effect.raw_state
    assert state
    del effect

    restored = load_plugin(str(module))
    restored.raw_state = state
    y = render(restored, dual, 48000, 128, False)
    for name, value in (("Width", 0.75), ("Motion", 0.45)):
        actual = param(restored, name).raw_value
        assert abs(actual - value) < 1e-4, (name, actual, value)
    assert np.max(np.abs(y[0] - y[1])) > 0.001
    param(restored, "full_auto_pan").raw_value = 1.0
    signal = np.full((2, 200000), 0.125, dtype=np.float32)
    sweep = render(restored, signal, 48000, 127, True)
    for channel in sweep:
        assert np.count_nonzero(channel == 0) > 1000, "Estremo del pan non raggiunto"
    param(restored, "fixed_position").raw_value = 1.0
    for position, silent in ((0.0, 1), (1.0, 0)):
        param(restored, "voice_pan").raw_value = position
        fixed = render(restored, dual, 48000, 127, False)
        assert np.all(fixed[silent, 2048:] == 0), "Perdita sul canale escluso"
    param(restored, "fixed_position").raw_value = 0.0
    param(restored, "full_auto_pan").raw_value = 0.0
    for mode in (0.25, 0.5, 0.75, 1.0):
        param(restored, "spatial_mode").raw_value = mode
        scene = restored.process(dual.copy(), sample_rate=48000, buffer_size=127, reset=True)
        assert restored.reported_latency_samples == 0 and np.isfinite(scene).all()
        assert np.max(np.abs(scene[0] - scene[1])) > 0.001
        ratio = np.mean(scene.mean(axis=0)**2) / np.mean(x**2)
        assert abs(10 * np.log10(ratio)) <= 0.5
    param(restored, "spatial_mode").raw_value = 0.0
    for key in ("voice_motion", "voice_object_engine", "smart_guard"):
        param(restored, key).raw_value = 1.0
    param(restored, "trajectory").raw_value = 0.6
    stage = restored.process(dual.copy(), sample_rate=48000, buffer_size=128, reset=True)
    assert restored.reported_latency_samples == 0 and np.isfinite(stage).all()
    assert np.max(np.abs(stage[0] - stage[1])) > 0.001
    assert abs(10 * np.log10(np.mean(stage.mean(axis=0)**2) / np.mean(x**2))) < 0.5
    param(restored, "voice_motion").raw_value = 0.0
    assert param(restored, "voice_object_engine").raw_value == 1.0
    # Isola H in Chaos. Lascia riempire l'anello prima di verificare le
    # letture a ritardo costante, poi porta il suo livello a zero.
    param(restored, "voice_object_engine").raw_value = 0.0
    param(restored, "multi_voice_mode").raw_value = 1.0
    param(restored, "number_of_copies").raw_value = 1.0
    for letter in "abcdefg":
        param(restored, f"object_{letter}_level").raw_value = 0.0
    param(restored, "object_h_level").raw_value = 1.0
    param(restored, "object_h_delay").raw_value = 0.1
    render(restored, np.zeros((2, 48000), np.float32), 48000, 128, True)
    last = render(restored, dual, 48000, 128, False)
    assert np.max(np.abs(last[0, :1919] - last[1, :1919])) < 1e-6
    assert np.max(np.abs(last[0, 1920:] - last[1, 1920:])) > 0.001
    param(restored, "object_h_level").raw_value = 0.0
    centre = render(restored, dual, 48000, 127, False)
    assert np.max(np.abs(centre[0, 2048:] - centre[1, 2048:])) < 1e-6
    print("VST3_HOST_OK host=Pedalboard rates=3 state=ok latency=0 full_pan=ok spatial=ok scene=ok multi=ok")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Usare Python senza -O")
    verify(Path(sys.argv[1]).resolve(strict=True))
