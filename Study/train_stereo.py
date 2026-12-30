"""Rigenera i pesi da descrittori sintetici. Richiede solo Python 3."""
import math
from pathlib import Path
import random

rng = random.Random(1470)
inputs, hidden = 6, 16


def example():
    # Frazione di acuti, attacchi, frazioni Side e tonalità.
    high, a, b, s, t, tone = [rng.random() for _ in range(inputs)]
    # Politica di progetto: aprire il corpo stabile e poco diffuso,
    # ridurre l'aggiunta sui toni puri e quando il Side esiste già.
    def gain(energy, onset, side):
        return (0.50 + 0.62 * math.sqrt(energy)) * (1 - 0.8 * onset) * (1 - 0.72 * side) * (1 - 0.17 * tone)
    return [high, a, b, s, t, tone, 1.0], [gain(1-high, a, s), gain(high, b, t)]


def layer(n, m):
    return [[rng.uniform(-0.45, 0.45) for _ in range(n)] for _ in range(m)]


def dot(x, y):
    return sum(a*b for a, b in zip(x, y))


w = layer(inputs+1, hidden)
v = layer(hidden+1, 2)


def evaluate(x, target, step=0):
    h = [max(0.0, dot(x, row)) for row in w] + [1.0]
    error = [dot(h, row)-y for row, y in zip(v, target)]
    if step:
        for i, row in enumerate(w):
            if h[i] <= 0:
                continue
            gradient = step * (v[0][i]*error[0] + v[1][i]*error[1])
            for j, value in enumerate(x):
                row[j] -= gradient*value
        for row, e in zip(v, error):
            for j, value in enumerate(h):
                row[j] -= step*e*value
    return dot(error, error) / 2


for k in range(120000):
    evaluate(*example(), step=0.035/(1+k/15000))
rmse = math.sqrt(sum(evaluate(*example()) for _ in range(4096))/4096)
print(f"Validation RMSE = {rmse:.6f}")
if rmse > 0.045:
    raise ValueError("Errore di validazione oltre soglia")

path = Path(__file__).resolve().parents[1] / "DSP" / "StereoWeights.h"
with path.open("w", encoding="utf-8", newline="\n") as out:
    out.write("// Generato da Study/train_stereo.py. Ultima colonna: bias.\n#pragma once\n")
    out.write("namespace parallax::weights\n{\n")
    for name, matrix in (("hidden", w), ("output", v)):
        out.write(f"    inline constexpr float {name}[][{len(matrix[0])}] {{\n")
        for row in matrix:
            out.write("        { " + ", ".join(f"{n:.9f}f" for n in row) + " },\n")
        out.write("    };\n")
    out.write("}\n")
