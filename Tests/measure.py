"""Misure offline. I WAV locali non vengono inviati alla CI."""

import argparse
import subprocess
import tempfile
import wave
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont


def rms(x):
    return np.sqrt(np.mean(np.square(x)))


def db(value):
    return 20 * np.log10(max(1.e-12, value))


def write_wav(path, samples):
    with wave.open(str(path), "wb") as stream:
        stream.setparams((samples.shape[1], 2, 48000, 0, "NONE", ""))
        stream.writeframes(np.rint(samples * 32768).clip(-32768, 32767).astype("<i2").tobytes())


def read_mono(path):
    with wave.open(str(path), "rb") as stream:
        if (stream.getnchannels(), stream.getframerate(), stream.getsampwidth()) != (1, 48000, 2):
            raise ValueError(f"{path} richiede PCM16 mono a 48 kHz")
        return np.frombuffer(stream.readframes(stream.getnframes()), "<i2") / 32768.0


def font(size, bold=False):
    for family in (("segoeuib.ttf", "DejaVuSans-Bold.ttf") if bold else ("segoeui.ttf", "DejaVuSans.ttf")):
        try:
            return ImageFont.truetype(family, size)
        except OSError:
            pass
    return ImageFont.load_default()


def draw_scope(image, column, title, mid, side, rho):
    # Le densità logaritmiche rappresentano tutti i campioni. Stessa scala sui due assi.
    size, pad = 356, 34
    x0, y0 = pad + column * (size + pad), 146
    density = np.histogram2d(mid, side, bins=size, range=((-0.75, 0.75), (-0.75, 0.75)))[0][::-1]
    strength = np.log1p(density) / np.log1p(density.max())
    ink = np.array([14, 25, 38]) + strength[:, :, None] ** 0.55 * np.array([96, 219, 171])
    image.paste(Image.fromarray(ink.astype("uint8")), (x0, y0))
    draw = ImageDraw.Draw(image, "RGBA")
    draw.text((x0, 100), title, font=font(23, True), fill="#f3f6fb")
    cx, cy = x0 + size // 2, y0 + size // 2
    for dx, dy in ((1, 0), (0, 1), (1, 1), (1, -1)):
        draw.line((cx - dx * 155, cy - dy * 155, cx + dx * 155, cy + dy * 155), (207, 220, 244, 68))
    for label, x, y in (("M", cx, y0 + 14), ("S", x0 + size - 13, cy),
                        ("L", x0 + size - 16, y0 + 14), ("R", x0 + 16, y0 + 14)):
        draw.text((x, y), label, font=font(14, True), anchor="mm", fill="#b7c8df")
    draw.text((x0, 518), f"Correlazione L/R   {rho:.3f}", font=font(19, True), fill="#70ead1")
    draw.text((x0, 551), f"Side / Mid   {db(rms(side) / rms(mid)):+.2f} dB",
              font=font(18), fill="#c6d3e2")


def analyse(renderer, source, out):
    out.mkdir(exist_ok=True, parents=True)
    image = Image.new("RGB", (1204, 658), "#09121f")
    draw = ImageDraw.Draw(image)
    draw.text((34, 20), "Parallax    /    Goniometro", font=font(32, True), fill="#f3f6fb")
    draw.text((35, 67), "48 kHz     Natural     Width 100%     Mix 100%     Bass Mono 120 Hz     Output Gain 0 dB",
              font=font(17), fill="#b7c8df")
    draw.text((34, 608), "Asse verticale M = (L + R) / 2      Asse orizzontale S = (L - R) / 2      "
              "Scala comune da -0,75 a +0,75. Il verde indica la densità dei campioni.",
              font=font(16), fill="#b7c8df")
    for idx, (name, title) in enumerate((("voce", "Voce parlata"), ("chitarra", "Chitarra acustica"),
                                         ("pad", "Synth pad"))):
        mono = read_mono(source / (name + "-mono.wav"))
        with tempfile.TemporaryDirectory() as work:
            input_file, output_file = Path(work) / "in.raw", Path(work) / "out.raw"
            mono.astype("<f4").tofile(input_file)
            subprocess.run([str(renderer.resolve()), str(input_file), str(output_file)], check=True)
            data = np.fromfile(output_file, dtype="<f4").reshape(len(mono), 2).astype(float)
        left, right = data.T
        mid, side = 0.5 * (left + right), 0.5 * (left - right)
        peak = np.max(np.abs(data))
        error = np.max(np.abs(mid - mono))
        delta = db(rms(mid) / rms(mono))
        rho = np.corrcoef(left, right)[0, 1]
        print(f"{name}  rho={rho:.5f}  S/M={db(rms(side)/rms(mid)):.3f} dB  "
              f"picco={db(peak):.3f} dBFS  deltaM={delta:.8f} dB  errore={error:.3g}  "
              f"salto max={np.max(np.abs(np.diff(data, axis=0))):.5f}")
        if (not np.isfinite(data).all() or peak >= 1 or abs(delta) > 0.5 or error > 1.e-6
                or rms(side) < 1.e-4 or not 0 < rho < 1):
            raise ValueError(f"Misura fuori tolleranza su {name}")
        if np.max(np.abs(np.stack((mid, side)))) > 0.75:
            raise ValueError("Estendere la scala comune del goniometro")
        draw_scope(image, idx, title, mid, side, rho)
        write_wav(out / f"{name}-parallax.wav", data)
        folded = out / f"{name}-somma.wav"
        write_wav(folded, mid[:, None])
        if not np.array_equal(read_mono(folded), mono):
            raise ValueError(f"Somma PCM16 diversa dall'ingresso su {name}")
    image.save(out / "goniometro.png")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("renderer", type=Path)
    parser.add_argument("--source", type=Path, default=Path("docs/audio"))
    parser.add_argument("--out", type=Path, default=Path("build/ascolti"))
    args = parser.parse_args()
    analyse(args.renderer, args.source, args.out)
