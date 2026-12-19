/*  Film model — the host half of the film node.
 *
 *  Turns a stock's printed curves into the 256-entry table the shader reads,
 *  works out the per-layer constants the scan needs, and carries a CPU copy of
 *  the shader's arithmetic, which the tests hold the GPU to.
 *
 *  The model, in order (research/film-emulation.md):
 *    1. expose:   E = M · rgb, the stock's spectral response (FilmStocks.h)
 *    2. halation: light back from the base, mixed into the red and green
 *                 layers' exposure from a wide blur of the same frame
 *    3. develop:  D = H&D curve(log10 E), per layer
 *    4. interimage: each layer's density pushed from the mean of the three
 *    5. scan:     a negative is inverted and its base removed, normalised so
 *                 mid-grey stays 0.18; a slide is read as projected
 *  The result is scene-linear again, so every control after it, and the
 *  display transform, behave as they do without film.
 */

#pragma once

#include "pipe/FilmStocks.h"
#include "pipe/WhiteBalance.h"

#include <array>
#include <cstdint>
#include <vector>

namespace orion::pipe::film {

/// Entries in the developed-density table, per layer.
inline constexpr std::uint32_t kLutSize = 256;
/// The table spans this many log10 units under and over the mid-grey
/// exposure: thirteen stops down, ten up.
inline constexpr float kLutBelow = 4.0f;
inline constexpr float kLutAbove = 3.0f;
/// A slide is viewed, not scanned flat: the projection system adds contrast
/// over the film's own (Hunt 2004, on viewing in a dark surround). The
/// ratio of the two, applied to the slide's log transmittance: a chosen
/// number, research/UNSOURCED.md §35.
inline constexpr float kReversalContrast = 1.3f;
/// Where a slide's clear film lands, in stops over mid-grey. A slide scanner
/// calibrates on clear film, so the brightest the slide can be is the
/// scanner's white; the display transform puts white this far up, and the
/// highlights bend smoothly up to it (`Derived::scan`). research/UNSOURCED.md §35.
inline constexpr float kSlideWhiteStops = 4.0f;
/// Mid-grey, scene-linear.
inline constexpr float kMidGrey = 0.18f;

struct Derived {
    float lo = 0.0f, hi = 0.0f;    ///< log10 H at the table's first and last entry
    /// Per layer, the scan's one constant. A negative: log10 of mid-grey's
    /// scanned value over the unexposed film's, in units of the layer's own
    /// contrast. A slide: the bend that takes clear film to the scanner's
    /// white, `q` in f(d) = c·d + q·d² over mid-grey.
    float scan[3]{};
    /// kLutSize RGBA entries: each layer's density, as exposure-equivalent
    /// log10 units from mid-grey — (D - D_mid) / gamma, sign flipped for a
    /// slide so brighter is always larger. Alpha unused.
    std::vector<float> lut;
};

/// Densities on a stock's curve at `logH`: monotone cubic between the printed
/// points, flat below the first, a soft shoulder past the last for a negative
/// and flat for a slide.
[[nodiscard]] std::array<float, 3> density(const Stock&, float logH);

[[nodiscard]] Derived derive(const Stock&);

/// The stock exposed to `scene`, the light the photograph was taken in,
/// instead of to a neutral white: each exposure row is weighted by that
/// light's Rec.2020 white and divided by what the stock's own design light
/// (`designK`) gives the layer, so the design light still exposes every layer
/// equally and any other light tints the film as it would in a camera. Von
/// Kries scaling in Rec.2020 (research/film-emulation.md §7).
[[nodiscard]] Stock balanced(const Stock&, const WhiteBalance& scene);

/// The table, read the way the shader reads it (linear between entries).
[[nodiscard]] float lutAt(const Derived&, int layer, float logH);

/// One pixel through the model. `surround` is the wide blur the halation
/// reads; pass `rgb` itself for a flat field. `halation` multiplies the
/// stock's own strength.
[[nodiscard]] std::array<float, 3> reference(const Stock&, const Derived&,
                                             const float rgb[3],
                                             const float surround[3],
                                             float amount, float halation);

}  // namespace orion::pipe::film
