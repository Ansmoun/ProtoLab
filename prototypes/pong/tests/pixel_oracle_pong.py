#!/usr/bin/env python3
import hashlib
import importlib.util
import sys
from pathlib import Path

spec = importlib.util.spec_from_file_location(
    "fps_png_oracle", Path(__file__).resolve().parents[2] / "fps" / "tests" / "pixel_oracle_procedural.py")
oracle = importlib.util.module_from_spec(spec)
spec.loader.exec_module(oracle)


def main():
    if len(sys.argv) != 4:
        raise SystemExit("uso: pixel_oracle_pong.py clasica.png procedural.png repeticion.png")
    classic_path, procedural_path, repeat_path = sys.argv[1:]
    cw, ch, cc, classic = oracle.read_png(classic_path)
    pw, ph, pc, procedural = oracle.read_png(procedural_path)
    assert (cw, ch) == (pw, ph), "dimensiones A/B"
    assert open(procedural_path, "rb").read() == open(repeat_path, "rb").read(), "doble render"
    colors = set()
    nonblack = 0
    differences = 0
    min_x, min_y, max_x, max_y = pw, ph, -1, -1
    for y in range(ph):
        for x in range(pw):
            a = classic[y][x * cc:x * cc + 3]
            b = procedural[y][x * pc:x * pc + 3]
            colors.add(tuple(b))
            if max(b) > 20:
                nonblack += 1
            if a != b:
                differences += 1
                min_x, min_y = min(min_x, x), min(min_y, y)
                max_x, max_y = max(max_x, x), max(max_y, y)
    assert nonblack > 10000 and len(colors) > 100, "escena vacia o monocromatica"
    assert differences > 100, "el modo procedural no cambia la escena"
    digest = hashlib.sha256(open(procedural_path, "rb").read()).hexdigest()
    print("oráculo Pong procedural: %dx%d colores=%d noNegros=%d diffA/B=%d bbox=%d,%d..%d,%d sha256=%s" %
          (pw, ph, len(colors), nonblack, differences, min_x, min_y, max_x, max_y, digest))


if __name__ == "__main__":
    main()
