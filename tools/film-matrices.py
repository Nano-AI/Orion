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
    # Kodak Professional Portra 800, E-4040 (2016-02), D = 0.2 above Dmin.
    "portra_800": [
        [(370, 1.25), (380, 1.66), (390, 2.11), (400, 2.61), (410, 2.71), (420, 2.65), (430, 2.63), (440, 2.59), (449, 2.53), (460, 2.56), (473, 2.67), (480, 2.44), (490, 1.91), (500, 1.39), (510, 0.74), (520, 0.27), (525, 0.07)],
        [(390, 0.93), (400, 1.36), (405, 1.40), (410, 1.37), (420, 1.31), (430, 1.27), (441, 1.18), (450, 1.20), (462, 1.28), (470, 1.26), (480, 1.61), (490, 2.11), (500, 2.32), (510, 2.39), (520, 2.49), (530, 2.62), (540, 2.75), (547, 2.82), (560, 2.77), (570, 2.60), (580, 2.43), (590, 1.69), (600, 0.62), (605, 0.24)],
        [(490, 0.26), (500, 0.38), (510, 0.57), (520, 0.75), (530, 0.79), (540, 0.81), (550, 0.90), (560, 1.13), (570, 1.27), (580, 1.84), (590, 2.30), (600, 2.44), (610, 2.54), (620, 2.61), (630, 2.67), (640, 2.81), (650, 2.90), (659, 2.94), (670, 2.42), (680, 2.04), (690, 1.62), (700, 0.67), (705, 0.22)],
    ],
    # Kodak Gold 200, E-7022 (2016-02), D = 0.2 above Dmin. The red layer runs
    # below the printed 0.0 between 460 and 485 nm; held at 0.0 there.
    "gold_200": [
        [(370, 0.86), (380, 1.19), (390, 1.56), (400, 1.99), (412, 2.12), (420, 2.09), (426, 2.08), (441, 2.16), (449, 2.12), (460, 2.18), (469, 2.36), (480, 2.06), (490, 0.99), (500, 0.39), (510, 0.01)],
        [(380, 0.54), (390, 0.89), (400, 1.23), (404, 1.25), (410, 1.22), (420, 1.13), (430, 1.03), (440, 0.94), (450, 0.92), (460, 0.92), (470, 0.94), (480, 1.15), (490, 1.47), (500, 1.66), (510, 1.75), (520, 1.86), (530, 2.02), (540, 2.18), (549, 2.24), (560, 2.16), (570, 1.92), (580, 1.53), (590, 0.72), (600, 0.05)],
        [(390, 0.34), (402, 0.62), (410, 0.54), (420, 0.40), (430, 0.25), (440, 0.11), (450, 0.03), (460, 0.00), (485, 0.00), (490, 0.09), (500, 0.20), (510, 0.29), (520, 0.40), (530, 0.46), (540, 0.53), (550, 0.62), (560, 0.77), (570, 0.89), (580, 1.17), (590, 1.38), (600, 1.52), (610, 1.63), (620, 1.76), (630, 1.88), (640, 2.06), (653, 2.22), (660, 2.17), (670, 1.65), (680, 1.17), (690, 0.79)],
    ],
    # Kodak UltraMax 400, E-7023 (2016-02), D = 0.2 above Dmin.
    "ultramax_400": [
        [(365, 1.23), (370, 1.37), (380, 1.74), (390, 2.12), (400, 2.57), (410, 2.68), (420, 2.64), (430, 2.64), (439, 2.66), (452, 2.57), (460, 2.58), (471, 2.70), (480, 2.42), (490, 1.78), (500, 1.14), (510, 0.65), (520, 0.21), (525, 0.02)],
        [(390, 0.79), (400, 1.13), (404, 1.16), (410, 1.12), (420, 1.04), (430, 0.97), (440, 0.89), (445, 0.87), (450, 0.89), (460, 0.94), (470, 0.98), (480, 1.32), (490, 1.87), (500, 2.10), (510, 2.20), (520, 2.33), (530, 2.48), (540, 2.61), (549, 2.69), (560, 2.62), (570, 2.44), (580, 2.22), (590, 1.33), (600, 0.27)],
        [(485, 0.17), (490, 0.28), (500, 0.43), (510, 0.59), (520, 0.75), (530, 0.81), (540, 0.83), (550, 0.93), (560, 1.15), (570, 1.27), (580, 1.70), (590, 2.01), (600, 2.13), (610, 2.23), (620, 2.34), (630, 2.43), (640, 2.60), (652, 2.71), (660, 2.64), (670, 2.21), (680, 1.77), (690, 1.38), (700, 0.49)],
    ],
    # Fujicolor Superia X-TRA 400, AF3-151E, D = 1.0 above Dmin, relative log
    # (the axis is unnumbered; one log unit is marked). The fourth,
    # cyan-sensitive layer is left out: it forms no image of its own.
    "superia_xtra_400": [
        [(400, 0.98), (405, 1.19), (410, 1.30), (420, 1.38), (430, 1.39), (440, 1.39), (450, 1.41), (460, 1.48), (470, 1.58), (475, 1.58), (480, 1.51), (485, 1.34), (490, 0.98), (495, 0.25), (500, 0.02)],
        [(471, -0.28), (475, -0.07), (480, 0.15), (490, 0.52), (500, 0.77), (510, 0.92), (520, 1.02), (530, 1.21), (540, 1.37), (550, 1.48), (555, 1.51), (560, 1.50), (570, 1.35), (575, 1.06), (580, 0.64), (585, 0.20), (588, -0.12)],
        [(564, 0.01), (570, 0.30), (580, 0.71), (590, 0.98), (600, 1.14), (610, 1.21), (620, 1.23), (630, 1.24), (640, 1.19), (645, 1.04), (650, 0.81), (655, 0.56), (660, 0.29), (666, -0.02)],
    ],
    # Fujicolor Superia 1600, AF3-145E, as Superia X-TRA 400.
    "superia_1600": [
        [(385, 0.14), (390, 0.41), (395, 0.76), (400, 1.05), (405, 1.21), (410, 1.25), (420, 1.26), (430, 1.23), (440, 1.22), (450, 1.24), (460, 1.31), (465, 1.42), (470, 1.49), (475, 1.44), (480, 1.27), (485, 0.94), (490, 0.55), (495, 0.27), (500, 0.12), (504, 0.06)],
        [(468, 0.01), (475, 0.12), (480, 0.30), (490, 0.71), (500, 0.91), (510, 1.02), (520, 1.14), (530, 1.29), (540, 1.43), (550, 1.50), (555, 1.50), (560, 1.49), (570, 1.43), (580, 1.24), (590, 0.95), (600, 0.63), (610, 0.29), (615, 0.08)],
        [(556, 0.24), (560, 0.29), (570, 0.52), (580, 0.80), (590, 1.03), (600, 1.21), (610, 1.33), (620, 1.39), (630, 1.44), (640, 1.47), (645, 1.47), (650, 1.45), (655, 1.35), (660, 1.11), (665, 0.80), (670, 0.44), (677, -0.05)],
    ],
    # Fujicolor Pro 400H, AF3-176E, as Superia X-TRA 400.
    "pro_400h": [
        [(385, -0.70), (390, -0.26), (395, 0.27), (400, 0.78), (405, 1.13), (410, 1.28), (420, 1.35), (430, 1.34), (440, 1.32), (450, 1.31), (460, 1.38), (465, 1.47), (470, 1.52), (475, 1.43), (480, 1.14), (485, 0.76), (490, 0.41), (495, 0.15), (500, -0.06), (505, -0.27), (510, -0.45), (515, -0.62)],
        [(455, -0.72), (460, -0.65), (470, -0.49), (475, -0.37), (480, -0.16), (485, 0.07), (490, 0.30), (495, 0.52), (500, 0.69), (505, 0.82), (510, 0.90), (520, 1.08), (530, 1.21), (540, 1.30), (550, 1.35), (555, 1.35), (560, 1.32), (565, 1.23), (570, 1.07), (575, 0.79), (580, 0.46), (585, 0.07), (590, -0.37)],
        [(560, -0.60), (565, -0.42), (570, -0.21), (575, 0.03), (580, 0.28), (585, 0.50), (590, 0.70), (595, 0.87), (600, 0.99), (605, 1.05), (610, 1.06), (620, 1.05), (630, 1.06), (635, 1.03), (640, 0.95), (645, 0.76), (650, 0.46), (655, 0.15), (660, -0.21)],
    ],
    # Kodachrome 64 Professional, E-55 (2009-06), E.N.D. = 1.0.
    "kodachrome_64": [
        [(410, 0.57), (420, 0.98), (424, 1.00), (430, 0.98), (440, 0.90), (450, 0.79), (460, 0.68), (470, 0.57), (480, 0.38), (490, 0.06), (500, -0.31), (510, -0.74), (520, -1.20), (530, -1.67), (531, -1.70)],
        [(440, -1.24), (450, -1.12), (460, -1.01), (470, -0.91), (480, -0.63), (490, -0.38), (500, -0.16), (510, 0.08), (520, 0.27), (530, 0.43), (540, 0.60), (552, 0.73), (560, 0.69), (570, 0.52), (580, 0.08), (590, -0.71), (600, -1.48), (610, -1.94), (611, -1.97)],
        [(480, -1.86), (490, -1.82), (500, -1.78), (510, -1.64), (520, -1.48), (530, -1.36), (540, -1.28), (550, -1.19), (560, -0.98), (570, -0.71), (580, -0.36), (590, 0.04), (600, 0.24), (610, 0.35), (620, 0.46), (630, 0.68), (640, 0.84), (649, 0.93), (660, 0.72), (670, 0.27), (680, -0.51), (690, -1.16), (700, -1.66), (701, -1.70)],
    ],
    # Kodak Professional Ektachrome E100, E-4000 (2018-08), E.N.D. = 1.0.
    "ektachrome_e100": [
        [(395, 0.51), (400, 0.87), (410, 1.28), (420, 1.43), (427, 1.52), (435, 1.36), (445, 1.31), (458, 1.39), (465, 1.33), (470, 1.15), (475, 0.80), (480, 0.48), (490, 0.11), (500, -0.10), (510, -0.43), (520, -0.78)],
        [(475, -0.58), (480, -0.37), (490, 0.13), (500, 0.48), (510, 0.66), (520, 0.79), (530, 0.96), (540, 1.11), (547, 1.22), (555, 1.17), (565, 1.20), (574, 1.23), (580, 1.03), (585, 0.63), (590, 0.10), (595, -0.25), (600, -0.60), (605, -1.00)],
        [(555, -1.04), (565, -0.98), (570, -0.90), (575, -0.65), (580, -0.26), (585, 0.13), (590, 0.41), (600, 0.72), (610, 0.84), (620, 1.00), (630, 1.15), (640, 1.32), (649, 1.44), (655, 1.35), (660, 0.91), (665, 0.33), (670, -0.11), (675, -0.45), (680, -0.75), (685, -1.01)],
    ],
    # Fujichrome Provia 100F, AF3-036E, D = 1.0 above Dmin, Status A.
    "provia_100f": [
        [(388, -0.82), (390, -0.62), (395, -0.15), (400, 0.28), (405, 0.71), (410, 0.86), (420, 0.95), (430, 0.96), (440, 0.99), (450, 1.07), (455, 1.09), (460, 1.08), (470, 0.92), (480, 0.51), (490, -0.04), (500, -0.61)],
        [(475, -0.59), (480, -0.46), (490, -0.14), (500, 0.15), (510, 0.36), (520, 0.55), (530, 0.70), (540, 0.81), (545, 0.82), (550, 0.80), (560, 0.75), (565, 0.75), (575, 0.81), (580, 0.78), (585, 0.63), (590, 0.29), (595, -0.23), (598, -0.58)],
        [(571, -0.54), (580, -0.36), (590, 0.00), (600, 0.32), (610, 0.44), (620, 0.59), (630, 0.80), (640, 1.00), (645, 0.99), (650, 0.90), (655, 0.71), (660, 0.34), (665, -0.08), (670, -0.51)],
    ],
    # Kodak VISION3 250D 5207, H-1-5207t (2009-04), D = 0.2 above Dmin.
    "vision3_250d": [
        [(360, 1.52), (370, 1.69), (380, 1.99), (390, 2.16), (400, 2.37), (404, 2.39), (419, 2.35), (438, 2.42), (449, 2.36), (460, 2.42), (468, 2.49), (475, 2.35), (480, 2.12), (485, 1.78), (490, 1.42), (500, 0.98), (510, 0.59), (515, 0.34), (520, 0.09)],
        [(400, 0.63), (420, 0.49), (441, 0.35), (450, 0.40), (460, 0.54), (470, 0.61), (475, 0.74), (480, 0.95), (485, 1.22), (490, 1.49), (500, 1.82), (510, 1.96), (520, 2.08), (530, 2.20), (540, 2.32), (550, 2.41), (560, 2.31), (570, 2.19), (580, 2.00), (585, 1.69), (590, 1.30), (595, 0.83), (600, 0.34)],
        [(530, 0.05), (538, 0.03), (550, 0.10), (560, 0.31), (570, 0.53), (575, 0.81), (580, 1.13), (590, 1.62), (600, 1.86), (610, 2.04), (620, 2.19), (630, 2.22), (640, 2.29), (654, 2.38), (660, 2.34), (665, 2.20), (670, 2.01), (680, 1.60), (690, 1.15), (695, 0.70), (700, 0.17)],
    ],
    # ---- Added 2026-12-19, sampled from each PDF's vector paths unless noted
    # (research/film-emulation.md §2).
    # Kodak Aerochrome III MS 2427, AS-2569 (2005-11), E.N.D. 1.0, AR-5.
    "aerochrome_ms_2427": [
        [(390, 0.25), (400, 0.95), (410, 1.39), (420, 1.51), (430, 1.57), (440, 1.71), (450, 1.64), (460, 1.53), (470, 1.22), (480, 0.71), (490, 0.29), (500, -0.01), (511, -0.35)],
        [(468, -0.71), (470, -0.59), (480, -0.13), (490, 0.31), (500, 0.64), (510, 0.82), (520, 0.95), (530, 1.09), (540, 1.28), (550, 1.43), (560, 1.40), (570, 1.48), (580, 1.41), (590, 0.91), (601, -0.08)],
        [(571, -0.39), (580, 0.06), (590, 0.56), (600, 0.94), (610, 1.08), (620, 1.19), (630, 1.33), (640, 1.50), (650, 1.73), (660, 1.73), (670, 0.98), (681, -0.08)],
    ],
    # Kodak Aerocolor III 2444, AS-116 (2005-11), D = 0.2 above Dmin.
    "aerocolor_iii_2444": [
        [(370, 0.48), (380, 0.65), (390, 0.94), (400, 1.51), (410, 2.03), (420, 2.21), (430, 2.27), (440, 2.35), (450, 2.27), (460, 2.28), (470, 2.38), (480, 1.97), (490, 1.30), (500, 0.83), (510, 0.34)],
        [(440, 0.47), (450, 0.51), (460, 0.58), (470, 0.68), (480, 0.99), (490, 1.40), (500, 1.68), (510, 1.82), (520, 1.93), (530, 2.07), (540, 2.17), (550, 2.17), (560, 2.14), (570, 2.02), (580, 1.58), (591, 0.58)],
        [(541, 0.40), (550, 0.55), (560, 0.74), (570, 0.95), (580, 1.42), (590, 1.81), (600, 2.01), (610, 2.10), (620, 2.15), (630, 2.07), (640, 1.84), (650, 1.47), (660, 1.14), (670, 1.07), (680, 1.16), (691, 0.54)],
    ],
    # Kodak Aerocolor IV 2460, AS-2652 (2009-10), D = 0.3 above Dmin. The
    # yellow- and magenta-forming paths cross at 482 nm; each followed through.
    "aerocolor_iv_2460": [
        [(385, 1.21), (390, 1.46), (400, 1.88), (410, 1.97), (420, 1.96), (430, 1.98), (440, 2.02), (450, 2.00), (460, 2.07), (470, 2.19), (480, 1.87), (490, 1.27), (500, 1.10), (510, 1.00), (520, 0.97), (530, 1.03), (540, 1.08), (550, 1.08), (560, 1.02), (570, 0.98)],
        [(390, 1.03), (400, 1.41), (410, 1.43), (420, 1.38), (430, 1.33), (440, 1.25), (450, 1.23), (460, 1.24), (470, 1.22), (480, 1.48), (490, 1.74), (500, 1.85), (510, 1.87), (520, 1.94), (530, 2.04), (540, 2.13), (550, 2.19), (560, 2.14), (570, 2.01), (580, 1.81), (590, 1.18)],
        [(580, 1.15), (590, 1.56), (600, 1.67), (610, 1.74), (620, 1.83), (630, 1.92), (640, 2.06), (650, 2.16), (660, 2.07), (670, 1.65), (680, 1.31), (690, 1.09)],
    ],
    # Fujifilm Eterna Vivid 160, KB-0701E (2007), relative log, D = 0.4 above Dmin.
    "eterna_vivid_160": [
        [(390, 0.67), (400, 1.34), (410, 1.81), (420, 1.95), (430, 1.96), (440, 1.96), (450, 1.96), (460, 1.96), (470, 2.11), (480, 2.14), (490, 1.62), (500, 1.02), (510, 0.53)],
        [(480, 0.28), (490, 0.73), (500, 1.10), (510, 1.31), (520, 1.51), (530, 1.68), (540, 1.86), (550, 1.96), (560, 1.95), (570, 1.87), (580, 1.57), (590, 0.82)],
        [(570, 0.40), (580, 0.75), (590, 1.10), (600, 1.27), (610, 1.30), (620, 1.28), (630, 1.28), (640, 1.28), (650, 1.16), (660, 0.84)],
    ],
    # Kodak Ektachrome 100D 5285, H-1-5285 (2000-01), E-6, Status A, D = 1.0.
    "ektachrome_100d": [
        [(380, -0.04), (390, 0.41), (400, 0.96), (410, 1.36), (420, 1.53), (430, 1.58), (440, 1.48), (450, 1.49), (460, 1.45), (470, 1.06), (480, 0.50), (490, 0.06), (500, -0.33)],
        [(450, -0.77), (460, -0.61), (470, -0.36), (480, -0.04), (490, 0.29), (500, 0.57), (510, 0.76), (520, 0.92), (530, 1.08), (540, 1.25), (550, 1.34), (560, 1.30), (570, 1.34), (580, 1.12), (590, 0.26)],
        [(520, -0.96), (530, -0.89), (540, -0.81), (550, -0.72), (560, -0.58), (570, -0.38), (580, -0.00), (590, 0.43), (600, 0.80), (610, 0.98), (620, 1.09), (630, 1.23), (640, 1.38), (650, 1.42), (660, 1.03), (670, 0.22)],
    ],
    # Eastman EXR 500T 5298, TI2082 (1993-10), p. 8, raster: D = 0.4 above Dmin.
    "exr_500t": [
        [(400, 2.66), (410, 2.70), (420, 2.74), (430, 2.72), (440, 2.69), (450, 2.69), (460, 2.69), (470, 2.65), (480, 2.45), (490, 2.12), (500, 1.72), (510, 1.22), (520, 0.77), (530, 0.43), (540, 0.16)],
        [(460, 0.58), (470, 0.75), (480, 1.05), (490, 1.55), (500, 1.93), (510, 2.12), (520, 2.24), (530, 2.37), (540, 2.48), (550, 2.55), (560, 2.49), (570, 1.94), (580, 1.31), (590, 0.69), (600, 0.08)],
        [(560, 0.17), (570, 0.84), (580, 1.41), (590, 1.66), (600, 1.79), (610, 1.88), (620, 1.94), (630, 2.00), (640, 2.12), (650, 2.25), (660, 2.17), (670, 1.59), (680, 0.59)],
    ],
}
# Harman Phoenix 200, technical information (2024-09), page 2: a wedge
# spectrogram to 2856 K tungsten, raster, axis "relative sensitivity" without
# units. ⚠ Read as log10 relative sensitivity, and divided by the 2856 K
# Planckian to undo the lamp's tilt (UNSOURCED §37).
TUNGSTEN_WEDGE = {"phoenix_200": [
    [(370, 0.28), (380, 0.81), (390, 1.77), (400, 2.21), (410, 2.36), (420, 2.29), (430, 2.15), (440, 2.00), (450, 2.07), (460, 2.07), (470, 1.93), (480, 1.41), (490, 0.79), (500, 0.50), (510, 0.23), (520, 0.01)],
    [(460, 0.16), (470, 0.78), (480, 1.60), (490, 1.71), (500, 1.85), (510, 1.99), (520, 2.43), (530, 2.84), (540, 3.31), (550, 3.88), (560, 1.74), (570, 1.06), (580, 0.58), (590, 0.07)],
    [(560, 0.28), (570, 0.72), (580, 1.21), (590, 1.50), (600, 1.64), (610, 1.68), (620, 1.79), (630, 1.92), (640, 2.06), (650, 2.49), (660, 2.84), (670, 3.56), (680, 3.53), (690, 1.92), (700, 1.21), (710, 0.93), (720, 0.66), (730, 0.36), (740, 0.16), (750, 0.07)],
]}
# Kodak Professional Tri-X 400, F-4017 (2021-10), D = 1.0 above fog: one layer.
MONO = {}
MONO["tri_x_400"] = [(380, 2.72), (400, 2.70), (450, 2.58), (480, 2.38), (500, 2.22), (520, 2.30), (550, 2.40), (575, 2.46),
         (600, 2.37), (620, 2.42), (635, 2.30), (645, 1.6), (655, 0.8), (665, 0.0)]
# Eastman Double-X 5222, H-1-5222 (2022-03), D = 0.3 above gross fog.
MONO["double_x_5222"] = [(400, 2.00), (410, 2.05), (420, 2.08), (430, 2.08), (440, 2.06), (450, 2.01), (460, 1.94),
    (470, 1.85), (480, 1.75), (490, 1.66), (500, 1.57), (510, 1.52), (520, 1.52), (530, 1.54),
    (540, 1.58), (550, 1.62), (560, 1.65), (570, 1.67), (575, 1.68), (580, 1.67), (590, 1.64),
    (600, 1.60), (610, 1.58), (620, 1.60), (625, 1.59), (630, 1.56), (635, 1.46), (640, 1.27),
    (645, 1.03), (650, 0.77), (655, 0.49), (660, 0.19), (665, -0.12), (670, -0.45)]
# Kodak Professional T-Max P3200, F-4001 (2019-04), D = 0.3 above Dmin.
MONO["tmax_p3200"] = [(421, 2.20), (430, 2.18), (440, 2.15), (450, 2.11), (460, 2.06), (470, 2.01), (480, 1.95),
    (490, 1.92), (500, 1.90), (510, 1.91), (520, 1.95), (530, 1.99), (540, 2.00), (550, 1.99),
    (560, 1.98), (570, 2.01), (580, 2.05), (590, 2.02), (600, 1.96), (610, 1.89), (620, 1.85),
    (630, 1.84), (640, 1.80), (645, 1.73), (650, 1.54), (655, 1.20), (660, 0.92), (665, 0.67),
    (670, 0.45), (675, 0.26), (680, 0.05), (685, -0.18), (690, -0.40), (695, -0.66), (700, -0.95)]
# Agfa Scala 200x, The Black & White Manual (5EJKT 0094, c. 2001-04), p. 11,
# log units, criterion density not stated.
MONO["scala_200x"] = [(380, 1.22), (390, 1.16), (400, 1.06), (410, 0.97), (420, 0.91), (430, 0.87), (440, 0.84), (450, 0.80),
    (460, 0.74), (470, 0.66), (480, 0.56), (490, 0.49), (500, 0.51), (510, 0.62), (520, 0.68), (530, 0.69), (540, 0.77),
    (550, 0.88), (560, 1.00), (570, 0.97), (580, 0.71), (590, 0.57), (600, 0.58), (610, 0.59), (620, 0.56), (630, 0.54),
    (640, 0.44), (650, -0.11), (660, -0.90)]
# Agfa Aviphot Pan 400S, data sheet (2006-01), page 2, raster: log
# sensitivity for D = 1.0 above fog. Behind a 720 nm filter (Rollei's sheet
# for its Infrared 400 asks for 715-730 nm), so the visible part is cut and
# almost all of the response lies past the basis's 730 nm: estimated as the
# EIR's is, from NIR_ESTIMATE.
AVIPHOT = [(650, 3.20), (660, 3.23), (670, 3.22), (680, 3.15), (690, 2.91), (700, 2.64), (710, 2.62), (720, 2.58),
    (730, 2.42), (740, 2.14), (750, 1.63), (760, 1.28), (770, 1.06), (780, 0.85), (790, 0.64), (800, 0.45),
    (810, 0.26), (818, 0.13)]
IR_FILTER_NM = 720

# Kodak Ektachrome Professional Infrared EIR, TI-2323 (2005-09), D = 1.0 END,
# unfiltered. Layers sensitive to green, red and infrared; the sheet says a
# WRATTEN No. 12 is always used, and its own MTF caption gives that filter's
# pass band as 500-900 nm, so below 500 nm is cut. Green renders blue, red
# renders green, infrared renders red: rows are (IR, red, green).
EIR = [
    [(401, 1.05), (420, 1.15), (436, 1.17), (450, 1.15), (470, 1.07), (491, 0.95), (510, 1.05), (525, 1.16), (535, 1.21), (544, 1.23), (556, 1.23), (565, 1.14), (575, 0.95), (585, 0.53), (595, -0.21), (605, -0.85), (609, -0.99)],
    [(401, 0.53), (420, 0.63), (439, 0.69), (460, 0.64), (480, 0.42), (500, 0.01), (529, -0.21), (545, -0.13), (555, 0.03), (575, 0.38), (595, 0.68), (610, 0.88), (630, 1.18), (650, 1.43), (660, 1.29), (665, 0.99), (670, 0.60), (675, 0.19), (680, -0.20), (685, -0.53), (693, -0.99)],
    [(401, 1.27), (420, 1.23), (440, 1.14), (460, 0.92), (480, 0.58), (500, 0.08), (512, -0.13), (520, -0.06), (530, 0.17), (540, -0.07), (553, -0.24), (575, -0.16), (600, -0.04), (625, 0.08), (650, 0.19), (675, 0.29), (700, 0.37), (726, 0.41), (750, 0.37), (775, 0.28), (800, 0.25), (825, 0.20), (850, 0.07), (865, -0.09), (875, -0.25), (885, -0.49), (895, -0.85)],
]
# ⚠ Not data. A camera RAW holds no infrared, so the light the IR layer sees
# past 730 nm is estimated from visible light: the row through three anchors -
# neutral (1, 1, 1) -> 1; foliage (0.05, 0.12, 0.04) -> 0.45, chlorophyll
# absorbing red while the leaf reflects near-infrared strongly; blue sky
# (0.2, 0.3, 0.6) -> 0.1, Rayleigh scattering falling with wavelength. A red
# surface comes out low in infrared, which is the sheet's own example (a red
# barn renders pastel green). The reflectances are typical values, not
# measurements; the result was checked against 400 real Aerochrome scans
# (research/film-emulation.md §3; UNSOURCED.md §35).
NIR_ANCHORS = np.array([[1.0, 1.0, 1.0], [0.05, 0.12, 0.04], [0.2, 0.3, 0.6]])
NIR_ESTIMATE = np.linalg.solve(NIR_ANCHORS, np.array([1.0, 0.45, 0.1]))


def sensitivity(points, wl=None):
    """Linear sensitivity on WL; zero outside the printed curve, which already
    ends one to three log units below its peak."""
    wl = WL if wl is None else wl
    nm, logs = np.array(points, dtype=float).T
    s = np.interp(wl, nm, 10.0 ** logs, left=0.0, right=0.0)
    return s / s.max()


def eir_rows(B):
    """The infrared film's rows. Each layer's sensitivity is cut below 500 nm
    by the No. 12. The IR layer's row is its visible part, from the sheet,
    plus the share of its daylight response past the basis's 730 nm, which
    goes to NIR_ESTIMATE."""
    passband = WL >= 500
    rows = []
    for k, points in enumerate(EIR):
        r = (sensitivity(points) * passband) @ B
        rows.append(r / r.sum())
    wide = np.arange(500, 901, 5, dtype=float)
    d65 = colour.SDS_ILLUMINANTS["D65"].copy().align(colour.SpectralShape(300, 830, 5))
    light = np.interp(wide, d65.wavelengths, d65.values, right=d65.values[-1])
    seen = sensitivity(EIR[2], wide) * light
    past = seen[wide > 730].sum() / seen.sum()
    rows[2] = (1.0 - past) * rows[2] + past * NIR_ESTIMATE
    print(f"// ektachrome_eir: {past:.3f} of the IR layer's daylight response lies past 730 nm")
    return [rows[2], rows[1], rows[0]]


def wedge_rows(B, layers, kelvin=2856):
    """Rows from a wedge spectrogram taken to a tungsten lamp: the lamp's
    Planckian spectrum is divided out, so the rows are equal-energy
    sensitivities like every other stock's."""
    lamp = colour.sd_blackbody(kelvin, colour.SpectralShape(WL[0], WL[-1], 5)).values
    rows = [sensitivity(p) / lamp @ B for p in reversed(layers)]
    return [r / r.sum() for r in rows]


def ir_mono_row():
    """The infrared black-and-white film behind its 720 nm filter sees only
    720 nm and up, past the red edge of leaves (their reflectance climbs from
    red absorption to the near-infrared plateau between about 690 and 730 nm;
    Horler, Dockray and Barber, "The red edge of plant leaf reflectance",
    Int. J. Remote Sensing 4(2), 1983). None of that is in a RAW, so the whole
    row is NIR_ESTIMATE; the sheet says how far the film reaches."""
    wide = np.arange(500, 901, 5, dtype=float)
    seen = sensitivity(AVIPHOT, wide) * (wide >= IR_FILTER_NM)
    print(f"// aviphot_400s behind {IR_FILTER_NM} nm: sensitive to {wide[seen > 1e-3].max():.0f} nm")
    return NIR_ESTIMATE


# ⚠ Not data: what light crosses before reaching the green- and the blue-
# sensitive layer when film is exposed through its base (redscale): the red
# layer, then for blue also the green layer and the yellow filter layer. Set
# by eye so a grey comes out red-orange, as redscale is described; UNSOURCED §37.
REDSCALE_GREEN_DENSITY = 0.5
REDSCALE_BLUE_DENSITY = 1.5


def derived(B, rows):
    """The looks built from a stock that exists, by a documented change to
    which layer sees what (research/film-emulation.md §8)."""
    portra, gold = rows["portra_400"], rows["gold_200"]
    out = {
        # LomoChrome Purple: green and blue-sensitive layers swap dyes.
        "purple_swap (Portra 400 rows, green and blue layers swapped)": [portra[0], portra[2], portra[1]],
        # LomoChrome Turquoise: red and blue swap.
        "turquoise_swap (Portra 400 rows, red and blue layers swapped)": [portra[2], portra[1], portra[0]],
        # Redscale: exposed through the base, blue reaches its layer last.
        "redscale (Gold 200 rows, green and blue through the layers above them)":
            [gold[0], gold[1] * 10.0 ** -REDSCALE_GREEN_DENSITY, gold[2] * 10.0 ** -REDSCALE_BLUE_DENSITY],
        # Two-strip: a red and a green record; the green one prints both
        # the green and the blue (the blue-green dye).
        "two_strip (Portra 400 red and green rows, green twice)": [portra[0], portra[1], portra[1]],
    }
    for name, r in out.items():
        print(f"// {name}\n{{" + ", ".join("{" + ", ".join(f"{v:.5f}f" for v in row) + "}" for row in r) + "},")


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


def light(kelvin):
    """The design light the datasheets name: CIE daylight from 4000 K up, the
    Planckian below (CIE 15:2004)."""
    shape = colour.SpectralShape(WL[0], WL[-1], 5)
    if kelvin < 4000:
        return colour.sd_blackbody(kelvin, shape).values
    xy = colour.temperature.CCT_to_xy_CIE_D(kelvin * 1.4388 / 1.4380)
    return colour.sd_CIE_illuminant_D_series(xy).copy().align(shape).values


def balance_check():
    """What the shader's own-colour-balance switch approximates (FilmModel.cpp,
    `balanced`): a grey's red over blue layer exposure under a light other than
    the stock's own, integrated from the sheet's sensitivities.
    apps/tests/tests_film.cpp holds the Rec.2020 von Kries result to these."""
    for name, own, other in [("gold_200", 5500, 3200), ("vision3_500t", 3200, 5500)]:
        S = np.array([sensitivity(p) for p in reversed(STOCKS[name])])
        g = (S @ light(other)) / (S @ light(own))
        print(f"// {name} at {other} K (made for {own} K): red/blue layer {g[0] / g[2]:.3f}")


def main():
    B = basis()
    print("// Generated by tools/film-matrices.py. Rows: red-, green-, blue-sensitive layer;")
    print("// columns: Rec.2020 R, G, B. Each row sums to 1 (white exposes every layer equally).")
    all_rows = {}
    for name, layers in STOCKS.items():
        M = np.array([sensitivity(p) @ B for p in reversed(layers)])
        M /= M.sum(axis=1, keepdims=True)
        all_rows[name] = M
        rows = ", ".join("{" + ", ".join(f"{v:.5f}f" for v in row) + "}" for row in M)
        print(f"// {name}\n{{{rows}}},")
    for name, layers in TUNGSTEN_WEDGE.items():
        rows = ", ".join("{" + ", ".join(f"{v:.5f}f" for v in row) + "}" for row in wedge_rows(B, layers))
        print(f"// {name} (wedge spectrogram, 2856 K divided out)\n{{{rows}}},")
    derived(B, all_rows)
    rows = ", ".join("{" + ", ".join(f"{v:.5f}f" for v in row) + "}" for row in eir_rows(B))
    print(f"// ektachrome_eir (IR, red, green layer)\n{{{rows}}},")
    for name, points in MONO.items():
        w = sensitivity(points) @ B
        w /= w.sum()
        print(f"// {name} (one layer): " + ", ".join(f"{v:.5f}f" for v in w))
    print("// aviphot_400s behind 720 nm (one layer): " + ", ".join(f"{v:.5f}f" for v in ir_mono_row()))
    balance_check()


if __name__ == "__main__":
    main()
