// Crystal grain: film grain rendered grain by grain (research/film-grain-crystal.md).
//
// The kernel is run on flat density patches at a 24 MP frame's pitch and read
// back through a datasheet's own instrument, a 48 um aperture; the graph is
// checked for what the option promises: off it changes nothing, on it
// replaces the stock's Standard grain once rendered and never adds to it.

#include "harness.h"

#include "orion/orion.h"
#include "pipe/FilmGrain.h"
#include "pipe/FilmModel.h"

#include <cmath>
#include <string>

namespace {

namespace film = orion::pipe::film;
using orion::gpu::PixelFormat;

/// 36 mm over 6000 pixels: a 24 MP frame's pitch.
constexpr float kPitchUm = 6.0f;

struct Kernel {
    std::unique_ptr<orion::gpu::Device> device;
    std::unique_ptr<orion::gpu::Library> library;
    std::unique_ptr<orion::gpu::Kernel> kernel;
};

/// The plate for a flat patch of net density `net` per layer, rendered in
/// tiles of `tile` pixels (0: one dispatch), as half floats.
std::vector<__fp16> renderFlat(Kernel& k, int stock, float net, std::uint32_t w, std::uint32_t h,
                               std::uint32_t tile = 0) {
    const film::Stock& s = *film::stock(stock);
    const film::Derived t = film::derive(s);
    film::CrystalParams p = film::crystalParams(stock, t, kPitchUm, w, h);
    std::vector<__fp16> in(std::size_t(w) * h * 4, static_cast<__fp16>(0.0f));
    for (std::size_t i = 0; i < std::size_t(w) * h; ++i)
        for (int c = 0; c < 3; ++c)   // net = gamma * (sign * d + floor)
            in[i * 4 + c] = static_cast<__fp16>(p.sign * (net / p.gamma[c] - p.floor[c]));
    auto density = orion::gpu::Texture::create(*k.device, w, h, PixelFormat::RGBA16Float);
    auto plate = orion::gpu::Texture::create(*k.device, w, h, PixelFormat::RGBA16Float);
    density->upload(in.data(), std::size_t(w) * 4 * sizeof(__fp16));
    const std::uint32_t step = tile ? tile : std::max(w, h);
    for (std::uint32_t y = 0; y < h; y += step)
        for (std::uint32_t x = 0; x < w; x += step) {
            p.origin[0] = x; p.origin[1] = y;
            p.extent[0] = std::min(step, w - x); p.extent[1] = std::min(step, h - y);
            orion::gpu::CommandBuffer cb(*k.device);
            cb.dispatch(*k.kernel, {density.get(), plate.get()}, &p, sizeof p, p.extent[0], p.extent[1]);
            cb.commitAndWait();
        }
    std::vector<__fp16> out(std::size_t(w) * h * 4);
    plate->download(out.data(), std::size_t(w) * 4 * sizeof(__fp16));
    return out;
}

/// Each pixel's transmittance, layer `c`: the plate itself.
std::vector<double> transmittance(const std::vector<__fp16>& plate, int c) {
    std::vector<double> T(plate.size() / 4);
    for (std::size_t i = 0; i < T.size(); ++i) T[i] = double(plate[i * 4 + std::size_t(c)]);
    return T;
}

/// RMS granularity as a datasheet measures it: sigma of the density read
/// through a 48 um circular aperture, x 1000.
double rmsAt48um(const std::vector<double>& T, std::uint32_t w, std::uint32_t h) {
    const float r = film::kApertureUm / 2.0f / kPitchUm;
    const int R = int(std::ceil(r)), stride = 2 * R + 1;
    double sum = 0, sum2 = 0;
    int n = 0;
    for (int cy = R; cy + R < int(h); cy += stride)
        for (int cx = R; cx + R < int(w); cx += stride) {
            double t = 0;
            int m = 0;
            for (int dy = -R; dy <= R; ++dy)
                for (int dx = -R; dx <= R; ++dx)
                    if (float(dx * dx + dy * dy) <= r * r) {
                        t += T[std::size_t(cy + dy) * w + std::size_t(cx + dx)];
                        ++m;
                    }
            const double d = -std::log10(t / m);
            sum += d; sum2 += d * d; ++n;
        }
    const double mean = sum / n;
    return 1000.0 * std::sqrt(std::max(sum2 / n - mean * mean, 0.0));
}

}  // namespace

void testFilmCrystalGpu() {
    section("Film grain, Crystal: rendered grain by grain (GPU)");

    report(film::kGranularityRows == film::kStockCount + 1,
           "every stock has a granularity row, and no row is left over",
           std::to_string(film::kGranularityRows - 1) + " rows, " + std::to_string(film::kStockCount) + " stocks");
    bool named = true;
    for (int i = 1; i < std::min(film::kGranularityRows, film::kStockCount + 1); ++i)
        named = named && std::string(film::kGranularity[i].stock) == film::stock(i)->name;
    report(named, "each row is its stock's, in FilmStocks.h's order");

    Kernel k;
    try {
        k.device = orion::gpu::Device::create();
    } catch (const std::exception& e) {
        report(false, "GPU device available", e.what());
        return;
    }
    k.library = orion::gpu::Library::createFromFile(*k.device, std::string(ORION_SHADER_DIR) + "/filmCrystal.metallib");
    k.kernel = orion::gpu::Kernel::create(*k.device, *k.library, "filmCrystal");

    // ⚠ The datasheet's number is the test. A patch of 576 x 576 pixels holds
    // 1,024 apertures, so the measured sigma is good to about 2 %; the bound
    // is what the 64 x 64 sampling grid adds on the finest stocks, measured,
    // and stated in film-grain-crystal.md §4.
    constexpr std::uint32_t W = 576, H = 576;
    std::string worst;
    double worstErr = 0;
    bool rmsOk = true, meanOk = true;
    for (int i = 1; i <= film::kStockCount && film::hasGranularity(i); ++i) {
        const film::Stock& s = *film::stock(i);
        const auto p = film::crystalParams(i, film::derive(s), kPitchUm, W, H);
        const auto plate = renderFlat(k, i, 1.0f, W, H);
        for (int c = 0; c < int(p.layers); ++c) {
            const auto T = transmittance(plate, c);
            const double rms = rmsAt48um(T, W, H);
            const double want = film::kGranularity[i].rms[c];
            const double err = rms / want - 1.0;
            const double grid = p.radius[c] * float(p.sub[c]);   // median radius in grid points
            const double bound = grid >= 1.5 ? 0.10 : 0.30;
            std::printf("    %-22s layer %d: rms %.2f, sheet %.2f (%+.0f %%), grid radius %.2f\n", s.name, c, rms,
                        want, 100 * err, grid);
            if (std::abs(err) > bound) rmsOk = false;
            if (std::abs(err) > worstErr) {
                worstErr = std::abs(err);
                worst = std::string(s.name) + " layer " + std::to_string(c) + ": " + std::to_string(rms) +
                        " against " + std::to_string(want);
            }
            double mean = 0;
            for (double t : T) mean += t;
            mean /= double(T.size());
            if (std::abs(-std::log10(mean) - 1.0) > 0.005) {
                meanOk = false;
                worst += "; " + std::string(s.name) + " mean density " + std::to_string(-std::log10(mean));
            }
        }
    }
    report(rmsOk, "a flat net density 1.0 reads each stock's datasheet RMS granularity through 48 um",
           "worst " + worst);
    report(meanOk, "and its mean transmittance is the density's, to 0.005 (the large-aperture density)", worst);

    // A negative's print highlights are its densest film: grain is there, and
    // (Boolean model) grainier in density than at 1.0.
    {
        const int cine = 3;   // Cine 500T
        const double at1 = rmsAt48um(transmittance(renderFlat(k, cine, 1.0f, W, H), 1), W, H);
        const double at2 = rmsAt48um(transmittance(renderFlat(k, cine, 2.2f, W, H), 1), W, H);
        report(at2 > at1 * 1.2, "a negative's dense highlights (net D 2.2) carry grain, more than at 1.0",
               std::to_string(at1) + " -> " + std::to_string(at2));
    }

    // Deterministic, and a tile is the same pixels as the whole.
    {
        const auto a = renderFlat(k, 7, 0.8f, 300, 200);
        const auto b = renderFlat(k, 7, 0.8f, 300, 200);
        const auto tiled = renderFlat(k, 7, 0.8f, 300, 200, 64);
        const auto colour = renderFlat(k, 4, 0.8f, 300, 200);
        const auto colourTiled = renderFlat(k, 4, 0.8f, 300, 200, 37);
        auto same = [](const std::vector<__fp16>& x, const std::vector<__fp16>& y) {
            return std::memcmp(x.data(), y.data(), x.size() * sizeof(__fp16)) == 0;
        };
        report(same(a, b), "the same seed renders the same grains, to the bit");
        report(same(a, tiled) && same(colour, colourTiled), "tiled renders equal the untiled one, to the bit");
    }
}

void testFilmCrystalGraphGpu() {
    section("Film grain, Crystal: the option in the develop graph (GPU)");
    namespace pipe = orion::pipe;

    std::unique_ptr<orion::gpu::Device> device;
    try {
        device = orion::gpu::Device::create();
    } catch (const std::exception& e) {
        report(false, "GPU device available", e.what());
        return;
    }
    // 1600 px on the long side: a 22 um pixel, fine enough for Mono 400's
    // grains (FilmGrain.cpp refuses frames whose pixels hold too many).
    constexpr std::uint32_t kW = 1600, kH = 1068;
    orion::raw::BayerImage img;
    img.width = kW;
    img.height = kH;
    img.samples.assign(std::size_t(kW) * kH, 0);
    for (std::uint32_t y = 0; y < kH; ++y)   // dark to bright, left to right
        for (std::uint32_t x = 0; x < kW; ++x)
            img.samples[std::size_t(y) * kW + x] = std::uint16_t(40 + 3800 * x / kW);
    img.filters = 0x94949494u;
    img.white = 4095;
    img.camMul = {2.0f, 1.0f, 1.5f, 1.0f};
    img.camToXyz = {0.4124f, 0.3576f, 0.1805f, 0.2126f, 0.7152f, 0.0722f, 0.0193f, 0.1192f, 0.9505f};

    std::unique_ptr<pipe::DevelopPipeline> dev;
    try {
        dev = std::make_unique<pipe::DevelopPipeline>(*device, std::string(ORION_SHADER_DIR), img);
    } catch (const std::exception& e) {
        report(false, "develop graph builds", e.what());
        return;
    }
    dev->setCrystalAllowed(true);
    const auto frame = [&] {
        const std::uint32_t w = dev->outputWidth(), h = dev->outputHeight();
        std::vector<std::uint8_t> px(std::size_t(w) * h * 4);
        dev->output().download(px.data(), std::size_t(w) * 4, w, h);
        return px;
    };
    const auto ran = [&](const char* name) {
        for (const auto& n : dev->graph().lastRun())
            if (n.name == name) return n.executed;
        return false;
    };

    pipe::Adjustments adj{};
    adj.wb = pipe::WhiteBalance{};
    adj.filmStock = 7;   // Mono 400
    float amount = 0, size = 0;
    orion_film_stock_grain(7, &amount, &size);
    adj.grainAmount = amount;
    adj.grainSize = size;
    dev->apply(adj);
    dev->render();
    const auto standard = frame();
    report(!ran("film:density") && dev->stepCrystal(1e9) == pipe::DevelopPipeline::kCrystalOff,
           "Standard runs no density node and has nothing to render");

    pipe::Adjustments crystal = adj;
    crystal.filmGrainMode = 1;
    dev->apply(crystal);
    dev->render();
    report(frame() == standard, "Crystal before it is rendered shows Standard's grain, to the byte");
    // Memory: the plate is the only texture the tiles add, and they add no
    // buffer (the grains are hashed, never stored).
    const std::size_t plane = std::size_t(kW) * kH * 8;
    const std::size_t auxBefore = dev->graph().auxBytes();
    device->resetPeak();
    const std::uint64_t heldBefore = device->peakBytes();   // every texture alive now
    report(dev->stepCrystal(0.0) < 1.0f && !dev->crystalReady(), "one step renders one tile, not all of them");
    float progress = 0;
    int steps = 1;
    while ((progress = dev->stepCrystal(1e9)) < 1.0f && progress >= 0.0f && steps < 100) ++steps;
    const std::uint64_t peak = device->peakBytes();
    report(dev->graph().auxBytes() - auxBefore <= plane && peak <= heldBefore + plane + (1u << 20),
           "the tiles hold one half-float plane more, the plate, and nothing per grain",
           "plate " + std::to_string(dev->graph().auxBytes() - auxBefore) + " bytes; peak " + std::to_string(peak) +
               " against " + std::to_string(heldBefore) + " held before");
    dev->render();
    const auto grained = frame();
    report(progress == 1.0f && grained != standard, "rendered, it changes the picture");
    report(!ran("develop:grain") && dev->graph().lastRun().size() > 0,
           "and the grain node no longer runs: the two grains never double");

    // The brightest tenth of the ramp is a negative's densest film, its print
    // highlights: the display-space grain node's weight is near zero there.
    const auto highlightGrain = [&](const std::vector<std::uint8_t>& px) {
        const std::uint32_t w = dev->outputWidth(), h = dev->outputHeight();
        double s = 0, s2 = 0;
        int n = 0;
        for (std::uint32_t y = h / 4; y < 3 * h / 4; ++y)
            for (std::uint32_t x = w - w / 10; x + 4 < w; ++x) {
                // Neighbours' difference, so the ramp's slope drops out.
                const double v = double(px[(std::size_t(y) * w + x) * 4 + 1]) -
                                 double(px[(std::size_t(y) * w + x + 1) * 4 + 1]);
                s += v; s2 += v * v; ++n;
            }
        return std::sqrt(std::max(s2 / n - (s / n) * (s / n), 0.0) / 2.0);
    };
    report(highlightGrain(grained) > 0.5 && highlightGrain(grained) > highlightGrain(standard),
           "a negative's print highlights keep their grain",
           "sd " + std::to_string(highlightGrain(standard)) + " Standard, " +
               std::to_string(highlightGrain(grained)) + " Crystal, in code values");
    const std::size_t auxReady = dev->graph().auxBytes();

    // Back to Standard from a rendered plate: the grain node's own amount
    // returns, and the picture is Standard's to the byte.
    dev->apply(adj);
    dev->render();
    report(!dev->crystalReady() && frame() == standard, "Standard again is Standard's picture, to the byte");
    dev->apply(crystal);
    while ((progress = dev->stepCrystal(1e9)) == pipe::DevelopPipeline::kCrystalNeedsRender) dev->render();
    while (progress >= 0.0f && progress < 1.0f) progress = dev->stepCrystal(1e9);
    dev->render();
    report(frame() == grained, "and Crystal again renders the same grains");

    // Releasing render memory (a photo kept but not shown) gives back as much
    // with Crystal rendered as with it off: the plate and the density too.
    dev->releaseDevice(nullptr);
    const std::size_t heldOn = dev->graph().allocatedBytes();
    const bool readyAfter = dev->crystalReady();
    dev->apply(adj);
    dev->render();
    dev->releaseDevice(nullptr);
    const std::size_t heldOff = dev->graph().allocatedBytes();
    // (A kilobyte for the 1 x 1 placeholders: the grain node's plate is put back as one only where grain was on.)
    report(heldOn <= heldOff + 1024 && !readyAfter, "releasing render memory frees as much with Crystal on as off",
           std::to_string(heldOn) + " bytes held after release with Crystal, " + std::to_string(heldOff) + " without");
    dev->apply(crystal);
    dev->render();

    // An edit upstream of the scan puts Standard back, byte for byte.
    pipe::Adjustments brighter = crystal;
    brighter.exposureEv = 0.3f;
    dev->apply(brighter);
    dev->render();
    const auto moved = frame();
    pipe::Adjustments brighterStandard = brighter;
    brighterStandard.filmGrainMode = 0;
    dev->apply(brighterStandard);
    dev->render();
    report(!dev->crystalReady() && moved == frame(), "an exposure move shows Standard again until it is rendered");

    adj.filmStock = 0;
    adj.grainAmount = 0;
    dev->apply(adj);
    dev->render();
    report(dev->graph().auxBytes() + plane / 2 <= auxReady && !ran("film:density"),
           "no stock: no density node, and the plate is given back");
}
