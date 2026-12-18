/*  Film emulation's nodes: the film node and its halation chain.
 *
 *  research/film-emulation.md. The node sits between develop:linear and the
 *  grade, in scene-linear light: the stock sees the exposure the tone
 *  controls made, and the grade, the creative LUT and the display transform
 *  see the film. Off — stock 0, or Amount 0 — every node here is disabled and
 *  the graph is the graph it was before film existed, byte for byte.
 */

#include "pipe/DevelopPipeline.h"

#include "pipe/FilmModel.h"
#include "pipe/ShaderParams.h"

#include <algorithm>
#include <cmath>

namespace orion::pipe {

namespace {
/// The negative the emulation imagines: 35 mm, 36 mm on the long side. The
/// stock's softness and its halation are lengths on the film, so this is
/// what turns them into pixels, on any sensor and at any preview size.
constexpr float kFrameLongSideMm = 36.0f;
/// The halation chain's grid: about this many pixels on the long side.
constexpr std::uint32_t kHaloGrid = 1000;
}  // namespace

void DevelopPipeline::buildFilmNodes() {
    using gpu::PixelFormat;
    // Halation is a blur a quarter of a millimetre wide: at full resolution a
    // radius of forty pixels and more. On a grid a thousand pixels across it
    // is a few, which four box passes cover in a handful of taps each — the
    // subsample-then-blur the guided filter uses (DevelopLocal.cpp).
    filmScale_ = std::max(1u, (std::max(width_, height_) + kHaloGrid - 1) / kHaloGrid);
    haloW_ = std::max(1u, (width_ + filmScale_ - 1) / filmScale_);
    haloH_ = std::max(1u, (height_ + filmScale_ - 1) / filmScale_);

    // Built disabled: a photograph without film never runs them.
    nHaloDown_ = pipeline_.add({"film:halo subsample", "filmHaloDown", {nLinear_},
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
    nFilm_ = pipeline_.add({"film", "filmEmulate", {nLinear_, nHaloBlur_[3]},
                            PixelFormat::RGBA16Float, {}, {auxFilmLut_}, false});
}

void DevelopPipeline::applyFilm(const Adjustments& adj, const ApplyContext& ctx) {
    const Adjustments& was = lastAdj_;
    const bool stockMoved = ctx.first || adj.filmStock != was.filmStock;
    const bool haloMoved = stockMoved || adj.filmHalation != was.filmHalation;
    if (!haloMoved && adj.filmAmount == was.filmAmount) return;

    // ⚠ Read from `adj`, never from `lastAdj_` (#82).
    const film::Stock* stock = film::stock(adj.filmStock);
    const bool on = stock != nullptr && adj.filmAmount > 0.0f;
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
        // Two box passes a direction: each has variance ((2r+1)^2 - 1) / 12,
        // so sigma^2 = ((2r+1)^2 - 1) / 6.
        const float sigma = stock->haloRadiusMm * pxPerMm / float(filmScale_);
        const int radius = std::max(1, int(std::lround((std::sqrt(6.0f * sigma * sigma + 1.0f) - 1.0f) / 2.0f)));
        for (int i = 0; i < 4; ++i) {
            const params::BoxBlur4 b{{haloW_, haloH_}, radius, (i % 2 == 0) ? 1 : 0};
            pipeline_.setParams(nHaloBlur_[i], &b, sizeof b);
        }
    }

    params::Film f{};
    for (int c = 0; c < 3; ++c) {
        f.m0[c] = stock->exposure[0][c];
        f.m1[c] = stock->exposure[1][c];
        f.m2[c] = stock->exposure[2][c];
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
    pipeline_.setParams(nFilm_, &f, sizeof f);
}

}  // namespace orion::pipe
