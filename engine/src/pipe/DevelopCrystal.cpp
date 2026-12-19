/*  Crystal grain's host half: research/film-grain-crystal.md.
 *
 *  Standard (filmGrainMode 0) runs nothing here: `film:density` is off and the
 *  film node never reads the plate, so the graph is the graph it was before.
 *  Crystal, on the full graph only:
 *    1. a render also writes each layer's density (`film:density`, pinned);
 *    2. `stepCrystal`, between renders, renders the grains from it into the
 *       plate, one tile per command buffer, so no buffer runs long enough for
 *       the GPU watchdog and the caller can stop between tiles;
 *    3. done, the film node scans the plate in place of its own density and
 *       the grain node's amount goes to zero, so the two grains never double.
 *  Until 3 the picture keeps Standard's grain. Anything that dirties the
 *  density (any edit upstream of the scan, a new photo, released memory) puts
 *  Standard back, and the next `stepCrystal` starts again.
 */

#include "pipe/DevelopPipeline.h"

#include "pipe/FilmGrain.h"
#include "pipe/FilmModel.h"

#include <algorithm>
#include <chrono>

namespace orion::pipe {

namespace {
/// A tile is 16 rows (one threadgroup) tall and as wide as takes about this
/// much GPU, judged from the last tile: the watchdog never fires, and a step
/// holds the UI thread for little more than its budget, whatever the stock's
/// grain costs.
constexpr double kTileMs = 30.0;
constexpr std::uint32_t kTileRows = 16;
/// The 35 mm frame the film model imagines (DevelopFilm.cpp's kFrameLongSideMm).
constexpr float kFrameLongSideUm = 36000.0f;
}  // namespace

void DevelopPipeline::setCrystalWanted(bool on) {
    on = on && crystalAllowed_;
    pipeline_.setEnabled(nFilmDensity_, on);
    if (!on && pipeline_.auxWidth(auxCrystal_) > 1) pipeline_.resizeAux(auxCrystal_, 1, 1);
}

void DevelopPipeline::pushFilmParams(const params::Film& f) {
    // Any film push moves the density, so a plate is stale after it (crystalStale).
    filmParams_ = f;
    filmParams_.crystal = 0u;
    pipeline_.setParams(nFilm_, &filmParams_, sizeof filmParams_);
    pipeline_.setParams(nFilmDensity_, &filmParams_, sizeof filmParams_);
}

void DevelopPipeline::dropCrystal() {
    const bool wasReady = crystal_ == Crystal::Ready;
    crystal_ = Crystal::Off;
    crystalRow_ = crystalCol_ = 0;
    if (!wasReady) return;
    filmParams_.crystal = 0u;
    pipeline_.setParams(nFilm_, &filmParams_, sizeof filmParams_);
    crystalGrain();
}

/// The grain node's amount: zero while the plate is in the graph, the edit's
/// own otherwise. Only the output stage moves, so the density stays clean.
void DevelopPipeline::crystalGrain() {
    Adjustments a = lastAdj_;
    a.grainAmount = crystal_ == Crystal::Ready ? 0.0f : userAdj_.grainAmount;
    if (a.grainAmount == lastAdj_.grainAmount) return;
    applyOutput(a, ApplyContext{});
    lastAdj_.grainAmount = a.grainAmount;
}

float DevelopPipeline::stepCrystal(double budgetMs) {
    if (!pipeline_.node(nFilmDensity_).enabled) return kCrystalOff;
    if (crystal_ == Crystal::Ready) return 1.0f;
    const film::Stock* stock = film::stock(lastAdj_.filmStock);
    if (stock == nullptr) return kCrystalOff;
    const float pitchUm = kFrameLongSideUm / float(std::max(wholeW(), wholeH()));
    film::CrystalParams p = film::crystalParams(lastAdj_.filmStock, film::derive(*stock), pitchUm, width_, height_);
    if (p.layers == 0) return kCrystalOff;
    if (pipeline_.nodeDirty(nFilmDensity_)) return kCrystalNeedsRender;

    if (crystal_ == Crystal::Off) {
        if (pipeline_.auxWidth(auxCrystal_) != width_) pipeline_.resizeAux(auxCrystal_, width_, height_);
        if (!crystalKernel_) {
            crystalLibrary_ = gpu::Library::createFromFile(pipeline_.device(),
                                                           pipeline_.shaderDir() + "/filmCrystal.metallib");
            crystalKernel_ = gpu::Kernel::create(pipeline_.device(), *crystalLibrary_, "filmCrystal");
        }
        crystal_ = Crystal::Running;
        crystalRow_ = crystalCol_ = 0;
        crystalCols_ = kTileRows;
    }

    const gpu::Texture& density = pipeline_.nodeOutput(nFilmDensity_);
    const gpu::Texture& plate = pipeline_.auxTexture(auxCrystal_);
    const auto now = [] { return std::chrono::steady_clock::now(); };
    const auto ms = [](auto from, auto to) { return std::chrono::duration<double, std::milli>(to - from).count(); };
    const auto start = now();
    do {
        p.origin[0] = crystalCol_;
        p.origin[1] = crystalRow_;
        p.extent[0] = std::min(crystalCols_, width_ - crystalCol_);
        p.extent[1] = std::min(kTileRows, height_ - crystalRow_);
        const auto t0 = now();
        gpu::CommandBuffer cb(pipeline_.device());
        cb.dispatch(*crystalKernel_, {&density, &plate}, &p, sizeof p, p.extent[0], p.extent[1]);
        cb.commitAndWait();
        const double took = std::max(ms(t0, now()), 0.1);
        // At most twice as wide as the last: the next tile may be denser film.
        const double wide = std::clamp(double(p.extent[0]) * std::min(kTileMs / took, 2.0), double(kTileRows),
                                       double(width_));
        crystalCols_ = (std::uint32_t(wide) + kTileRows - 1) / kTileRows * kTileRows;
        crystalCol_ += p.extent[0];
        if (crystalCol_ >= width_) {
            crystalCol_ = 0;
            crystalRow_ += kTileRows;
        }
    } while (crystalRow_ < height_ && ms(start, now()) < budgetMs);
    if (crystalRow_ < height_) return float(crystalRow_) / float(height_);

    crystal_ = Crystal::Ready;
    filmParams_.crystal = 1u;
    std::copy(p.gamma, p.gamma + 4, filmParams_.gamma);
    std::copy(p.floor, p.floor + 4, filmParams_.floor);
    pipeline_.setParams(nFilm_, &filmParams_, sizeof filmParams_);
    crystalGrain();
    return 1.0f;
}

}  // namespace orion::pipe
