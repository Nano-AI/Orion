#!/usr/bin/env python3
"""The Film tab's derived curves: stocks made from two published curves
rather than one. Offline; prints the tables `engine/src/pipe/FilmCurvesExotic.h`
holds. Standard library only.

    ./tools/film-curves.py

research/film-emulation.md §8 says why each is built this way:

1. **Cinema print.** A camera negative printed onto a print film: the
   negative's density takes light away from the printer, so the print's
   log exposure is c - D_neg, per layer, and the print's density is its own
   curve there. c is set per layer so a mid-grey on the negative prints at
   the print sheet's Laboratory Aim Density, as a laboratory times a print.
   The negative's Status M densities stand in for printing densities (Status
   M is designed to approximate print film's sensitivity, ISO 5-3).
2. **Cross-processed.** A slide developed in negative chemistry: the colour
   developer develops the latent image directly, so the dye forms where the
   reversal process's first developer would have made silver. Each layer's
   density is the slide's maximum minus its density at that exposure, on a
   clear base.
"""
import math
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
STOCKS_H = (ROOT / "engine/src/pipe/FilmStocks.h").read_text()

# Kodak VISION Color Print Film 2383, H-1-2383t (2015-07), p. 5: 1/500 s
# tungsten + Heat Absorbing Glass 2043 + Series 1700, ECP-2D, Status A.
# Vector paths. LAD: Status A 1.09, 1.06, 1.03 at 1.0 visual density (p. 3).
PRINT_2383 = [
    (-1.00, 0.04, 0.05, 0.10), (-0.80, 0.04, 0.05, 0.11), (-0.60, 0.04, 0.05, 0.12),
    (-0.40, 0.04, 0.06, 0.15), (-0.20, 0.05, 0.08, 0.21), (0.00, 0.06, 0.11, 0.36),
    (0.20, 0.08, 0.21, 0.62), (0.40, 0.13, 0.43, 1.11), (0.60, 0.24, 0.82, 1.91),
    (0.80, 0.46, 1.44, 2.83), (1.00, 0.96, 2.25, 3.52), (1.20, 1.79, 3.03, 3.85),
    (1.40, 2.70, 3.57, 4.00), (1.60, 3.41, 3.88, 4.06), (1.80, 3.80, 4.03, 4.09),
    (2.00, 4.00, 4.08, 4.11), (2.20, 4.09, 4.10, 4.11), (2.40, 4.11, 4.10, 4.11),
    (2.60, 4.12, 4.10, 4.11),
]
# Kodak VISION Premier Color Print Film 2393, H-1-2393t (1998-09), p. 5: the
# same exposure, ECP-2B, Status A. Same LAD.
PRINT_2393 = [
    (-0.70, 0.05, 0.05, 0.07), (-0.55, 0.05, 0.06, 0.08), (-0.40, 0.06, 0.06, 0.08),
    (-0.25, 0.07, 0.07, 0.09), (-0.10, 0.08, 0.09, 0.11), (0.05, 0.10, 0.12, 0.16),
    (0.20, 0.15, 0.18, 0.23), (0.35, 0.24, 0.32, 0.36), (0.50, 0.41, 0.55, 0.56),
    (0.65, 0.70, 0.88, 0.89), (0.80, 1.16, 1.34, 1.38), (0.95, 1.79, 1.92, 2.04),
    (1.10, 2.56, 2.61, 2.84), (1.25, 3.34, 3.35, 3.65), (1.40, 4.05, 4.06, 4.37),
    (1.55, 4.58, 4.65, 4.90), (1.70, 4.89, 5.06, 5.17), (1.85, 5.06, 5.30, 5.30),
    (2.00, 5.16, 5.42, 5.36), (2.15, 5.23, 5.49, 5.38), (2.30, 5.26, 5.53, 5.39),
]
LAD = (1.09, 1.06, 1.03)
# Clear-base density of the cross-processed slide: E100's own minimum.
XPRO_BASE = 0.15


def curve(name):
    m = re.search(r"inline constexpr Curve " + name + r"\{\d+, \{(.*?)\n\}\};", STOCKS_H, re.S)
    return [tuple(float(v) for v in p) for p in
            re.findall(r"\{(-?[\d.]+)f, \{(-?[\d.]+)f, (-?[\d.]+)f, (-?[\d.]+)f\}\}", m.group(1))]


def at(points, layer, x):
    """Monotone cubic (Fritsch and Carlson), flat past both ends: FilmModel.cpp's."""
    X = [p[0] for p in points]
    Y = [p[1 + layer] for p in points]
    n = len(X)
    if x <= X[0]:
        return Y[0]
    if x >= X[-1]:
        return Y[-1]
    k = 0
    while k < n - 2 and x > X[k + 1]:
        k += 1
    sec = lambda i: (Y[i + 1] - Y[i]) / (X[i + 1] - X[i])

    def tan(i):
        if i == 0:
            return sec(0)
        if i == n - 1:
            return sec(n - 2)
        a, b = sec(i - 1), sec(i)
        return 0.0 if a * b <= 0 else 2 * a * b / (a + b)

    h = X[k + 1] - X[k]
    t = (x - X[k]) / h
    return ((2 * t**3 - 3 * t**2 + 1) * Y[k] + (t**3 - 2 * t**2 + t) * h * tan(k) +
            (-2 * t**3 + 3 * t**2) * Y[k + 1] + (t**3 - t**2) * h * tan(k + 1))


def inverse(points, layer, d):
    """log H where a rising curve reaches density d (bisection)."""
    lo, hi = points[0][0], points[-1][0]
    for _ in range(60):
        mid = (lo + hi) / 2
        lo, hi = (mid, hi) if at(points, layer, mid) < d else (lo, mid)
    return (lo + hi) / 2


def printed(neg, neg_mid, print_curve, xs):
    c = [inverse(print_curve, k, LAD[k]) + at(neg, k, neg_mid) for k in range(3)]
    return [(x, *(at(print_curve, k, c[k] - at(neg, k, x)) for k in range(3))) for x in xs]


def crossed(slide, xs):
    top = [slide[0][1 + k] for k in range(3)]
    return [(x, *(XPRO_BASE + top[k] - at(slide, k, x) for k in range(3))) for x in xs]


def emit(name, rows):
    print(f"inline constexpr Curve {name}{{{len(rows)}, {{")
    for x, r, g, b in rows:
        print(f"    {{{x:.2f}f, {{{r:.2f}f, {g:.2f}f, {b:.2f}f}}}},")
    print("}};")


def main():
    v250d = curve("kVision3_250D")
    mid_250d = math.log10(0.8 / 250) + 1.26          # isoMid(250), FilmStocks.h
    xs = [-3.70 + 0.25 * i for i in range(20)]         # the negative's printed range
    print("// Vision3 250D printed on 2383, timed to LAD")
    emit("kPrint2383", printed(v250d, mid_250d, PRINT_2383, xs))
    print("// Vision3 250D printed on 2393, timed to LAD")
    emit("kPrint2393", printed(v250d, mid_250d, PRINT_2393, xs))
    print("// Ektachrome E100 developed in C-41")
    emit("kCrossE100", crossed(curve("kEktachromeE100"), [-2.75 + 0.25 * i for i in range(12)]))


if __name__ == "__main__":
    main()
