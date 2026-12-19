/*  Film emulation's nodes: the film node and its halation chain.
 *
 *  research/film-emulation.md. The node sits between develop:linear and the
 *  grade, in scene-linear light: the stock sees the exposure the tone
 *  controls made, and the grade, the creative LUT and the display transform
 *  see the film. Off — stock 0, or Amount 0 — every node here is disabled and
 *  the graph is the graph it was before film existed, byte for byte. Glow
 *  and Fog sit ahead of the film node, as a filter on the lens and the air
 *  in front of it would, and are off at 0 whatever the stock.
 */

#include "pipe/DevelopPipeline.h"

#include "pipe/FilmModel.h"
#include "pipe/ShaderParams.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace orion::pipe {

namespace {
/// The negative the emulation imagines: 35 mm, 36 mm on the long side. The
/// stock's softness and its halation are lengths on the film, so this is
/// what turns them into pixels, on any sensor and at any preview size.
constexpr float kFrameLongSideMm = 36.0f;
/// The halation chain's grid: about this many pixels on the long side.
constexpr std::uint32_t kHaloGrid = 1000;

/// Glow and Fog (research/film-emulation.md §6; the numbers are
/// research/UNSOURCED.md §36's), as lengths on the 36 mm frame. Glow's PSF is
/// two Gaussians standing in for Spencer et al. 1995's narrow core and wide
/// skirt; Fog's airlight is the scene blurred about a quarter of the frame wide.
constexpr std::uint32_t kGlowGrid = 360;
constexpr float kGlowNarrowMm = 0.4f, kGlowWideMm = 2.5f, kGlowWideShare = 0.6f;
constexpr float kFogMm = 10.0f;
/// The scattered share at Glow 1, and 1 - t at Fog 1. The direct image keeps
/// (1 - k)·t of its weight: a half at Glow 1, 0.275 with Fog 1 as well.
constexpr float kGlowMax = 0.5f, kFogMax = 0.45f;

/// The box radius whose two passes a direction make a Gaussian of `sigma`
/// pixels: each pass has variance ((2r+1)^2 - 1) / 12.
int boxRadius(float sigma) {
    return std::max(1, int(std::lround((std::sqrt(6.0f * sigma * sigma + 1.0f) - 1.0f) / 2.0f)));
}
}  // namespace

void DevelopPipeline::buildFilmNodes() {
    using gpu::PixelFormat;
    const auto grid = [&](std::uint32_t cells, std::uint32_t& scale, std::uint32_t& w, std::uint32_t& h) {
        scale = std::max(1u, (std::max(width_, height_) + cells - 1) / cells);
        w = std::max(1u, (width_ + scale - 1) / scale);
        h = std::max(1u, (height_ + scale - 1) / scale);
    };
    // Glow and Fog, built disabled: one chain, a subsample then box passes
    // alternating horizontal and vertical, as the halation's below. Four make
    // Glow's narrow Gaussian, four more its wide one, and Fog's four widen
    // that to the airlight.
    grid(kGlowGrid, glowScale_, glowW_, glowH_);
    nGlowDown_ = pipeline_.add({"film:glow subsample", "filmHaloDown", {nLinear_},
                                PixelFormat::RGBA16Float, {}, {}, false, glowW_, glowH_});
    int link = nGlowDown_;
    for (int i = 0; i < 12; ++i) {
        const std::string pass = std::string(i < 8 ? "film:glow" : "film:fog") + " blur " +
                                 ((i % 2 == 0) ? "h" : "v") + std::to_string((i % 8) / 2 + 1);
        link = pipeline_.add({pass, "boxBlur4", {link}, PixelFormat::RGBA16Float, {}, {}, false, glowW_, glowH_});
        (i < 8 ? nGlowBlur_[i] : nFogBlur_[i - 8]) = link;
    }
    nGlowFog_ = pipeline_.add({"film:glow + fog", "filmGlowFog", {nLinear_, nGlowBlur_[3], nGlowBlur_[7], nFogBlur_[3]},
                               PixelFormat::RGBA16Float, {}, {}, false});

    // Halation is a blur a quarter of a millimetre wide: at full resolution a
    // radius of forty pixels and more. On a grid a thousand pixels across it
    // is a few, which four box passes cover in a handful of taps each — the
    // subsample-then-blur the guided filter uses (DevelopLocal.cpp).
    grid(kHaloGrid, filmScale_, haloW_, haloH_);

    // Built disabled: a photograph without film never runs them.
    nHaloDown_ = pipeline_.add({"film:halo subsample", "filmHaloDown", {nGlowFog_},
                                PixelFormat::RGBA16Float, {}, {}, false, haloW_, haloH_});
    static const char* const kBlurNames[4] = {"film:halo blur h1", "film:halo blur v1",
                                              "film:halo blur h2", "film:halo blur v2"};
    int prev = nHaloDown_;
    for (int i = 0; i < 4; ++i) {
        nHaloBlur_[i] = pipeline_.add({kBlurNames[i], "boxBlur4", {prev},
                                       PixelFormat::RGBA16Float, {}, {}, false, haloW_, haloH_});
        prev = nHaloBlur_[i];
    }
    auxFilmLut_ = pipeline_.addAuxTexture(film::kLutSize, 1, PixelFormat::RGBA32Float);
    // Crystal grain's plate, 1x1 until it is used (DevelopCrystal.cpp).
    auxCrystal_ = pipeline_.addAuxTexture(1, 1, PixelFormat::RGBA16Float);
    nFilm_ = pipeline_.add({"film", "filmEmulate", {nGlowFog_, nHaloBlur_[3]},
                            PixelFormat::RGBA16Float, {}, {auxFilmLut_, auxCrystal_}, false});
    nFilmDensity_ = pipeline_.add({"film:density", "filmDensity", {nGlowFog_, nHaloBlur_[3]},
                                   PixelFormat::RGBA16Float, {}, {auxFilmLut_}, false});
}

void DevelopPipeline::applyFilm(const Adjustments& adj, const ApplyContext& ctx) {
    applyGlowFog(adj, ctx);

    const Adjustments& was = lastAdj_;
    // ⚠ Read from `adj`, never from `lastAdj_` (#82).
    const film::Stock* stock = film::stock(adj.filmStock);
    const bool on = stock != nullptr && adj.filmAmount > 0.0f;
    // Off pushes nothing, so off to on pushes everything: the table and the
    // halation were last written for whatever stock was on before, if any.
    const bool wasOn = film::stock(was.filmStock) != nullptr && was.filmAmount > 0.0f;
    const bool stockMoved = ctx.first || adj.filmStock != was.filmStock || (on && !wasOn) ||
                            adj.filmBalance != was.filmBalance;
    const bool haloMoved = stockMoved || adj.filmHalation != was.filmHalation;
    setCrystalWanted(on && adj.filmGrainMode == 1);
    if (!haloMoved && adj.filmAmount == was.filmAmount) return;
    const float halation = on ? stock->halation * std::max(adj.filmHalation, 0.0f) : 0.0f;
    const bool haloOn = halation > 0.0f;

    pipeline_.setEnabled(nFilm_, on);
    pipeline_.setEnabled(nHaloDown_, haloOn);
    for (int id : nHaloBlur_) pipeline_.setEnabled(id, haloOn);
    if (!on) return;

    const film::Derived table = film::derive(*stock);
    if (stockMoved)
        pipeline_.updateAux(auxFilmLut_, table.lut.data(), film::kLutSize * 4 * sizeof(float));

    const float pxPerMm = float(std::max(wholeW(), wholeH())) / kFrameLongSideMm;

    if (haloOn && haloMoved) {
        const params::FilmHaloDown down{{haloW_, haloH_}, {width_, height_},
                                        std::int32_t(filmScale_), {0, 0, 0}};
        pipeline_.setParams(nHaloDown_, &down, sizeof down);
        const int radius = boxRadius(stock->haloRadiusMm * pxPerMm / float(filmScale_));
        for (int i = 0; i < 4; ++i) {
            const params::BoxBlur4 b{{haloW_, haloH_}, radius, (i % 2 == 0) ? 1 : 0};
            pipeline_.setParams(nHaloBlur_[i], &b, sizeof b);
        }
    }

    params::Film f{};
    const film::Stock seen = adj.filmBalance ? film::balanced(*stock, asShot_) : *stock;
    for (int c = 0; c < 3; ++c) {
        f.m0[c] = seen.exposure[0][c];
        f.m1[c] = seen.exposure[1][c];
        f.m2[c] = seen.exposure[2][c];
        f.scan[c] = table.scan[c];
    }
    f.halo[0] = halation;
    f.halo[1] = halation * stock->haloGreen;
    f.size[0] = width_;
    f.size[1] = height_;
    f.haloSize[0] = haloOn ? haloW_ : 0u;
    f.haloSize[1] = haloOn ? haloH_ : 0u;
    f.midLogH = stock->midLogH;
    f.lutLo = table.lo;
    f.lutSpan = table.hi - table.lo;
    f.amount = std::clamp(adj.filmAmount, 0.0f, 1.0f);
    f.interimage = stock->interimage;
    // A Gaussian whose MTF halves at f50 has sigma = sqrt(ln 2 / 2) / (pi f50)
    // = 0.1874 / f50 mm. Three taps cover it to a pixel; past that the photo
    // is far larger than a negative resolves, and a pixel of blur is plenty.
    f.blurSigma = std::min(0.1874f / std::max(stock->mtf50, 1.0f) * pxPerMm, 1.0f);
    f.kind = std::uint32_t(stock->kind);
    f.reversalContrast = film::kReversalContrast;
    pushFilmParams(f);
}

void DevelopPipeline::applyGlowFog(const Adjustments& adj, const ApplyContext& ctx) {
    const Adjustments& was = lastAdj_;
    if (!ctx.first && adj.filmGlow == was.filmGlow && adj.filmFog == was.filmFog) return;
    const bool glowOn = adj.filmGlow > 0.0f, fogOn = adj.filmFog > 0.0f;
    pipeline_.setEnabled(nGlowFog_, glowOn || fogOn);
    pipeline_.setEnabled(nGlowDown_, glowOn || fogOn);
    for (int id : nGlowBlur_) pipeline_.setEnabled(id, glowOn || fogOn);
    for (int id : nFogBlur_) pipeline_.setEnabled(id, fogOn);

    // The chain's widths are lengths on the frame, fixed for the graph: set
    // once, so a slider moves only the last node.
    if (ctx.first) {
        const float pxPerMm = float(std::max(wholeW(), wholeH())) / kFrameLongSideMm / float(glowScale_);
        const params::FilmHaloDown down{{glowW_, glowH_}, {width_, height_}, std::int32_t(glowScale_), {0, 0, 0}};
        pipeline_.setParams(nGlowDown_, &down, sizeof down);
        // Each stage of four widens the one before it: sigma^2 adds.
        const float s1 = kGlowNarrowMm * pxPerMm, s2 = kGlowWideMm * pxPerMm, s3 = kFogMm * pxPerMm;
        const int radius[3] = {boxRadius(s1), boxRadius(std::sqrt(std::max(s2 * s2 - s1 * s1, 1.0f))),
                               boxRadius(std::sqrt(std::max(s3 * s3 - s2 * s2, 1.0f)))};
        for (int i = 0; i < 12; ++i) {
            const params::BoxBlur4 b{{glowW_, glowH_}, radius[i / 4], (i % 2 == 0) ? 1 : 0};
            pipeline_.setParams(i < 8 ? nGlowBlur_[i] : nFogBlur_[i - 8], &b, sizeof b);
        }
    }
    if (!glowOn && !fogOn) return;

    params::FilmGlowFog g{};
    g.size[0] = width_;
    g.size[1] = height_;
    g.grid[0] = glowW_;
    g.grid[1] = glowH_;
    g.glow = std::clamp(adj.filmGlow, 0.0f, 1.0f) * kGlowMax;
    g.fog = std::clamp(adj.filmFog, 0.0f, 1.0f) * kFogMax;
    g.wide = kGlowWideShare;
    pipeline_.setParams(nGlowFog_, &g, sizeof g);
}

}  // namespace orion::pipe
