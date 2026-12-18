#!/usr/bin/env python3
"""Each film stock's exposure matrix: how much of a Rec.2020 primary each of
its layers sees. Offline; prints the table `engine/src/pipe/FilmStocks.h` holds.

    pip install colour-science numpy
    ./tools/film-matrices.py

research/film-emulation.md says what this is for and where every number below
came from. In short:

1. **A primary becomes a spectrum** by the smoothest reflectance whose colour
   under D65 is that primary (Burns, "Numerical methods for smoothest
   reflectance reconstruction", Color Res. Appl. 45(1), 2020: the LLSS method,
   which is linear, so three primaries span every colour). The light reaching
   the film is D65 times that reflectance.
2. **A layer's exposure** is that light weighted by the layer's spectral
   sensitivity, read off the manufacturer's datasheet curve (log sensitivity
   against wavelength) at the wavelengths printed below.
3. **Rows are normalised** so Rec.2020 white exposes every layer equally:
   white balance stays the photographer's, and a tungsten stock does not turn
   daylight blue behind the Temperature slider's back.

The datasheet points were read by eye from the published graphs (2026-12-18),
about +-0.05 log units; they are the honest limit of this table.
"""
import colour
import numpy as np

WL = np.arange(380, 731, 5, dtype=float)

# log10 sensitivity, (nm, value) per layer: blue-, green-, red-sensitive.
STOCKS = {
    # Kodak VISION3 500T 5219/7219, H-1-5219t (2015-07), D = 0.2 above Dmin.
    "vision3_500t": [
        [(370, 2.5), (400, 3.2), (450, 3.07), (465, 3.07), (500, 2.2), (530, 0.95)],
        [(450, 1.05), (470, 1.35), (490, 2.0), (500, 2.25), (525, 2.55), (550, 2.78), (570, 2.45), (585, 2.0), (600, 0.83)],
        [(548, 0.62), (569, 1.35), (590, 2.14), (604, 2.18), (620, 2.42), (640, 2.35), (654, 2.47), (679, 1.69)],
    ],
    # Kodak Professional Portra 400, E-4050 (2025-01).
    "portra_400": [
        [(380, 1.72), (400, 2.62), (430, 2.55), (450, 2.5), (465, 2.6), (480, 2.2), (500, 1.27), (520, 0.3)],
        [(390, 1.2), (400, 1.55), (450, 1.32), (470, 1.4), (490, 1.9), (500, 2.05), (530, 2.3), (550, 2.55), (570, 2.3), (580, 2.1), (600, 0.65)],
        [(490, 0.4), (520, 0.8), (550, 0.8), (570, 1.3), (590, 2.0), (610, 2.3), (630, 2.4), (650, 2.63), (665, 2.0), (680, 0.7)],
    ],
    # Kodak Professional Ektar 100, E-4046 (2025-01).
    "ektar_100": [
        [(380, 1.1), (395, 1.9), (400, 2.0), (420, 2.05), (440, 2.08), (450, 2.02), (470, 2.14), (480, 1.9), (490, 1.2), (495, 0.35)],
        [(395, 0.82), (405, 0.98), (420, 0.92), (440, 0.7), (450, 0.6), (470, 0.62), (480, 0.9), (490, 1.2), (500, 1.38), (520, 1.6), (545, 1.85), (560, 1.75), (575, 1.4), (585, 0.35)],
        [(555, 0.18), (565, 0.38), (575, 0.5), (580, 1.2), (590, 1.5), (600, 1.72), (620, 1.78), (640, 1.92), (650, 2.05), (660, 1.85), (675, 1.2), (685, 0.85), (695, 0.3)],
    ],
    # Fujifilm Fujichrome Velvia 50, PIB 163AR0128B, relative log, Dmin + 1.0.
    "velvia_50": [
        [(390, -0.30), (400, 0.33), (410, 0.53), (420, 0.57), (430, 0.55), (440, 0.49), (455, 0.58), (460, 0.51), (470, 0.27), (480, -0.09), (490, -0.5), (495, -0.8)],
        [(487, -0.72), (500, -0.22), (510, -0.06), (520, 0.09), (530, 0.27), (540, 0.48), (550, 0.56), (560, 0.46), (570, 0.43), (575, 0.46), (580, 0.27), (585, -0.2), (590, -0.75)],
        [(580, -0.8), (590, -0.30), (600, -0.19), (610, -0.14), (620, -0.01), (630, 0.22), (640, 0.46), (650, 0.56), (660, 0.38), (670, -0.06), (680, -0.3), (690, -0.6)],
    ],
}
# Kodak Professional Tri-X 400, F-4017 (2021-10), D = 1.0 above fog: one layer.
TRI_X = [(380, 2.72), (400, 2.70), (450, 2.58), (480, 2.38), (500, 2.22), (520, 2.30), (550, 2.40), (575, 2.46),
         (600, 2.37), (620, 2.42), (635, 2.30), (645, 1.6), (655, 0.8), (665, 0.0)]


def sensitivity(points):
    """Linear sensitivity on WL; zero outside the printed curve, which already
    ends one to three log units below its peak."""
    nm, logs = np.array(points, dtype=float).T
    s = np.interp(WL, nm, 10.0 ** logs, left=0.0, right=0.0)
    return s / s.max()


def basis():
    """Columns: the light D65 reflects off the smoothest reflectance of each Rec.2020 primary."""
    shape = colour.SpectralShape(WL[0], WL[-1], 5)
    cmfs = colour.MSDS_CMFS["CIE 1931 2 Degree Standard Observer"].copy().align(shape).values
    d65 = colour.SDS_ILLUMINANTS["D65"].copy().align(shape).values
    T = (cmfs * d65[:, None]).T / np.sum(cmfs[:, 1] * d65)       # reflectance -> XYZ, white Y = 1
    n = len(WL)
    D = np.diff(np.eye(n), axis=0)
    kkt = np.block([[2 * D.T @ D, T.T], [T, np.zeros((3, 3))]])
    rgb_to_xyz = colour.RGB_COLOURSPACES["ITU-R BT.2020"].matrix_RGB_to_XYZ
    cols = []
    for j in range(3):
        xyz = rgb_to_xyz @ np.eye(3)[j]
        rho = np.linalg.solve(kkt, np.concatenate([np.zeros(n), xyz]))[:n]
        cols.append(rho * d65)
    return np.array(cols).T                                         # (n, 3)


def main():
    B = basis()
    print("// Generated by tools/film-matrices.py. Rows: red-, green-, blue-sensitive layer;")
    print("// columns: Rec.2020 R, G, B. Each row sums to 1 (white exposes every layer equally).")
    for name, layers in STOCKS.items():
        M = np.array([sensitivity(p) @ B for p in reversed(layers)])
        M /= M.sum(axis=1, keepdims=True)
        rows = ", ".join("{" + ", ".join(f"{v:.5f}f" for v in row) + "}" for row in M)
        print(f"// {name}\n{{{rows}}},")
    w = sensitivity(TRI_X) @ B
    w /= w.sum()
    print("// tri_x_400 (one layer): " + ", ".join(f"{v:.5f}f" for v in w))


if __name__ == "__main__":
    main()
