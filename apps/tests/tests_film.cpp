// Film emulation: the stock tables, the model, the kernel and the graph.
//
// research/film-emulation.md. The model's invariants are checked on the CPU
// reference (FilmModel.cpp); the kernel is held to that reference on a real
// GPU; the graph is checked for what a photograph without film must keep —
// the same bytes, and no film node running.

#include "harness.h"

#include "orion/orion.h"
#include "pipe/FilmModel.h"

#include <string>

namespace {

namespace film = orion::pipe::film;

orion::raw::BayerImage filmFrame(std::uint32_t w, std::uint32_t h, std::uint16_t level) {
    orion::raw::BayerImage img;
    img.width = w;
    img.height = h;
    img.samples.assign(std::size_t(w) * h, level);
    img.filters = 0x94949494u;   // RGGB
    img.white = 4095;
    img.camMul = {2.0f, 1.0f, 1.5f, 1.0f};
    img.camToXyz = {0.4124f, 0.3576f, 0.1805f, 0.2126f, 0.7152f, 0.0722f,
                    0.0193f, 0.1192f, 0.9505f};
    return img;
}

/// A colour chart in scene-linear Rec.2020, shadows to highlights.
std::vector<std::array<float, 3>> chart() {
    std::vector<std::array<float, 3>> out;
    for (int ev = -8; ev <= 6; ++ev) {
        const float v = film::kMidGrey * std::exp2(float(ev));
        out.push_back({v, v, v});
        out.push_back({v * 1.6f, v * 0.5f, v * 0.3f});
        out.push_back({v * 0.3f, v * 1.2f, v * 0.5f});
        out.push_back({v * 0.2f, v * 0.5f, v * 1.8f});
    }
    return out;
}

}  // namespace

void testFilmModel() {
    section("Film emulation: stocks and model");

    // The tabulated mid-grey exposures are the datasheets' formula.
    for (const float iso : {100.0f, 400.0f, 500.0f})
        checkNear(film::isoMid(iso), std::log10(0.8 / iso) + 1.26, 1e-4,
                  "ISO " + std::to_string(int(iso)) + " lands where log10(0.8/ISO) + 1.26 does");

    for (int i = 1; i <= film::kStockCount; ++i) {
        const film::Stock& s = *film::stock(i);
        const std::string name = s.name;
        const film::Derived t = film::derive(s);

        double rowErr = 0;
        for (const auto& row : s.exposure)
            rowErr = std::max(rowErr, std::abs(double(row[0] + row[1] + row[2]) - 1.0));
        report(rowErr < 1e-3, name + ": every exposure row sums to 1, so white exposes each layer alike",
               std::to_string(rowErr));
        report(s.midLogH < 0.0f && s.midLogH > -2.0f, name + ": mid-grey sits on the printed curve");

        bool monotone = true;
        for (int k = 0; k < 3; ++k)
            for (std::uint32_t j = 1; j < film::kLutSize; ++j)
                monotone &= t.lut[j * 4 + std::size_t(k)] >= t.lut[(j - 1) * 4 + std::size_t(k)] - 1e-6f;
        report(monotone, name + ": the developed table never turns back on itself");

        const float grey[3] = {film::kMidGrey, film::kMidGrey, film::kMidGrey};
        const auto mid = film::reference(s, t, grey, grey, 1.0f, 1.0f);
        report(std::abs(mid[0] - 0.18f) < 1e-4f && std::abs(mid[1] - 0.18f) < 1e-4f &&
                   std::abs(mid[2] - 0.18f) < 1e-4f,
               name + ": mid-grey comes out mid-grey, neutral",
               std::to_string(mid[0]) + " " + std::to_string(mid[1]) + " " + std::to_string(mid[2]));

        // A grey ramp only ever gets brighter, in every channel. ⚠ To within
        // 2e-5 linear: in the last stops of the toe one layer has reached its
        // base while the others still fall, and the inter-image push off
        // their mean lifts it by that much (research/film-emulation.md §5).
        // Below a 16-bit display code, and black after the display transform.
        std::array<float, 3> prev{-1.0f, -1.0f, -1.0f};
        bool rising = true;
        for (int step = -40; step <= 40; ++step) {
            const float v = film::kMidGrey * std::exp2(float(step) / 5.0f);
            const float c[3] = {v, v, v};
            const auto o = film::reference(s, t, c, c, 1.0f, 1.0f);
            for (int k = 0; k < 3; ++k)
                rising &= o[std::size_t(k)] >= prev[std::size_t(k)] * (1.0f - 1e-6f) - 2e-5f;
            prev = o;
        }
        report(rising, name + ": a grey ramp from -8 to +8 stops stays in order");

        // Amount 0 is the picture untouched, to the bit.
        bool untouched = true;
        for (const auto& c : chart()) {
            const auto o = film::reference(s, t, c.data(), c.data(), 0.0f, 1.0f);
            untouched &= o[0] == c[0] && o[1] == c[1] && o[2] == c[2];
        }
        report(untouched, name + ": Amount 0 leaves every pixel as it was");

        // Halation is a redistribution: a flat field has nothing to spread.
        bool flat = true;
        for (const auto& c : chart()) {
            const auto with = film::reference(s, t, c.data(), c.data(), 1.0f, 3.0f);
            const auto without = film::reference(s, t, c.data(), c.data(), 1.0f, 0.0f);
            for (int k = 0; k < 3; ++k)
                flat &= std::abs(with[std::size_t(k)] - without[std::size_t(k)]) <=
                        1e-5f * std::max(1.0f, without[std::size_t(k)]);
        }
        report(flat, name + ": halation leaves a flat field exactly as it was");
    }

    // Next to a light, the glow is red: the red layer gains far more than blue.
    {
        const film::Stock& glow = *film::stock(4);
        const film::Derived t = film::derive(glow);
        const float dark[3] = {0.02f, 0.02f, 0.02f};
        const float light[3] = {4.0f, 4.0f, 4.0f};
        const auto lit = film::reference(glow, t, dark, light, 1.0f, 1.0f);
        const auto plain = film::reference(glow, t, dark, dark, 1.0f, 1.0f);
        const float dr = lit[0] / plain[0], db = lit[2] / plain[2];
        report(dr > 2.0f && dr > 1.5f * db, "Cine 800T Glow: a shadow beside a light glows red",
               "red x" + std::to_string(dr) + ", blue x" + std::to_string(db));
        const film::Stock& cine = *film::stock(3);
        const film::Derived ct = film::derive(cine);
        const auto backed = film::reference(cine, ct, dark, light, 1.0f, 1.0f);
        const auto backedPlain = film::reference(cine, ct, dark, dark, 1.0f, 1.0f);
        report(backed[0] / backedPlain[0] < dr / 2.0f,
               "and the same emulsion with its anti-halation backing glows far less");
    }

    // A slide's clear film is the scanner's white, and its blacks are deep.
    {
        const film::Stock& slide = *film::stock(5);
        const film::Derived t = film::derive(slide);
        const float blown[3] = {500.0f, 500.0f, 500.0f};
        const auto white = film::reference(slide, t, blown, blown, 1.0f, 0.0f);
        checkNear(white[1], film::kMidGrey * std::exp2(film::kSlideWhiteStops), 0.02,
                  "Slide 50: clear film lands at the scanner's white");
        const float dim[3] = {film::kMidGrey / 4.0f, film::kMidGrey / 4.0f, film::kMidGrey / 4.0f};
        const auto shadow = film::reference(slide, t, dim, dim, 1.0f, 0.0f);
        report(shadow[1] < dim[1] * 0.5f, "and two stops under is far darker than two stops",
               std::to_string(shadow[1]));
    }

    // Black and white is grey, whatever the colour.
    {
        const film::Stock& mono = *film::stock(7);
        const film::Derived t = film::derive(mono);
        bool grey = true;
        for (const auto& c : chart()) {
            const auto o = film::reference(mono, t, c.data(), c.data(), 1.0f, 1.0f);
            grey &= std::abs(o[0] - o[1]) <= 1e-6f * o[1] && std::abs(o[2] - o[1]) <= 1e-6f * o[1];
        }
        report(grey, "Mono 400: every colour comes out grey");
    }

    report(film::stock(0) == nullptr && film::stock(film::kStockCount + 1) == nullptr,
           "stock 0 is no film, and past the list is no film too");

    // The C calls the Film tab lists the stocks from.
    float amount = -1, size = -1, unused = 0;
    bool listed = orion_film_stock_count() == film::kStockCount;
    for (int i = 1; i <= film::kStockCount; ++i)
        listed = listed && std::string(orion_film_stock_name(i)) == film::stock(i)->name;
    report(listed && std::string(orion_film_stock_name(0)).empty() &&
               std::string(orion_film_stock_name(film::kStockCount + 1)).empty(),
           "orion_film_stock_name lists every stock by its table name, and \"\" outside 1..count");
    report(orion_film_stock_grain(3, &amount, &size) == ORION_OK && amount == film::stock(3)->grainAmount &&
               size == film::stock(3)->grainSize &&
               orion_film_stock_grain(0, &unused, &unused) == ORION_ERR_BAD_ARG &&
               orion_film_stock_grain(1, nullptr, &unused) == ORION_ERR_BAD_ARG,
           "orion_film_stock_grain gives a stock's grain, and refuses no stock or a null out");
}

void testFilmKernelGpu() {
    section("Film emulation: the kernel against the model (GPU)");
    using orion::gpu::PixelFormat;

    std::unique_ptr<orion::gpu::Device> device;
    try {
        device = orion::gpu::Device::create();
    } catch (const std::exception& e) {
        report(false, "GPU device available", e.what());
        return;
    }
    auto library = orion::gpu::Library::createFromFile(
        *device, std::string(ORION_SHADER_DIR) + "/filmEmulate.metallib");
    auto kernel = orion::gpu::Kernel::create(*device, *library, "filmEmulate");

    const auto patches = chart();
    const auto kW = std::uint32_t(patches.size()), kH = 1u;
    auto src = orion::gpu::Texture::create(*device, kW, kH, PixelFormat::RGBA16Float);
    auto dst = orion::gpu::Texture::create(*device, kW, kH, PixelFormat::RGBA16Float);
    auto halo = orion::gpu::Texture::create(*device, 2, 2, PixelFormat::RGBA16Float);
    auto lut = orion::gpu::Texture::create(*device, film::kLutSize, 1, PixelFormat::RGBA32Float);

    // The kernel reads half floats, so the reference gets the same inputs.
    std::vector<__fp16> input(std::size_t(kW) * 4);
    std::vector<std::array<float, 3>> stored(kW);
    for (std::uint32_t i = 0; i < kW; ++i) {
        for (int c = 0; c < 3; ++c) {
            input[i * 4 + c] = static_cast<__fp16>(patches[i][std::size_t(c)]);
            stored[i][std::size_t(c)] = float(input[i * 4 + c]);
        }
        input[i * 4 + 3] = 1;
    }
    src->upload(input.data(), std::size_t(kW) * 4 * sizeof(__fp16));
    // A uniform halation blur, bright: bilinear lifting of a constant is that
    // constant, so the reference reads the same surround everywhere.
    const float around = 3.0f;
    std::vector<__fp16> haloPx(16, static_cast<__fp16>(around));
    halo->upload(haloPx.data(), 2 * 4 * sizeof(__fp16));
    const float surround[3] = {float(haloPx[0]), float(haloPx[0]), float(haloPx[0])};

    for (int i = 1; i <= film::kStockCount; ++i) {
        const film::Stock& s = *film::stock(i);
        const film::Derived t = film::derive(s);
        lut->upload(t.lut.data(), film::kLutSize * 4 * sizeof(float));

        for (const bool withHalo : {false, true}) {
            orion::pipe::params::Film f{};
            for (int c = 0; c < 3; ++c) {
                f.m0[c] = s.exposure[0][c];
                f.m1[c] = s.exposure[1][c];
                f.m2[c] = s.exposure[2][c];
                f.scan[c] = t.scan[c];
            }
            const float halation = withHalo ? 2.0f : 0.0f;
            f.halo[0] = s.halation * halation;
            f.halo[1] = s.halation * halation * s.haloGreen;
            f.size[0] = kW; f.size[1] = kH;
            f.haloSize[0] = withHalo ? 2u : 0u;
            f.haloSize[1] = withHalo ? 2u : 0u;
            f.midLogH = s.midLogH;
            f.lutLo = t.lo;
            f.lutSpan = t.hi - t.lo;
            f.amount = 0.8f;
            f.interimage = s.interimage;
            f.blurSigma = 0.0f;
            f.kind = std::uint32_t(s.kind);
            f.reversalContrast = film::kReversalContrast;

            orion::gpu::CommandBuffer cb(*device);
            cb.dispatch(*kernel, {src.get(), halo.get(), lut.get(), dst.get()}, &f, sizeof f, kW, kH);
            cb.commitAndWait();
            std::vector<__fp16> out(std::size_t(kW) * 4);
            dst->download(out.data(), std::size_t(kW) * 4 * sizeof(__fp16));

            double worst = 0;
            for (std::uint32_t p = 0; p < kW; ++p) {
                const auto want = film::reference(s, t, stored[p].data(),
                                                  withHalo ? surround : stored[p].data(), 0.8f, halation);
                for (int c = 0; c < 3; ++c) {
                    const double got = double(out[p * 4 + c]);
                    const double w = want[std::size_t(c)];
                    worst = std::max(worst, std::abs(got - w) / std::max(std::abs(w), 1e-3));
                }
            }
            // Half-float output and the GPU's own log10 and pow: a few parts
            // in a thousand, not a few percent.
            report(worst < 5e-3,
                   std::string(s.name) + (withHalo ? ", with halation" : "") +
                       ": the kernel matches the model",
                   "worst relative error " + std::to_string(worst));
        }
    }
}

void testFilmGraphGpu() {
    section("Film emulation in the develop graph (GPU)");
    namespace pipe = orion::pipe;

    std::unique_ptr<orion::gpu::Device> device;
    try {
        device = orion::gpu::Device::create();
    } catch (const std::exception& e) {
        report(false, "GPU device available", e.what());
        return;
    }

    // A dark frame with one bright light in the middle: big enough that a
    // quarter-millimetre halation is several pixels wide. The surround sits
    // six stops under the light, low on the curve, where the glow has room to
    // show: on a mid-grey surround the display's shoulder ate most of it.
    constexpr std::uint32_t kW = 512, kH = 384, kLight = 16;
    auto img = filmFrame(kW, kH, 60);
    for (std::uint32_t y = kH / 2 - kLight / 2; y < kH / 2 + kLight / 2; ++y)
        for (std::uint32_t x = kW / 2 - kLight / 2; x < kW / 2 + kLight / 2; ++x)
            img.samples[std::size_t(y) * kW + x] = 4000;

    std::unique_ptr<pipe::DevelopPipeline> dev;
    try {
        dev = std::make_unique<pipe::DevelopPipeline>(*device, std::string(ORION_SHADER_DIR), img);
    } catch (const std::exception& e) {
        report(false, "develop graph builds", e.what());
        return;
    }
    const auto ran = [&](const char* name) {
        for (const auto& n : dev->graph().lastRun())
            if (n.name == name) return n.executed;
        return false;
    };
    const auto frame = [&] {
        const std::uint32_t w = dev->outputWidth(), h = dev->outputHeight();
        std::vector<std::uint8_t> px(std::size_t(w) * h * 4);
        dev->output().download(px.data(), std::size_t(w) * 4, w, h);
        return px;
    };
    // Mean red minus mean blue over a ring just outside the light, in the
    // output's own size and stride.
    const auto glow = [&](const std::vector<std::uint8_t>& px) {
        const std::uint32_t w = dev->outputWidth(), h = dev->outputHeight();
        double red = 0, blue = 0;
        int n = 0;
        for (std::uint32_t y = 0; y < h; ++y)
            for (std::uint32_t x = 0; x < w; ++x) {
                const int dx = std::abs(int(x) - int(w / 2)), dy = std::abs(int(y) - int(h / 2));
                const int r = std::max(dx, dy);
                if (r < int(kLight / 2) + 2 || r > int(kLight / 2) + 6) continue;
                red += px[(std::size_t(y) * w + x) * 4];
                blue += px[(std::size_t(y) * w + x) * 4 + 2];
                ++n;
            }
        return (red - blue) / std::max(n, 1);
    };

    pipe::Adjustments adj{};
    adj.wb = pipe::WhiteBalance{};
    dev->apply(adj);
    dev->render();
    const auto plain = frame();
    report(!ran("film") && !ran("film:halo subsample"), "no stock: no film node runs");

    pipe::Adjustments cine = adj;
    cine.filmStock = 4;   // Cine 800T Glow
    cine.filmHalation = 0.0f;
    dev->apply(cine);
    dev->render();
    report(ran("film") && !ran("film:halo subsample"),
           "a stock with its halation at 0 runs the film node and not the halation chain");
    const auto noGlow = frame();
    report(noGlow != plain, "and it changes the picture");
    report(!pipe::DevelopPipeline::regionSupports(cine),
           "a region graph refuses film, so the canvas renders the whole frame");

    cine.filmHalation = 1.0f;
    dev->apply(cine);
    dev->render();
    report(ran("film:halo subsample") && ran("film:halo blur v2"), "halation runs its chain");
    const auto withGlow = frame();
    report(glow(withGlow) > glow(noGlow) + 2.0,
           "and the light gets a red glow round it",
           std::to_string(glow(noGlow)) + " -> " + std::to_string(glow(withGlow)));

    cine.filmAmount = 0.0f;
    dev->apply(cine);
    dev->render();
    report(!ran("film") && frame() == plain, "Amount 0 is the photograph without film, to the byte");

    adj.filmStock = 0;
    dev->apply(adj);
    dev->render();
    report(frame() == plain && !ran("film"), "back to no stock is back to the byte");
}
