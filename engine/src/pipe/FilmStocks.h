/*  Film stocks — the published data each emulation is built from.
 *
 *  Every number in a `Curve` is read off the manufacturer's own datasheet
 *  (cited on the table), digitised by hand from the printed characteristic
 *  curves: density against log exposure, per dye layer, red / green / blue.
 *  The exposure matrices come from the datasheets' spectral sensitivity
 *  curves, integrated against a Rec.2020 spectral basis by
 *  `tools/film-matrices.py`. research/film-emulation.md says how, and which
 *  of the per-stock numbers below are sourced and which are not
 *  (research/UNSOURCED.md §35).
 *
 *  Index 0 is "no film". The order is the shell's picker order and is stored
 *  in sidecars as `filmStock`, so it only ever grows at the end.
 */

#pragma once

#include <cstdint>

namespace orion::pipe::film {

enum class Kind : std::uint32_t {
    Negative = 0,  ///< colour negative, scanned and inverted
    Reversal = 1,  ///< slide film, read as projected
    Mono     = 2,  ///< black-and-white negative, one layer
};

inline constexpr int kMaxPoints = 21;

struct Point {
    float logH;   ///< log10 exposure, lux-seconds
    float d[3];   ///< density of the red-, green- and blue-sensitive layer
};

struct Curve {
    int   count;
    Point p[kMaxPoints];
};

/// Kodak VISION3 500T 5219, H-1-5219t (2015-07), p. 4: 3200 K, ECN-2, Status M.
inline constexpr Curve kVision3_500T{21, {
    {-3.93f, {0.18f, 0.58f, 0.84f}},
    {-3.69f, {0.19f, 0.58f, 0.84f}},
    {-3.45f, {0.20f, 0.60f, 0.85f}},
    {-3.20f, {0.24f, 0.64f, 0.89f}},
    {-2.96f, {0.29f, 0.69f, 0.93f}},
    {-2.72f, {0.36f, 0.77f, 1.01f}},
    {-2.47f, {0.45f, 0.89f, 1.12f}},
    {-2.23f, {0.56f, 1.01f, 1.26f}},
    {-1.99f, {0.67f, 1.15f, 1.39f}},
    {-1.74f, {0.78f, 1.28f, 1.51f}},
    {-1.50f, {0.89f, 1.41f, 1.64f}},
    {-1.26f, {1.01f, 1.54f, 1.76f}},
    {-1.01f, {1.12f, 1.67f, 1.89f}},
    {-0.77f, {1.23f, 1.80f, 2.01f}},
    {-0.53f, {1.34f, 1.93f, 2.15f}},
    {-0.28f, {1.45f, 2.06f, 2.27f}},
    {-0.04f, {1.55f, 2.18f, 2.39f}},
    {0.20f, {1.65f, 2.29f, 2.49f}},
    {0.45f, {1.73f, 2.39f, 2.60f}},
    {0.69f, {1.80f, 2.48f, 2.67f}},
    {0.93f, {1.85f, 2.54f, 2.73f}},
}};
/// Kodak Professional Portra 400, E-4050 (2025-01): daylight, C-41, Status M.
inline constexpr Curve kPortra400{16, {
    {-3.30f, {0.23f, 0.65f, 0.87f}},
    {-3.05f, {0.23f, 0.65f, 0.89f}},
    {-2.80f, {0.25f, 0.68f, 0.94f}},
    {-2.55f, {0.32f, 0.76f, 1.07f}},
    {-2.30f, {0.44f, 0.89f, 1.22f}},
    {-2.05f, {0.57f, 1.02f, 1.38f}},
    {-1.80f, {0.70f, 1.17f, 1.54f}},
    {-1.55f, {0.83f, 1.30f, 1.70f}},
    {-1.30f, {0.97f, 1.45f, 1.86f}},
    {-1.05f, {1.10f, 1.58f, 2.01f}},
    {-0.80f, {1.24f, 1.72f, 2.18f}},
    {-0.55f, {1.38f, 1.86f, 2.33f}},
    {-0.30f, {1.52f, 1.99f, 2.49f}},
    {-0.05f, {1.67f, 2.13f, 2.66f}},
    {0.20f, {1.81f, 2.26f, 2.82f}},
    {0.45f, {1.96f, 2.41f, 2.98f}},
}};
/// Kodak Professional Ektar 100, E-4046 (2025-01): daylight, C-41, Status M.
inline constexpr Curve kEktar100{16, {
    {-2.75f, {0.21f, 0.63f, 0.85f}},
    {-2.50f, {0.22f, 0.64f, 0.87f}},
    {-2.25f, {0.24f, 0.66f, 0.91f}},
    {-2.00f, {0.30f, 0.72f, 1.02f}},
    {-1.75f, {0.41f, 0.85f, 1.17f}},
    {-1.50f, {0.54f, 0.99f, 1.34f}},
    {-1.25f, {0.68f, 1.14f, 1.52f}},
    {-1.00f, {0.83f, 1.28f, 1.68f}},
    {-0.75f, {0.98f, 1.43f, 1.84f}},
    {-0.50f, {1.12f, 1.58f, 2.01f}},
    {-0.25f, {1.26f, 1.72f, 2.18f}},
    {0.00f, {1.40f, 1.85f, 2.34f}},
    {0.25f, {1.53f, 1.98f, 2.49f}},
    {0.50f, {1.65f, 2.10f, 2.63f}},
    {0.75f, {1.77f, 2.22f, 2.79f}},
    {1.00f, {1.87f, 2.34f, 2.95f}},
}};
/// Fujichrome Velvia 50, PIB 163AR0128B, p. 6: daylight, CR-56 (E-6), Status A.
inline constexpr Curve kVelvia50{15, {
    {-2.80f, {3.35f, 3.82f, 3.72f}},
    {-2.50f, {3.34f, 3.80f, 3.68f}},
    {-2.00f, {3.28f, 3.65f, 3.55f}},
    {-1.75f, {3.15f, 3.30f, 3.25f}},
    {-1.60f, {3.05f, 3.05f, 3.05f}},
    {-1.50f, {2.88f, 2.88f, 2.88f}},
    {-1.25f, {2.26f, 2.26f, 2.26f}},
    {-1.00f, {1.48f, 1.48f, 1.48f}},
    {-0.75f, {1.02f, 1.02f, 1.02f}},
    {-0.50f, {0.65f, 0.65f, 0.65f}},
    {-0.25f, {0.42f, 0.42f, 0.42f}},
    {0.00f, {0.25f, 0.25f, 0.25f}},
    {0.25f, {0.17f, 0.17f, 0.17f}},
    {0.50f, {0.14f, 0.14f, 0.14f}},
    // Printed as 0.15 at +1.0: the curve flattens onto the base and the
    // 0.01 rise is the reading's width, not the film. Held flat, so the
    // table stays monotone.
    {1.00f, {0.14f, 0.14f, 0.14f}},
}};
/// Kodak Professional Tri-X 400, F-4017 (2021-10): T-MAX developer 6 min, diffuse visual.
inline constexpr Curve kTriX400{9, {
    {-3.40f, {0.32f, 0.32f, 0.32f}},
    {-3.00f, {0.36f, 0.36f, 0.36f}},
    {-2.50f, {0.61f, 0.61f, 0.61f}},
    {-2.00f, {0.88f, 0.88f, 0.88f}},
    {-1.50f, {1.19f, 1.19f, 1.19f}},
    {-1.00f, {1.48f, 1.48f, 1.48f}},
    {-0.50f, {1.72f, 1.72f, 1.72f}},
    {0.00f, {1.99f, 1.99f, 1.99f}},
    {0.35f, {2.09f, 2.09f, 2.09f}},
}};
// The tables below were sampled from the vector paths of each PDF's printed
// graph (or, for Double-X and T-Max P3200, read from a 600 dpi render against
// its gridlines), 2026-12-18: about ±0.01 density, ±0.02 for the 600 dpi reads.
/// Kodak Professional Portra 800, E-4040 (2016-02), p. 4: daylight, C-41,
/// Status M, EI 800. The sheet's Log H Ref -1.74 is isoMid(800) exactly.
inline constexpr Curve kPortra800{17, {
    {-3.74f, {0.31f, 0.71f, 1.02f}},
    {-3.49f, {0.31f, 0.71f, 1.02f}},
    {-3.24f, {0.31f, 0.71f, 1.03f}},
    {-2.99f, {0.35f, 0.76f, 1.07f}},
    {-2.74f, {0.43f, 0.86f, 1.16f}},
    {-2.49f, {0.53f, 0.98f, 1.29f}},
    {-2.24f, {0.65f, 1.12f, 1.43f}},
    {-1.99f, {0.78f, 1.26f, 1.58f}},
    {-1.74f, {0.91f, 1.39f, 1.73f}},
    {-1.49f, {1.04f, 1.52f, 1.88f}},
    {-1.24f, {1.17f, 1.66f, 2.03f}},
    {-0.99f, {1.30f, 1.79f, 2.18f}},
    {-0.74f, {1.43f, 1.92f, 2.34f}},
    {-0.49f, {1.56f, 2.06f, 2.49f}},
    {-0.24f, {1.69f, 2.19f, 2.64f}},
    {0.01f, {1.82f, 2.30f, 2.79f}},
    {0.26f, {1.94f, 2.41f, 2.95f}},
}};
/// Kodak Gold 200, E-7022 (2016-02), p. 4: daylight, C-41, Status M; Log H
/// Ref -1.14. The printed toe starts at -3.00, where blue dips 0.03 below its
/// later value; the table starts past the dip, at -2.64, so it stays monotone.
inline constexpr Curve kGold200{15, {
    {-2.64f, {0.27f, 0.68f, 0.96f}},
    {-2.39f, {0.31f, 0.74f, 1.01f}},
    {-2.14f, {0.40f, 0.83f, 1.11f}},
    {-1.89f, {0.52f, 0.96f, 1.25f}},
    {-1.64f, {0.65f, 1.10f, 1.40f}},
    {-1.39f, {0.78f, 1.24f, 1.56f}},
    {-1.14f, {0.92f, 1.38f, 1.74f}},
    {-0.89f, {1.06f, 1.53f, 1.87f}},
    {-0.64f, {1.19f, 1.67f, 2.02f}},
    {-0.39f, {1.33f, 1.81f, 2.18f}},
    {-0.14f, {1.47f, 1.95f, 2.34f}},
    {0.11f, {1.59f, 2.07f, 2.47f}},
    {0.36f, {1.68f, 2.15f, 2.57f}},
    {0.61f, {1.75f, 2.23f, 2.66f}},
    {0.86f, {1.83f, 2.30f, 2.74f}},
}};
/// Kodak UltraMax 400, E-7023 (2016-02), p. 4: daylight, C-41, Status M; Log H Ref -1.44.
inline constexpr Curve kUltraMax400{17, {
    {-3.44f, {0.29f, 0.69f, 0.98f}},
    {-3.19f, {0.29f, 0.70f, 0.98f}},
    {-2.94f, {0.31f, 0.72f, 1.01f}},
    {-2.69f, {0.37f, 0.80f, 1.08f}},
    {-2.44f, {0.46f, 0.91f, 1.20f}},
    {-2.19f, {0.58f, 1.04f, 1.33f}},
    {-1.94f, {0.70f, 1.18f, 1.48f}},
    {-1.69f, {0.83f, 1.31f, 1.62f}},
    {-1.44f, {0.96f, 1.45f, 1.77f}},
    {-1.19f, {1.09f, 1.58f, 1.92f}},
    {-0.94f, {1.22f, 1.71f, 2.07f}},
    {-0.69f, {1.35f, 1.85f, 2.22f}},
    {-0.44f, {1.48f, 1.99f, 2.38f}},
    {-0.19f, {1.61f, 2.12f, 2.52f}},
    {0.06f, {1.73f, 2.23f, 2.68f}},
    {0.31f, {1.84f, 2.34f, 2.83f}},
    {0.56f, {1.93f, 2.44f, 2.97f}},
}};
/// Fujicolor Superia X-TRA 400 [CH], AF3-151E (printed code EIGI-03.2), p. 6:
/// daylight 1/125 s, CN-16, Status M.
inline constexpr Curve kSuperia400{16, {
    {-3.50f, {0.15f, 0.42f, 0.73f}},
    {-3.25f, {0.17f, 0.43f, 0.75f}},
    {-3.00f, {0.21f, 0.47f, 0.78f}},
    {-2.75f, {0.26f, 0.55f, 0.84f}},
    {-2.50f, {0.34f, 0.68f, 0.98f}},
    {-2.25f, {0.47f, 0.85f, 1.14f}},
    {-2.00f, {0.62f, 1.01f, 1.32f}},
    {-1.75f, {0.77f, 1.19f, 1.50f}},
    {-1.50f, {0.93f, 1.36f, 1.69f}},
    {-1.25f, {1.09f, 1.53f, 1.87f}},
    {-1.00f, {1.26f, 1.70f, 2.06f}},
    {-0.75f, {1.42f, 1.87f, 2.24f}},
    {-0.50f, {1.59f, 2.05f, 2.42f}},
    {-0.25f, {1.75f, 2.22f, 2.61f}},
    {0.00f, {1.92f, 2.39f, 2.79f}},
    {0.25f, {2.08f, 2.56f, 2.95f}},
}};
/// Fujicolor Superia 1600 [CU], AF3-145E (printed code EIGI-03.2), p. 6:
/// daylight 1/125 s, CN-16, Status M.
inline constexpr Curve kSuperia1600{16, {
    {-3.50f, {0.19f, 0.37f, 0.75f}},
    {-3.25f, {0.22f, 0.41f, 0.78f}},
    {-3.00f, {0.27f, 0.48f, 0.84f}},
    {-2.75f, {0.35f, 0.60f, 0.93f}},
    {-2.50f, {0.47f, 0.77f, 1.06f}},
    {-2.25f, {0.62f, 0.95f, 1.23f}},
    {-2.00f, {0.79f, 1.13f, 1.42f}},
    {-1.75f, {0.96f, 1.31f, 1.61f}},
    {-1.50f, {1.13f, 1.50f, 1.81f}},
    {-1.25f, {1.31f, 1.68f, 2.00f}},
    {-1.00f, {1.49f, 1.87f, 2.20f}},
    {-0.75f, {1.67f, 2.05f, 2.39f}},
    {-0.50f, {1.85f, 2.24f, 2.59f}},
    {-0.25f, {2.03f, 2.43f, 2.79f}},
    {0.00f, {2.21f, 2.61f, 2.99f}},
    {0.25f, {2.39f, 2.80f, 3.19f}},
}};
/// Fujicolor Pro 400H, AF3-176E (printed code EIGI-05.1), p. 8: daylight
/// 1/125 s, C-41, Status M. Green's 0.01 wiggle in the toe held flat.
inline constexpr Curve kPro400H{17, {
    {-3.50f, {0.17f, 0.68f, 0.95f}},
    {-3.25f, {0.17f, 0.68f, 0.95f}},
    {-3.00f, {0.18f, 0.68f, 0.95f}},
    {-2.75f, {0.19f, 0.69f, 0.97f}},
    {-2.50f, {0.21f, 0.72f, 1.00f}},
    {-2.25f, {0.28f, 0.81f, 1.09f}},
    {-2.00f, {0.39f, 0.92f, 1.21f}},
    {-1.75f, {0.53f, 1.06f, 1.35f}},
    {-1.50f, {0.67f, 1.20f, 1.48f}},
    {-1.25f, {0.83f, 1.35f, 1.62f}},
    {-1.00f, {0.98f, 1.49f, 1.75f}},
    {-0.75f, {1.14f, 1.63f, 1.88f}},
    {-0.50f, {1.29f, 1.77f, 2.01f}},
    {-0.25f, {1.44f, 1.91f, 2.14f}},
    {0.00f, {1.58f, 2.04f, 2.27f}},
    {0.25f, {1.72f, 2.17f, 2.40f}},
    {0.50f, {1.86f, 2.30f, 2.53f}},
}};
/// Kodachrome 64 Professional, E-55 (2009-06), p. 4: daylight 1/50 s, K-14,
/// Status A. A slide: density falls with exposure.
inline constexpr Curve kKodachrome64{15, {
    {-2.40f, {3.68f, 3.45f, 3.33f}},
    {-2.20f, {3.64f, 3.41f, 3.24f}},
    {-2.00f, {3.52f, 3.30f, 3.10f}},
    {-1.80f, {3.31f, 3.08f, 2.89f}},
    {-1.60f, {3.00f, 2.74f, 2.54f}},
    {-1.40f, {2.57f, 2.30f, 2.12f}},
    {-1.20f, {2.09f, 1.85f, 1.70f}},
    {-1.00f, {1.65f, 1.45f, 1.32f}},
    {-0.80f, {1.27f, 1.09f, 1.01f}},
    {-0.60f, {0.93f, 0.80f, 0.75f}},
    {-0.40f, {0.65f, 0.57f, 0.55f}},
    {-0.20f, {0.45f, 0.40f, 0.40f}},
    {0.00f, {0.32f, 0.29f, 0.29f}},
    {0.20f, {0.21f, 0.23f, 0.23f}},
    {0.40f, {0.18f, 0.19f, 0.20f}},
}};
/// Kodak Professional Ektachrome E100, E-4000 (2018-08), p. 3: daylight
/// 1/100 s, E-6, Status A.
inline constexpr Curve kEktachromeE100{12, {
    {-2.75f, {3.24f, 3.60f, 3.75f}},
    {-2.50f, {3.21f, 3.55f, 3.67f}},
    {-2.25f, {3.08f, 3.39f, 3.46f}},
    {-2.00f, {2.81f, 3.06f, 3.04f}},
    {-1.75f, {2.38f, 2.54f, 2.47f}},
    {-1.50f, {1.86f, 1.96f, 1.87f}},
    {-1.25f, {1.38f, 1.43f, 1.35f}},
    {-1.00f, {0.98f, 1.01f, 0.95f}},
    {-0.75f, {0.67f, 0.68f, 0.63f}},
    {-0.50f, {0.43f, 0.43f, 0.39f}},
    {-0.25f, {0.26f, 0.26f, 0.23f}},
    {0.00f, {0.16f, 0.16f, 0.15f}},
}};
/// Fujichrome Provia 100F [RDP III], AF3-036E (printed code EIGI-00.10), p. 6:
/// daylight 1/50 s, E-6, Status A. Below D 1.9 the green and blue lines are
/// printed under the red one, so they equal it there (±0.04).
inline constexpr Curve kProvia100F{17, {
    {-3.25f, {3.29f, 3.42f, 3.34f}},
    {-3.00f, {3.29f, 3.42f, 3.34f}},
    {-2.75f, {3.27f, 3.42f, 3.32f}},
    {-2.50f, {3.21f, 3.38f, 3.26f}},
    {-2.25f, {3.08f, 3.24f, 3.11f}},
    {-2.00f, {2.82f, 2.94f, 2.82f}},
    {-1.75f, {2.35f, 2.43f, 2.35f}},
    {-1.50f, {1.86f, 1.91f, 1.86f}},
    {-1.25f, {1.41f, 1.41f, 1.41f}},
    {-1.00f, {1.00f, 1.00f, 1.00f}},
    {-0.75f, {0.64f, 0.64f, 0.64f}},
    {-0.50f, {0.37f, 0.37f, 0.37f}},
    {-0.25f, {0.19f, 0.19f, 0.19f}},
    {0.00f, {0.12f, 0.12f, 0.12f}},
    {0.25f, {0.09f, 0.09f, 0.09f}},
    {0.50f, {0.09f, 0.09f, 0.09f}},
    {0.75f, {0.09f, 0.09f, 0.09f}},
}};
/// Kodak VISION3 250D 5207, H-1-5207t (2009-04), p. 3: 5500 K 1/50 s, ECN-2,
/// Status M. Sampled at every camera stop; log H from the sheet's top axis.
inline constexpr Curve kVision3_250D{17, {
    {-3.70f, {0.18f, 0.58f, 0.84f}},
    {-3.40f, {0.19f, 0.59f, 0.85f}},
    {-3.10f, {0.21f, 0.61f, 0.87f}},
    {-2.80f, {0.26f, 0.67f, 0.92f}},
    {-2.50f, {0.34f, 0.76f, 1.00f}},
    {-2.20f, {0.46f, 0.90f, 1.15f}},
    {-1.90f, {0.61f, 1.07f, 1.32f}},
    {-1.60f, {0.75f, 1.24f, 1.48f}},
    {-1.30f, {0.89f, 1.40f, 1.64f}},
    {-1.00f, {1.03f, 1.57f, 1.80f}},
    {-0.70f, {1.18f, 1.74f, 1.96f}},
    {-0.40f, {1.32f, 1.90f, 2.13f}},
    {-0.10f, {1.46f, 2.07f, 2.28f}},
    {0.20f, {1.58f, 2.22f, 2.43f}},
    {0.50f, {1.70f, 2.36f, 2.56f}},
    {0.80f, {1.78f, 2.47f, 2.66f}},
    {1.10f, {1.84f, 2.55f, 2.73f}},
}};
/// Kodak Ektachrome Professional Infrared EIR, TI-2323 (2005-09), p. 7:
/// daylight 1/50 s through a No. 12, AR-5, Status A. Columns by the dye each
/// layer forms: red density from the IR-sensitive layer, green from the
/// red-sensitive, blue from the green-sensitive. The curves cross, as printed.
inline constexpr Curve kEktachromeEIR{11, {
    {-1.75f, {3.48f, 3.59f, 3.32f}},
    {-1.50f, {3.46f, 3.38f, 3.26f}},
    {-1.25f, {3.37f, 2.96f, 3.11f}},
    {-1.00f, {3.21f, 2.31f, 2.51f}},
    {-0.75f, {2.49f, 1.54f, 1.36f}},
    {-0.50f, {1.51f, 0.91f, 0.63f}},
    {-0.25f, {0.80f, 0.41f, 0.31f}},
    {0.00f, {0.43f, 0.24f, 0.21f}},
    {0.25f, {0.28f, 0.21f, 0.18f}},
    {0.50f, {0.21f, 0.19f, 0.17f}},
    {0.75f, {0.18f, 0.18f, 0.16f}},
}};
/// Eastman Double-X 5222/7222, H-1-5222 (2022-03), p. 3: daylight 1/50 s,
/// D-96 6½ min at 21 °C (gamma 0.66, the sheet's control gamma), Status M blue.
inline constexpr Curve kDoubleX5222{12, {
    {-3.00f, {0.23f, 0.23f, 0.23f}},
    {-2.75f, {0.26f, 0.26f, 0.26f}},
    {-2.50f, {0.36f, 0.36f, 0.36f}},
    {-2.25f, {0.49f, 0.49f, 0.49f}},
    {-2.00f, {0.64f, 0.64f, 0.64f}},
    {-1.75f, {0.80f, 0.80f, 0.80f}},
    {-1.50f, {0.96f, 0.96f, 0.96f}},
    {-1.25f, {1.13f, 1.13f, 1.13f}},
    {-1.00f, {1.30f, 1.30f, 1.30f}},
    {-0.75f, {1.46f, 1.46f, 1.46f}},
    {-0.50f, {1.60f, 1.60f, 1.60f}},
    {-0.40f, {1.66f, 1.66f, 1.66f}},
}};
/// Kodak Professional T-Max P3200, F-4001 (2019-04), p. 8: daylight, T-MAX
/// Developer rotary tube 12 min at 20 °C (the sheet's EI 3200 time), diffuse visual.
inline constexpr Curve kTMaxP3200{17, {
    {-4.00f, {0.34f, 0.34f, 0.34f}},
    {-3.75f, {0.34f, 0.34f, 0.34f}},
    {-3.50f, {0.35f, 0.35f, 0.35f}},
    {-3.25f, {0.39f, 0.39f, 0.39f}},
    {-3.00f, {0.47f, 0.47f, 0.47f}},
    {-2.75f, {0.61f, 0.61f, 0.61f}},
    {-2.50f, {0.76f, 0.76f, 0.76f}},
    {-2.25f, {0.93f, 0.93f, 0.93f}},
    {-2.00f, {1.09f, 1.09f, 1.09f}},
    {-1.75f, {1.27f, 1.27f, 1.27f}},
    {-1.50f, {1.45f, 1.45f, 1.45f}},
    {-1.25f, {1.62f, 1.62f, 1.62f}},
    {-1.00f, {1.76f, 1.76f, 1.76f}},
    {-0.75f, {1.88f, 1.88f, 1.88f}},
    {-0.50f, {2.02f, 2.02f, 2.02f}},
    {-0.25f, {2.14f, 2.14f, 2.14f}},
    {0.00f, {2.28f, 2.28f, 2.28f}},
}};

}  // namespace orion::pipe::film

#include "pipe/FilmCurvesExotic.h"

namespace orion::pipe::film {

struct Stock {
    const char* name;        ///< what the picker shows
    Kind        kind;
    /// Rows: red-, green-, blue-sensitive layer. Columns: linear Rec.2020
    /// R, G, B. Each row sums to one, so white exposes every layer equally.
    float       exposure[3][3];
    /// log10 H that a mid-grey (0.18) frame lands on, at the stock's rating.
    float       midLogH;
    const Curve* curve;
    /// Inter-image strength (Kodak's "DIR couplers"): how far each layer's
    /// density is pushed away from the mean of the three.
    float       interimage;
    /// Halation: the share of red-layer exposure that comes back from the
    /// base, and how wide it spreads (Gaussian sigma, millimetres on a 36 mm
    /// frame). `haloGreen` is the green layer's share relative to red.
    float       halation;
    float       haloRadiusMm;
    float       haloGreen;
    /// Spatial frequency at which the stock's MTF falls to 50 %, cycles/mm.
    float       mtf50;
    /// The grain the picker sets alongside the stock (`grain_amount`,
    /// `grain_size`). The grain node itself is unchanged.
    float       grainAmount;
    float       grainSize;
    /// The Film tab's Glow and Fog when the stock is picked (`film_glow`,
    /// `film_fog`), like its grain: a look the stock is known for, not part
    /// of its curves. research/film-emulation.md §6.
    float glow = 0.0f;
    float fog = 0.0f;
    /// The Film tab's menu groups stocks by this, by look rather than maker.
    const char* category = nullptr;
    /// The light the stock is balanced for, kelvin, from its datasheet: on
    /// the CIE daylight locus from 4000 K up, the Planckian below. Used only
    /// with the Film tab's own-colour-balance switch (FilmModel.h, `balanced`).
    float designK = 5500.0f;
};

/// ISO 6 speed point and the datasheets' own mid-grey: log10(0.8 / ISO) + 1.26
/// lands on each Kodak curve's marked "normal exposure" to within 0.02.
inline constexpr float isoMid(float iso) {
    // constexpr log10 is not portable before C++26, so the ratings in
    // use are tabulated; a test checks them against std::log10.
    // research/film-emulation.md §2 has the arithmetic.
    return iso == 100.0f  ? -0.83691f :
           iso == 200.0f  ? -1.13794f :
           iso == 250.0f  ? -1.23485f :
           iso == 400.0f  ? -1.43897f :
           iso == 500.0f  ? -1.53588f :
           iso == 800.0f  ? -1.74000f :
           iso == 3200.0f ? -2.34206f :
                           0.0f;  // not tabulated: a test catches it
}

// Rows from tools/film-matrices.py (red-, green-, blue-sensitive layer).
inline constexpr Stock kStocks[] = {
    {"Portrait 400", Kind::Negative,
     {{1.27022f, -0.28883f, 0.01861f}, {-0.02785f, 0.86020f, 0.16765f},
      {0.05575f, -0.11852f, 1.06277f}},
     isoMid(400.0f), &kPortra400, 0.06f, 0.0f, 0.15f, 0.3f, 45.0f, 0.0086f, 2.0f, 0.0f, 0.0f, "Colour negative"},
    {"Vivid 100", Kind::Negative,
     {{1.31874f, -0.33643f, 0.01769f}, {-0.08852f, 0.90255f, 0.18597f},
      {0.04746f, -0.10086f, 1.05339f}},
     isoMid(100.0f), &kEktar100, 0.15f, 0.0f, 0.15f, 0.3f, 50.0f, 0.0055f, 2.0f, 0.0f, 0.0f, "Colour negative"},
    {"Cine 500T", Kind::Negative,
     {{1.27128f, -0.28305f, 0.01177f}, {-0.07406f, 0.99613f, 0.07793f},
      {0.04951f, -0.09907f, 1.04956f}},
     isoMid(500.0f), &kVision3_500T, 0.08f, 0.0f, 0.15f, 0.3f, 50.0f, 0.0146f, 2.0f, 0.0f, 0.0f, "Cinema", 3200.0f},
    // The same emulsion with the rem-jet backing gone, as CineStill sells it
    // and AaronFilm's Liminal imitates: the red glow round every light. Rated
    // at 800, two thirds of a stop over, so the mid sits 0.2 lower.
    {"Cine 800T Glow", Kind::Negative,
     {{1.27128f, -0.28305f, 0.01177f}, {-0.07406f, 0.99613f, 0.07793f},
      {0.04951f, -0.09907f, 1.04956f}},
     isoMid(500.0f) - 0.2f, &kVision3_500T, 0.08f, 0.012f, 0.18f, 0.35f, 50.0f, 0.0143f, 2.0f, 0.6f, 0.2f, "Cinema", 3200.0f},
    // Read at D = 1.02, the density a slide's mid-grey projects at, rather
    // than at the ISO formula, which is defined for negatives.
    {"Slide 50", Kind::Reversal,
     {{1.39466f, -0.42353f, 0.02886f}, {0.01124f, 0.98551f, 0.00326f},
      {0.07274f, -0.16210f, 1.08937f}},
     -0.75f, &kVelvia50, 0.12f, 0.0f, 0.15f, 0.3f, 60.0f, 0.0059f, 2.0f, 0.0f, 0.0f, "Slide"},
    // ⚠ Hypothetical: no such stock was ever sold. The tungsten negative's
    // layers developed as a slide, which is what AaronFilm's Impossible
    // imitates. Velvia's curve, Vision3's spectral response.
    {"Tungsten Slide", Kind::Reversal,
     {{1.27128f, -0.28305f, 0.01177f}, {-0.07406f, 0.99613f, 0.07793f},
      {0.04951f, -0.09907f, 1.04956f}},
     -0.75f, &kVelvia50, 0.12f, 0.012f, 0.18f, 0.35f, 50.0f, 0.0042f, 2.0f, 0.4f, 0.3f, "Slide", 3200.0f},
    {"Mono 400", Kind::Mono,
     {{0.21951f, 0.17011f, 0.61038f}, {0.21951f, 0.17011f, 0.61038f},
      {0.21951f, 0.17011f, 0.61038f}},
     isoMid(400.0f), &kTriX400, 0.0f, 0.0f, 0.15f, 0.0f, 50.0f, 0.0343f, 2.0f, 0.0f, 0.0f, "Black & white"},
    // ---- Added 2026-12-18 (research/film-emulation.md §2). Halation is §3's
    // physics: zero behind an antihalation layer or rem-jet; grain is
    // kGrainPerRms · rms / gamma (§3, "Grain"); interimage is the class
    // default, 0.08 for a negative and 0.12 for a slide (UNSOURCED §35).
    {"Portrait 800", Kind::Negative,
     {{1.33551f, -0.35884f, 0.02333f}, {-0.03791f, 0.94726f, 0.09065f},
      {0.04695f, -0.09744f, 1.05049f}},
     isoMid(800.0f), &kPortra800, 0.08f, 0.0f, 0.15f, 0.3f, 55.0f, 0.0115f, 2.0f, 0.2f, 0.1f, "Colour negative"},
    // No fog: lit by a blue sky it fogged the shadows teal (§7).
    {"Golden 200", Kind::Negative,
     {{1.27693f, -0.33252f, 0.05559f}, {-0.05887f, 0.90736f, 0.15151f},
      {0.03232f, -0.06465f, 1.03233f}},
     isoMid(200.0f), &kGold200, 0.08f, 0.0f, 0.15f, 0.3f, 50.0f, 0.0100f, 2.0f, 0.35f, 0.0f, "Colour negative"},
    {"Everyday 400", Kind::Negative,
     {{1.32148f, -0.34598f, 0.02449f}, {-0.04374f, 0.97177f, 0.07197f},
      {0.04941f, -0.10436f, 1.05495f}},
     isoMid(400.0f), &kUltraMax400, 0.08f, 0.0f, 0.15f, 0.3f, 50.0f, 0.0113f, 2.0f, 0.2f, 0.1f, "Colour negative"},
    // Fujifilm's mid-grey is its own: §13 of each sheet gives the red density
    // an 18 % grey card should read, placed on the red curve.
    {"Street 400", Kind::Negative,
     {{1.20387f, -0.20433f, 0.00046f}, {-0.04018f, 1.01573f, 0.02446f},
      {0.00602f, -0.00012f, 0.99410f}},
     -1.63f, &kSuperia400, 0.08f, 0.0f, 0.15f, 0.3f, 58.0f, 0.0070f, 2.0f, 0.1f, 0.05f, "Colour negative"},
    {"Night 1600", Kind::Negative,
     {{1.26520f, -0.27553f, 0.01033f}, {0.05123f, 0.91725f, 0.03153f},
      {0.02086f, -0.03636f, 1.01550f}},
     -2.06f, &kSuperia1600, 0.08f, 0.0f, 0.15f, 0.3f, 52.0f, 0.0115f, 2.0f, 0.3f, 0.2f, "Colour negative"},
    {"Pastel 400", Kind::Negative,
     {{1.22085f, -0.22307f, 0.00222f}, {-0.08796f, 1.04728f, 0.04068f},
      {0.02984f, -0.05854f, 1.02870f}},
     isoMid(400.0f), &kPro400H, 0.08f, 0.0f, 0.15f, 0.3f, 52.0f, 0.0084f, 2.0f, 0.4f, 0.3f, "Colour negative"},
    // The slides' mid-grey is where green reads D = 1.02, as for Slide 50.
    {"Heritage 64", Kind::Reversal,
     {{1.35508f, -0.38142f, 0.02634f}, {-0.02113f, 0.99233f, 0.02881f},
      {0.05666f, -0.12031f, 1.06365f}},
     -0.75f, &kKodachrome64, 0.12f, 0.0f, 0.15f, 0.3f, 38.0f, 0.0079f, 2.0f, 0.0f, 0.0f, "Slide"},
    {"Clean Slide 100", Kind::Reversal,
     {{1.37482f, -0.40041f, 0.02559f}, {0.03995f, 0.95278f, 0.00727f},
      {0.07132f, -0.15824f, 1.08692f}},
     -1.0f, &kEktachromeE100, 0.12f, 0.0f, 0.15f, 0.3f, 38.0f, 0.0063f, 2.0f, 0.0f, 0.0f, "Slide"},
    {"Pro Slide 100", Kind::Reversal,
     {{1.36196f, -0.38549f, 0.02353f}, {0.04128f, 0.93814f, 0.02058f},
      {0.04918f, -0.10629f, 1.05711f}},
     -1.0f, &kProvia100F, 0.12f, 0.0f, 0.15f, 0.3f, 40.0f, 0.0062f, 2.0f, 0.05f, 0.0f, "Slide"},
    {"Cine 250D", Kind::Negative,
     {{1.36392f, -0.38867f, 0.02475f}, {-0.03922f, 0.98430f, 0.05492f},
      {0.05266f, -0.11268f, 1.06002f}},
     isoMid(250.0f), &kVision3_250D, 0.08f, 0.0f, 0.15f, 0.3f, 52.0f, 0.0140f, 2.0f, 0.1f, 0.1f, "Cinema"},
    // ⚠ False colour, and partly estimated: a RAW holds no infrared, so the
    // red row's share past 730 nm is guessed from visible light
    // (tools/film-matrices.py, NIR_ESTIMATE; UNSOURCED §35). Foliage, which
    // reflects near-infrared strongly, turns red and magenta, a red surface
    // pastel green and the sky blue-green, as the sheet says.
    // Mid-grey where the three densities average 1.0.
    {"Infrared (estimated)", Kind::Reversal,
     {{-0.42298f, 1.98528f, -0.56230f}, {1.25379f, -0.27959f, 0.02579f},
      {-0.07975f, 1.03372f, 0.04603f}},
     -0.5f, &kEktachromeEIR, 0.12f, 0.0f, 0.15f, 0.3f, 17.6f, 0.0099f, 2.0f, 0.3f, 0.1f, "Infrared & experimental"},
    // Grey base, no rem-jet: the light that comes back crosses the base's
    // 0.20 density twice at a slant, so a fraction of an unbacked film's.
    {"Newsreel 250", Kind::Mono,
     {{0.18258f, 0.14894f, 0.66848f}, {0.18258f, 0.14894f, 0.66848f},
      {0.18258f, 0.14894f, 0.66848f}},
     isoMid(250.0f), &kDoubleX5222, 0.0f, 0.0019f, 0.18f, 0.0f, 42.0f, 0.0255f, 2.0f, 0.15f, 0.25f, "Black & white"},
    {"Mono 3200", Kind::Mono,
     {{0.22611f, 0.35448f, 0.41941f}, {0.22611f, 0.35448f, 0.41941f},
      {0.22611f, 0.35448f, 0.41941f}},
     isoMid(3200.0f), &kTMaxP3200, 0.0f, 0.0f, 0.15f, 0.0f, 85.0f, 0.0333f, 2.0f, 0.25f, 0.2f, "Black & white"},
    // ---- Added 2026-12-19 (research/film-emulation.md §2, §8). Halation,
    // grain and interimage as above. Each comment gives the sheet's diffuse rms
    // granularity (sigma_D x 1000 at D 1.0, 48 um) or says none is published.
    // Rated EAFS / ISO A 32; mid-grey where green reads D = 1.02. rms 13.
    {"Aerial Slide", Kind::Reversal,
     {{1.40622f, -0.43679f, 0.03057f}, {0.11836f, 0.88599f, -0.00435f},
      {0.07218f, -0.16119f, 1.08901f}},
     -1.206f, &kAerochromeMS2427, 0.12f, 0.0f, 0.15f, 0.3f, 31.0f, 0.0089f, 2.0f, 0.0f, 0.0f, "Aerial & military"},
    // An aerial speed is not an ISO speed, so mid-grey is placed from the
    // curve: ISO 5800's speed point (green at Dmin + 0.15) plus isoMid's 1.26.
    // rms 16 (AN-6 3:00; AS-57 prints 13).
    {"Aerial Negative", Kind::Negative,
     {{1.19785f, -0.19825f, 0.00040f}, {-0.07340f, 1.00502f, 0.06838f},
      {0.03432f, -0.06968f, 1.03536f}},
     -1.169f, &kAerocolor2444, 0.08f, 0.0f, 0.15f, 0.3f, 66.0f, 0.0198f, 2.0f, 0.0f, 0.0f, "Aerial & military"},
    // As above. rms 15.5 (C-41 5:15). MTF50 as printed; its plateau is 68 %.
    {"Aerial Negative IV", Kind::Negative,
     {{1.35927f, -0.38268f, 0.02341f}, {-0.04617f, 0.81548f, 0.23068f},
      {0.01722f, 0.02645f, 0.95633f}},
     -1.099f, &kAerocolor2460, 0.08f, 0.0f, 0.15f, 0.3f, 39.0f, 0.0206f, 2.0f, 0.0f, 0.0f, "Aerial & military"},
    // Relative axis: mid-grey from the speed point, as above. rms 3.5.
    {"Vivid Cine 160T", Kind::Negative,
     {{1.22169f, -0.22453f, 0.00284f}, {0.01363f, 0.98519f, 0.00117f},
      {-0.00581f, 0.03116f, 0.97465f}},
     0.368f, &kEternaVivid160, 0.08f, 0.0f, 0.15f, 0.3f, 37.0f, 0.0077f, 2.0f, 0.0f, 0.0f, "Cinema", 3200.0f},
    // rms 12 (green; read off the sheet's granularity graph, no single value).
    {"Cine Slide 100", Kind::Reversal,
     {{1.35026f, -0.37366f, 0.02340f}, {0.03172f, 0.95248f, 0.01580f},
      {0.08236f, -0.18574f, 1.10338f}},
     -1.0f, &kEktachrome100D, 0.12f, 0.0f, 0.15f, 0.3f, 42.0f, 0.0094f, 2.0f, 0.0f, 0.0f, "Cinema"},
    // Rem-jet. rms 16 (green, off the sheet's granularity graph).
    {"Classic Cine 500T", Kind::Negative,
     {{1.32488f, -0.34365f, 0.01877f}, {-0.11798f, 1.06433f, 0.05365f},
      {0.04056f, -0.08042f, 1.03986f}},
     isoMid(500.0f), &kExr500T, 0.08f, 0.0f, 0.15f, 0.3f, 73.0f, 0.0315f, 2.0f, 0.0f, 0.0f, "Cinema", 3200.0f},
    // Vision3 250D printed on 2383 and projected (§8): the negative's
    // sensitivities and speed, the print's tone. Grain is the negative's,
    // rms 6.5 over its own gradient; the print adds none of its own. No
    // interimage: the negative's acts between its layers, which the print's
    // densities no longer are, and pushing them apart there turned the
    // clear end of the tone scale back on itself.
    {"Cinema Print", Kind::Reversal,
     {{1.36392f, -0.38867f, 0.02475f}, {-0.03922f, 0.98430f, 0.05492f},
      {0.05266f, -0.11268f, 1.06002f}},
     isoMid(250.0f), &kPrint2383, 0.0f, 0.0f, 0.15f, 0.3f, 52.0f, 0.0140f, 2.0f, 0.0f, 0.0f, "Cinema print"},
    {"Premier Print", Kind::Reversal,
     {{1.36392f, -0.38867f, 0.02475f}, {-0.03922f, 0.98430f, 0.05492f},
      {0.05266f, -0.11268f, 1.06002f}},
     isoMid(250.0f), &kPrint2393, 0.0f, 0.0f, 0.15f, 0.3f, 52.0f, 0.0140f, 2.0f, 0.0f, 0.0f, "Cinema print"},
    // "Limited antihalation incorporated in the base": an unbacked film's
    // halation. No MTF or granularity published, so no grain is set and the
    // softness is a typical 50 c/mm. Relative axis: speed-point mid-grey.
    {"Wild Colour 200", Kind::Negative,
     {{1.48544f, -0.52915f, 0.04371f}, {-0.10828f, 1.12597f, -0.01769f},
      {0.11663f, -0.26520f, 1.14857f}},
     2.265f, &kPhoenix200, 0.08f, 0.012f, 0.18f, 0.35f, 50.0f, 0.0f, 2.0f, 0.0f, 0.0f, "Lomography & experimental"},
    // Black and white, read as a slide: three equal layers. rms 11 (aperture
    // not stated). Mid-grey where it reads D = 1.02.
    {"Mono Slide 200", Kind::Reversal,
     {{0.19194f, 0.23652f, 0.57154f}, {0.19194f, 0.23652f, 0.57154f},
      {0.19194f, 0.23652f, 0.57154f}},
     0.218f, &kScala200x, 0.0f, 0.0f, 0.15f, 0.0f, 30.0f, 0.0075f, 2.0f, 0.0f, 0.0f, "Black & white"},
    // ⚠ Its exposure is all estimated: behind the 720 nm filter it sees only
    // near infrared, which a RAW does not hold (tools/film-matrices.py,
    // ir_mono_row; UNSOURCED §37). Leaves white, blue sky black. Mid-grey
    // from ISO 6's speed point (fog + 0.1) plus 1.26. rms 14 (50 um spot).
    {"Infrared Mono 400", Kind::Mono,
     {{-2.86207f, 5.48276f, -1.62069f}, {-2.86207f, 5.48276f, -1.62069f},
      {-2.86207f, 5.48276f, -1.62069f}},
     -1.559f, &kAviphotPan400S, 0.0f, 0.0f, 0.15f, 0.0f, 77.0f, 0.0218f, 2.0f, 0.0f, 0.0f, "Infrared & experimental"},
    // The looks below are a published stock with one documented change to
    // which layer sees what (§8); none has a datasheet of its own. Grain is
    // the base stock's.
    // LomoChrome Purple's swaps: Portra 400 with its green- and blue-sensitive
    // layers' dyes exchanged.
    {"Purple Swap", Kind::Negative,
     {{1.27022f, -0.28883f, 0.01861f}, {0.05575f, -0.11852f, 1.06277f},
      {-0.02785f, 0.86020f, 0.16765f}},
     isoMid(400.0f), &kPortra400, 0.08f, 0.0f, 0.15f, 0.3f, 45.0f, 0.0086f, 2.0f, 0.0f, 0.0f, "Lomography & experimental"},
    // LomoChrome Turquoise's: red and blue exchanged.
    {"Turquoise Swap", Kind::Negative,
     {{0.05575f, -0.11852f, 1.06277f}, {-0.02785f, 0.86020f, 0.16765f},
      {1.27022f, -0.28883f, 0.01861f}},
     isoMid(400.0f), &kPortra400, 0.08f, 0.0f, 0.15f, 0.3f, 45.0f, 0.0086f, 2.0f, 0.0f, 0.0f, "Lomography & experimental"},
    // Ektachrome E100 in C-41 (kCrossE100); E100's rms 8 over its own gradient.
    {"Cross-Processed", Kind::Negative,
     {{1.37482f, -0.40041f, 0.02559f}, {0.03995f, 0.95278f, 0.00727f},
      {0.07132f, -0.15824f, 1.08692f}},
     -1.0f, &kCrossE100, 0.08f, 0.0f, 0.15f, 0.3f, 38.0f, 0.0063f, 2.0f, 0.0f, 0.0f, "Lomography & experimental"},
    // Gold 200 exposed through its base: light reaches the red layer first,
    // the green after it and the blue last, through the yellow filter layer
    // (REDSCALE_*_DENSITY, guesses: UNSOURCED §37).
    {"Redscale", Kind::Negative,
     {{1.27693f, -0.33252f, 0.05559f}, {-0.01862f, 0.28693f, 0.04791f},
      {0.00102f, -0.00204f, 0.03265f}},
     isoMid(200.0f), &kGold200, 0.08f, 0.0f, 0.15f, 0.3f, 50.0f, 0.0100f, 2.0f, 0.0f, 0.0f, "Lomography & experimental"},
    // Two-colour: a red and a green record on a black-and-white negative
    // (Double-X's curve), the green one printing both green and blue.
    {"Two-Strip Colour", Kind::Negative,
     {{1.27022f, -0.28883f, 0.01861f}, {-0.02785f, 0.86020f, 0.16765f},
      {-0.02785f, 0.86020f, 0.16765f}},
     isoMid(250.0f), &kDoubleX5222, 0.0f, 0.0f, 0.15f, 0.3f, 42.0f, 0.0255f, 2.0f, 0.0f, 0.0f, "Cinema print"},
};

inline constexpr int kStockCount = int(sizeof kStocks / sizeof kStocks[0]);

/// The stock at a picker index, or null for 0 ("no film") and anything out of
/// range.
inline const Stock* stock(int index) {
    return (index >= 1 && index <= kStockCount) ? &kStocks[index - 1] : nullptr;
}

}  // namespace orion::pipe::film
