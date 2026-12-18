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
};

/// ISO 6 speed point and the datasheets' own mid-grey: log10(0.8 / ISO) + 1.26
/// lands on each Kodak curve's marked "normal exposure" to within 0.02.
inline constexpr float isoMid(float iso) {
    // constexpr log10 is not portable before C++26, so the three ratings in
    // use are tabulated; a test checks them against std::log10.
    // research/film-emulation.md §2 has the arithmetic.
    return iso == 100.0f ? -0.83691f :
           iso == 400.0f ? -1.43897f :
           iso == 500.0f ? -1.53588f :
                           0.0f;  // not tabulated: a test catches it
}

// Rows from tools/film-matrices.py (red-, green-, blue-sensitive layer).
inline constexpr Stock kStocks[] = {
    {"Portrait 400", Kind::Negative,
     {{1.27022f, -0.28883f, 0.01861f}, {-0.02785f, 0.86020f, 0.16765f},
      {0.05575f, -0.11852f, 1.06277f}},
     isoMid(400.0f), &kPortra400, 0.06f, 0.04f, 0.15f, 0.3f, 45.0f, 0.018f, 2.0f},
    {"Vivid 100", Kind::Negative,
     {{1.31874f, -0.33643f, 0.01769f}, {-0.08852f, 0.90255f, 0.18597f},
      {0.04746f, -0.10086f, 1.05339f}},
     isoMid(100.0f), &kEktar100, 0.15f, 0.04f, 0.15f, 0.3f, 50.0f, 0.012f, 1.5f},
    {"Cine 500T", Kind::Negative,
     {{1.27128f, -0.28305f, 0.01177f}, {-0.07406f, 0.99613f, 0.07793f},
      {0.04951f, -0.09907f, 1.04956f}},
     isoMid(500.0f), &kVision3_500T, 0.08f, 0.05f, 0.15f, 0.3f, 50.0f, 0.025f, 2.5f},
    // The same emulsion with the rem-jet backing gone, as CineStill sells it
    // and AaronFilm's Liminal imitates: the red glow round every light. Rated
    // at 800, two thirds of a stop over, so the mid sits 0.2 lower.
    {"Cine 800T Glow", Kind::Negative,
     {{1.27128f, -0.28305f, 0.01177f}, {-0.07406f, 0.99613f, 0.07793f},
      {0.04951f, -0.09907f, 1.04956f}},
     isoMid(500.0f) - 0.2f, &kVision3_500T, 0.08f, 0.35f, 0.25f, 0.35f, 50.0f, 0.028f, 2.5f},
    // Read at D = 1.02, the density a slide's mid-grey projects at, rather
    // than at the ISO formula, which is defined for negatives.
    {"Slide 50", Kind::Reversal,
     {{1.39466f, -0.42353f, 0.02886f}, {0.01124f, 0.98551f, 0.00326f},
      {0.07274f, -0.16210f, 1.08937f}},
     -0.75f, &kVelvia50, 0.12f, 0.02f, 0.15f, 0.3f, 60.0f, 0.010f, 1.5f},
    // ⚠ Hypothetical: no such stock was ever sold. The tungsten negative's
    // layers developed as a slide, which is what AaronFilm's Impossible
    // imitates. Velvia's curve, Vision3's spectral response.
    {"Tungsten Slide", Kind::Reversal,
     {{1.27128f, -0.28305f, 0.01177f}, {-0.07406f, 0.99613f, 0.07793f},
      {0.04951f, -0.09907f, 1.04956f}},
     -0.75f, &kVelvia50, 0.12f, 0.25f, 0.25f, 0.35f, 50.0f, 0.030f, 2.5f},
    {"Mono 400", Kind::Mono,
     {{0.21951f, 0.17011f, 0.61038f}, {0.21951f, 0.17011f, 0.61038f},
      {0.21951f, 0.17011f, 0.61038f}},
     isoMid(400.0f), &kTriX400, 0.0f, 0.03f, 0.15f, 0.0f, 50.0f, 0.035f, 2.5f},
};

inline constexpr int kStockCount = int(sizeof kStocks / sizeof kStocks[0]);

/// The stock at a picker index, or null for 0 ("no film") and anything out of
/// range.
inline const Stock* stock(int index) {
    return (index >= 1 && index <= kStockCount) ? &kStocks[index - 1] : nullptr;
}

}  // namespace orion::pipe::film
