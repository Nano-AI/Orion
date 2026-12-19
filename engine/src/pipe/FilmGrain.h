/*  Crystal grain: film grain rendered grain by grain, research/film-grain-crystal.md.
 *
 *  Each emulsion layer is a Boolean model of opaque discs (Newson, Delon and
 *  Galerne, CGF 36(8), 2017): discs of log-normal radius at the points of a
 *  Poisson process whose intensity follows the layer's density (Nutting's
 *  law). The disc size comes from one published number per layer, its RMS
 *  granularity, through Selwyn's law. Adding a stock is one row in
 *  `kGranularity`.
 */

#pragma once

#include <cstdint>

namespace orion::pipe::film {

struct Derived;

/// RMS granularity per layer (red-, green-, blue-sensitive; a mono stock reads
/// the first): sigma_D x 1000 at a net density of 1.0, read through a 48 um
/// aperture. `stock` is the name in FilmStocks.h, which a test holds to.
struct Granularity {
    const char* stock;
    float       rms[3];
};

/// Row i is FilmStocks.h's stock i; row 0 is no film. ⚠ A new stock needs a
/// row here, in the same order: until it has one, Crystal renders it as
/// Standard and `testFilmCrystal` fails. Sources: film-grain-crystal.md §3.
inline constexpr Granularity kGranularity[] = {
    {"", {0.0f, 0.0f, 0.0f}},
    {"Portrait 400", {4.0f, 4.0f, 4.0f}},                       // PGI 37, bridged 4·PGI/37
    {"Vivid 100", {2.7027f, 2.7027f, 2.7027f}},                 // PGI 25, bridged
    {"Cine 500T", {6.4f, 7.0f, 19.0f}},                         // H-1-5219t p. 4, per layer
    {"Cine 800T Glow", {6.4f, 7.0f, 19.0f}},                    // the same emulsion
    {"Slide 50", {9.0f, 9.0f, 9.0f}},                           // AF3-0221E2 item 17
    {"Tungsten Slide", {6.4f, 7.0f, 19.0f}},                    // VISION3's emulsion
    {"Mono 400", {17.0f, 17.0f, 17.0f}},                        // F-4017 p. 6
    {"Portrait 800", {5.1892f, 5.1892f, 5.1892f}},              // PGI 48, bridged
    {"Golden 200", {4.7568f, 4.7568f, 4.7568f}},                // PGI 44, bridged
    {"Everyday 400", {4.9730f, 4.9730f, 4.9730f}},              // PGI 46, bridged
    {"Street 400", {4.0f, 4.0f, 4.0f}},                         // AF3-151E
    {"Night 1600", {7.0f, 7.0f, 7.0f}},                         // AF3-145E
    {"Pastel 400", {4.0f, 4.0f, 4.0f}},                         // AF3-176E
    {"Heritage 64", {10.0f, 10.0f, 10.0f}},                     // E-55
    {"Clean Slide 100", {8.0f, 8.0f, 8.0f}},                    // E-4000
    {"Pro Slide 100", {8.0f, 8.0f, 8.0f}},                      // AF3-036E
    {"Cine 250D", {6.5f, 6.5f, 6.5f}},                          // H-1-5207t, green, mid-scale
    {"Infrared (estimated)", {17.0f, 17.0f, 17.0f}},            // TI-2323
    {"Newsreel 250", {14.0f, 14.0f, 14.0f}},                    // H-1-5222
    {"Mono 3200", {18.0f, 18.0f, 18.0f}},                       // F-4001
    {"Aerial Slide", {13.0f, 13.0f, 13.0f}},                    // AS-2569
    {"Aerial Negative", {16.0f, 16.0f, 16.0f}},                 // AS-116 (AS-57 says 13)
    {"Aerial Negative IV", {15.5f, 15.5f, 15.5f}},              // AS-2652
    {"Vivid Cine 160T", {3.5f, 3.5f, 3.5f}},                    // KB-0701E
    {"Cine Slide 100", {12.0f, 12.0f, 12.0f}},                  // H-1-5285, read off a graph
    {"Classic Cine 500T", {16.0f, 16.0f, 16.0f}},               // TI2082, read off a graph
    {"Cinema Print", {6.5f, 6.5f, 6.5f}},                       // the 250D negative's; prints publish none
    {"Premier Print", {6.5f, 6.5f, 6.5f}},                      // the same
    {"Wild Colour 200", {4.7568f, 4.7568f, 4.7568f}},           // ⚠ none published: Golden 200's, UNSOURCED §38
    {"Mono Slide 200", {11.0f, 11.0f, 11.0f}},                  // Agfa B&W manual, aperture not stated
    {"Infrared Mono 400", {14.0f, 14.0f, 14.0f}},               // Aviphot Pan 400S, 50 um spot
    {"Purple Swap", {4.0f, 4.0f, 4.0f}},                        // Portra 400's
    {"Turquoise Swap", {4.0f, 4.0f, 4.0f}},                     // Portra 400's
    {"Cross-Processed", {8.0f, 8.0f, 8.0f}},                    // E100's
    {"Redscale", {4.7568f, 4.7568f, 4.7568f}},                  // Golden 200's
    {"Two-Strip Colour", {14.0f, 14.0f, 14.0f}},                // Double-X's
};
inline constexpr int kGranularityRows = int(sizeof kGranularity / sizeof kGranularity[0]);

/// The datasheets' microdensitometer aperture, diameter.
inline constexpr float kApertureUm = 48.0f;
/// Sigma of ln(radius): the grains' log-normal spread (UNSOURCED §38).
inline constexpr float kRadiusSpread = 0.2f;
/// The disc model's density variance at net density 1.0 over the
/// Nutting-Siedentopf law's, for kRadiusSpread: Selwyn and Nutting give the
/// grain area in the low-density limit, and at D = 1 overlapping discs are
/// grainier by this. film-grain-crystal.md §2 has the integral.
inline constexpr float kBooleanExcess = 2.117f;
/// Subsamples per pixel per axis: enough that the median grain is this many
/// subsample spacings in radius, within the bounds below.
inline constexpr float kSubPerRadius = 2.0f;
inline constexpr std::uint32_t kSubMin = 32, kSubMax = 64;
inline constexpr std::uint32_t kCrystalSeed = 0xC4157A1u;

/// Mirrors FilmCrystalParams in film_crystal.slang. Lengths in frame pixels.
struct alignas(16) CrystalParams {
    std::uint32_t size[2];
    std::uint32_t origin[2];   ///< the tile's first pixel
    std::uint32_t extent[2];   ///< the tile's size
    std::uint32_t layers;      ///< 1 for a mono stock
    std::uint32_t seed;
    float         lambda[4];   ///< per layer: mean grains in a cell at net density 1
    float         radius[4];   ///< per layer: median grain radius
    float         cap[4];      ///< per layer: the largest radius, at most a cell
    float         gamma[4];    ///< per layer: net density per table unit
    float         floor[4];    ///< per layer: sign * d + floor = net density / gamma
    std::uint32_t cells[4];    ///< per layer: cells per pixel per axis
    std::uint32_t sub[4];      ///< per layer: subsamples per pixel per axis, x32
    float         spread;      ///< sigma of ln(radius)
    float         sign;        ///< -1 for a slide, whose table runs the other way
    float         pad[2];
};
static_assert(sizeof(CrystalParams) == 160);

/// Whether stock `stock` has a row, so Crystal can render it.
[[nodiscard]] bool hasGranularity(int stock);
/// Selwyn's constant G = sigma_D * sqrt(A), in density x um.
[[nodiscard]] float selwynUm(float rms);
/// The mean grain area, um^2, whose disc model reads `rms` at net density 1.
[[nodiscard]] float grainAreaUm2(float rms);

/// The kernel's parameters for stock `stock` (1..) on a frame of `w` x `h`
/// pixels, `pitchUm` apart; tile fields zero. All zero (`layers` 0: not
/// rendered) without a row, or on a frame too coarse to show a grain.
[[nodiscard]] CrystalParams crystalParams(int stock, const Derived&, float pitchUm,
                                          std::uint32_t w, std::uint32_t h);

}  // namespace orion::pipe::film
