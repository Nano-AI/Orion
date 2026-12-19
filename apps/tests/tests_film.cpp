// Film emulation: the stock tables, the model, the kernel and the graph.
//
// research/film-emulation.md. The model's invariants are checked on the CPU
// reference (FilmModel.cpp); the kernel is held to that reference on a real
// GPU; the graph is checked for what a photograph without film must keep —
// the same bytes, and no film node running.

#include "harness.h"

#include "orion/orion.h"
#include "CApiFilm.h"
#include "pipe/FilmModel.h"

#include <limits>
#include <set>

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
    for (const float iso : {100.0f, 200.0f, 250.0f, 400.0f, 500.0f, 800.0f, 3200.0f})
        checkNear(film::isoMid(iso), std::log10(0.8 / iso) + 1.26, 1e-4,
                  "ISO " + std::to_string(int(iso)) + " lands where log10(0.8/ISO) + 1.26 does");

    for (int i = 1; i <= film::kStockCount; ++i) {
        const film::Stock& s = *film::stock(i);
        const std::string name = s.name;
        const film::Derived t = film::derive(s);
        // Redscale's green and blue layers are exposed through the layers
        // above them on purpose (§8): its grey is red-orange, checked below.
        const bool redscale = name == "Redscale";

        double rowErr = 0;
        for (const auto& row : s.exposure)
            rowErr = std::max(rowErr, std::abs(double(row[0] + row[1] + row[2]) - 1.0));
        report(redscale || rowErr < 1e-3, name + ": every exposure row sums to 1, so white exposes each layer alike",
               std::to_string(rowErr));
        report(s.midLogH - 0.5f > s.curve->p[0].logH && s.midLogH + 0.5f < s.curve->p[s.curve->count - 1].logH,
               name + ": mid-grey, and half a log unit either side, sits on the printed curve");

        bool monotone = true;
        for (int k = 0; k < 3; ++k)
            for (std::uint32_t j = 1; j < film::kLutSize; ++j)
                monotone &= t.lut[j * 4 + std::size_t(k)] >= t.lut[(j - 1) * 4 + std::size_t(k)] - 1e-6f;
        report(monotone, name + ": the developed table never turns back on itself");

        const float grey[3] = {film::kMidGrey, film::kMidGrey, film::kMidGrey};
        const auto mid = film::reference(s, t, grey, grey, 1.0f, 1.0f);
        report(redscale ? mid[0] > 2.0f * mid[1] && mid[1] > mid[2]
                        : std::abs(mid[0] - 0.18f) < 1e-4f && std::abs(mid[1] - 0.18f) < 1e-4f &&
                              std::abs(mid[2] - 0.18f) < 1e-4f,
               name + (redscale ? ": mid-grey comes out red-orange" : ": mid-grey comes out mid-grey, neutral"),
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
        std::string detail;
        for (const auto& c : chart()) {
            const auto o = film::reference(mono, t, c.data(), c.data(), 1.0f, 1.0f);
            // ⚠ Plus 1e-7 absolute: the Amount blend, c + (film - c) · 1, is
            // not exactly `film` in float, and where the film is near black
            // and the colour is not, the residue is a few 1e-8 per channel.
            grey &= std::abs(o[0] - o[1]) <= 1e-6f * o[1] + 1e-7f && std::abs(o[2] - o[1]) <= 1e-6f * o[1] + 1e-7f;
            if (!grey) { detail = std::to_string(o[0]) + " " + std::to_string(o[1]) + " " + std::to_string(o[2]); break; }
        }
        report(grey, "Mono 400: every colour comes out grey", detail);
    }

    // The stock's own contrast comes through: across mid-grey ±0.5 log H the
    // developed table rises by the datasheet gradient over its reference's
    // (Portra 400 for a negative, Velvia 50 for a slide), §3.
    {
        const auto gamma = [](const film::Stock& s) {
            return std::abs(film::density(s, s.midLogH + 0.5f)[1] - film::density(s, s.midLogH - 0.5f)[1]);
        };
        bool all = true;
        std::string worst;
        for (int i = 1; i <= film::kStockCount; ++i) {
            const film::Stock& s = *film::stock(i);
            const film::Stock& ref = *film::stock(s.kind == film::Kind::Reversal ? 5 : 1);
            const film::Derived t = film::derive(s);
            const float slope = film::lutAt(t, 1, s.midLogH + 0.5f) - film::lutAt(t, 1, s.midLogH - 0.5f);
            const float want = gamma(s) / gamma(ref);
            if (std::abs(slope / want - 1.0f) > 0.01f) {
                all = false;
                worst += std::string(s.name) + " " + std::to_string(slope) + " vs " + std::to_string(want) + "; ";
            }
        }
        report(all, "every stock's contrast at mid-grey is its datasheet gradient over its reference's", worst);
    }

    // Halation is physics, not taste (§3): a film without antihalation
    // returns T · R of the light that reached its base, R the base's
    // internal reflectance to diffuse light (Fresnel inside the escape cone,
    // total reflection outside it), T = 0.02 the share of red light the
    // unexposed emulsion lets through to the base, measured on a real
    // CineStill 800T frame (research/film-emulation.md §3).
    {
        const double n = 1.48;   // cellulose triacetate
        double num = 0, den = 0;
        for (int i = 0; i < 20000; ++i) {
            const double th = (i + 0.5) / 20000.0 * 1.5707963267948966;
            const double w = std::cos(th) * std::sin(th);
            double r = 1.0;
            const double st = n * std::sin(th);
            if (st < 1.0) {
                const double ct = std::sqrt(1.0 - st * st), ci = std::cos(th);
                const double rs = (n * ci - ct) / (n * ci + ct), rp = (n * ct - ci) / (n * ct + ci);
                r = (rs * rs + rp * rp) / 2.0;
            }
            num += r * w;
            den += w;
        }
        const double unbacked = 0.02 * num / den;
        checkNear(film::stock(4)->halation, unbacked, 0.0005, "Cine 800T Glow's halation is an unbacked base's T · R");
        checkNear(film::stock(6)->halation, unbacked, 0.0005, "and Tungsten Slide's, the same emulsion");
        bool backed = true;
        for (int i = 1; i <= film::kStockCount; ++i) {
            const std::string name = film::stock(i)->name;
            if (name != "Cine 800T Glow" && name != "Tungsten Slide" && name != "Newsreel 250" &&
                name != "Wild Colour 200")
                backed &= film::stock(i)->halation == 0.0f;
        }
        report(backed, "every stock with an antihalation layer or rem-jet has no halation");
        checkNear(film::stock(29)->halation, unbacked, 0.0005,
                  "Wild Colour 200, \"limited antihalation\", has an unbacked base's");
        report(film::stock(19)->halation > 0.0f && film::stock(19)->halation < unbacked / 4.0,
               "Newsreel 250's grey base lets some back, far less than none");
    }

    // Grain follows each sheet's diffuse rms granularity over the stock's
    // gradient (§3, "Grain"), one constant for every stock. Kodak's C-41
    // sheets give a Print Grain Index instead, bridged as 4 · PGI / 37.
    {
        constexpr float kGrainPerRms = 0.0012f;
        // `from`: the stock whose curve the grain is measured on, when the
        // stock's own curve is a print or a cross-process of it (§8); 0 is
        // the stock itself. rms 0: none published, no grain set.
        const struct { const char* name; float rms; int from = 0; } kRms[] = {
            {"Portrait 400", 4.0f}, {"Vivid 100", 4.0f * 25.0f / 37.0f}, {"Cine 500T", 6.5f},
            {"Cine 800T Glow", 6.5f}, {"Slide 50", 9.0f}, {"Tungsten Slide", 6.5f}, {"Mono 400", 17.0f},
            {"Portrait 800", 4.0f * 48.0f / 37.0f}, {"Golden 200", 4.0f * 44.0f / 37.0f},
            {"Everyday 400", 4.0f * 46.0f / 37.0f}, {"Street 400", 4.0f}, {"Night 1600", 7.0f},
            {"Pastel 400", 4.0f}, {"Heritage 64", 10.0f}, {"Clean Slide 100", 8.0f}, {"Pro Slide 100", 8.0f},
            {"Cine 250D", 6.5f}, {"Infrared (estimated)", 17.0f}, {"Newsreel 250", 14.0f}, {"Mono 3200", 18.0f},
            {"Aerial Slide", 13.0f}, {"Aerial Negative", 16.0f}, {"Aerial Negative IV", 15.5f},
            {"Vivid Cine 160T", 3.5f}, {"Cine Slide 100", 12.0f}, {"Classic Cine 500T", 16.0f},
            {"Cinema Print", 6.5f, 17}, {"Premier Print", 6.5f, 17}, {"Wild Colour 200", 0.0f},
            {"Mono Slide 200", 11.0f}, {"Infrared Mono 400", 14.0f}, {"Purple Swap", 4.0f},
            {"Turquoise Swap", 4.0f}, {"Cross-Processed", 8.0f, 15}, {"Redscale", 4.0f * 44.0f / 37.0f},
            {"Two-Strip Colour", 14.0f},
        };
        bool all = int(std::size(kRms)) == film::kStockCount;
        std::string off;
        for (int i = 1; i <= film::kStockCount && all; ++i) {
            const film::Stock& s = *film::stock(i);
            const film::Stock& m = *film::stock(kRms[i - 1].from ? kRms[i - 1].from : i);
            const float g = std::abs(film::density(m, m.midLogH + 0.5f)[1] - film::density(m, m.midLogH - 0.5f)[1]);
            const float want = kGrainPerRms * kRms[i - 1].rms / g;
            const bool wrong = want > 0.0f ? std::abs(s.grainAmount / want - 1.0f) > 0.03f : s.grainAmount != 0.0f;
            if (std::string(kRms[i - 1].name) != s.name || wrong ||
                s.grainSize != 2.0f) {
                all = false;
                off = std::string(s.name) + " " + std::to_string(s.grainAmount) + " vs " + std::to_string(want);
            }
        }
        report(all, "every stock's grain is its published granularity over its gradient", off);
    }

    // The infrared stock: foliage turns red or magenta, sky does not.
    {
        const film::Stock& ir = *film::stock(18);
        const film::Derived t = film::derive(ir);
        const float leaf[3] = {0.05f, 0.12f, 0.04f}, sky[3] = {0.2f, 0.3f, 0.6f};
        const auto l = film::reference(ir, t, leaf, leaf, 1.0f, 0.0f);
        const auto k = film::reference(ir, t, sky, sky, 1.0f, 0.0f);
        report(l[0] > 2.0f * l[1] && k[0] < k[2], "Infrared: green leaves come out red over green, a blue sky does not",
               "leaf " + std::to_string(l[0]) + " " + std::to_string(l[1]) + " " + std::to_string(l[2]));
    }

    // Own colour balance (§7). Under its own design light a stock is exactly
    // the neutral stock: grey exposes every layer alike.
    {
        double worst = 0;
        for (int i = 1; i <= film::kStockCount; ++i) {
            const film::Stock& s = *film::stock(i);
            const film::Stock b = film::balanced(s, {s.designK, s.designK >= 4000.0f ? orion::pipe::kDaylightTint : 0.0f});
            for (int k = 0; k < 3; ++k) {
                const auto& was = s.exposure[k];
                const auto& row = b.exposure[k];
                worst = std::max(worst, std::abs(double(row[0] + row[1] + row[2]) - double(was[0] + was[1] + was[2])));
            }
        }
        report(worst < 1e-3, "every stock under its own design light sees grey as it does with the switch off",
               std::to_string(worst));
        // Elsewhere it is tinted as the datasheet's sensitivities say: the red
        // over blue layer exposure of a grey, Rec.2020 von Kries against the
        // spectral integral tools/film-matrices.py prints (D55 or 3200 K
        // Planckian design light), within 15 %: scaling in Rec.2020 is an
        // approximation, research/film-emulation.md §7.
        const struct { int stock; float k; double spectral; } kTint[] = {
            {9, 3200.0f, 3.188},   // Golden 200, a daylight stock under tungsten: orange
            {3, 5500.0f, 0.318},   // Cine 500T, a tungsten stock in daylight: blue
        };
        for (const auto& c : kTint) {
            const film::Stock b = film::balanced(*film::stock(c.stock), {c.k, c.k >= 4000.0f ? orion::pipe::kDaylightTint : 0.0f});
            const double grey[3] = {b.exposure[0][0] + b.exposure[0][1] + b.exposure[0][2], 0,
                                    b.exposure[2][0] + b.exposure[2][1] + b.exposure[2][2]};
            const double ratio = grey[0] / grey[2];
            report(std::abs(std::log(ratio / c.spectral)) < std::log(1.15),
                   std::string(film::stock(c.stock)->name) + " at " + std::to_string(int(c.k)) +
                       " K: red over blue layer within 15 % of the spectral integral",
                   std::to_string(ratio) + " vs " + std::to_string(c.spectral));
        }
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
    {
        const std::set<std::string> known = {"Colour negative", "Cinema", "Slide", "Black & white",
                                              "Infrared & experimental", "Aerial & military", "Cinema print",
                                              "Lomography & experimental"};
        bool grouped = std::string(orion_film_stock_category(0)).empty() &&
                       std::string(orion_film_stock_category(film::kStockCount + 1)).empty();
        std::string stray;
        for (int i = 1; i <= film::kStockCount; ++i)
            if (!known.count(orion_film_stock_category(i))) stray += std::string(film::stock(i)->name) + " ";
        report(grouped && stray.empty(), "every stock has a category from the Film menu's known set, and \"\" outside 1..count",
               stray);
    }
    report(orion_film_stock_grain(3, &amount, &size) == ORION_OK && amount == film::stock(3)->grainAmount &&
               size == film::stock(3)->grainSize &&
               orion_film_stock_grain(0, &unused, &unused) == ORION_ERR_BAD_ARG &&
               orion_film_stock_grain(1, nullptr, &unused) == ORION_ERR_BAD_ARG,
           "orion_film_stock_grain gives a stock's grain, and refuses no stock or a null out");

    // The facade's film fields: a stock from a newer build is no film, and a NaN is the default.
    {
        OrionAdjustments in{};
        orion::pipe::Adjustments out;
        in.film_stock = film::kStockCount + 3;
        in.film_amount = std::numeric_limits<float>::quiet_NaN();
        in.film_halation = std::numeric_limits<float>::infinity();
        in.film_glow = std::numeric_limits<float>::quiet_NaN();
        in.film_fog = 7.0f;
        in.film_balance = 5;
        orion::capi::filmFromC(in, out);
        report(out.filmStock == 0 && out.filmAmount == 1.0f && out.filmHalation == 1.0f && out.filmGlow == 0.0f &&
                   out.filmFog == 1.0f && out.filmBalance == 1,
               "an unknown stock reads as no film, a non-finite slider as its default, the rest clamp");
        in.film_stock = -1;
        orion::capi::filmFromC(in, out);
        report(out.filmStock == 0, "and so does a negative stock");
    }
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
            // The fourth is the crystal plate, unread with `crystal` 0.
            cb.dispatch(*kernel, {src.get(), halo.get(), lut.get(), halo.get(), dst.get()}, &f, sizeof f, kW, kH);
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

    // At the slider's top, 3: the stock's own fraction is the physical
    // 0.012 (research/film-emulation.md §3), and a light six stops over a
    // grey surround, as here, glows by under a code value at 1. This checks
    // the wiring; tests above check the magnitude.
    cine.filmHalation = 3.0f;
    dev->apply(cine);
    dev->render();
    report(ran("film:halo subsample") && ran("film:halo blur v2"), "halation runs its chain");
    const auto withGlow = frame();
    report(glow(withGlow) > glow(noGlow) + 1.0,
           "and the light gets a red glow round it",
           std::to_string(glow(noGlow)) + " -> " + std::to_string(glow(withGlow)));

    // Own colour balance: a tungsten stock under this frame's as-shot light
    // renders differently, and switching it off again is the stock as it was.
    cine.filmHalation = 0.0f;
    cine.filmBalance = 1;
    dev->apply(cine);
    dev->render();
    const auto balanced = frame();
    cine.filmBalance = 0;
    dev->apply(cine);
    dev->render();
    report(balanced != noGlow && frame() == noGlow,
           "own colour balance changes the stock's rendering, and off is the stock as before, to the byte");

    cine.filmAmount = 0.0f;
    dev->apply(cine);
    dev->render();
    report(!ran("film") && frame() == plain, "Amount 0 is the photograph without film, to the byte");

    adj.filmStock = 0;
    dev->apply(adj);
    dev->render();
    report(frame() == plain && !ran("film"), "back to no stock is back to the byte");
}

void testFilmGlowFogGpu() {
    section("Film emulation: Glow, Fog, and film switched on from off (GPU)");
    namespace pipe = orion::pipe;

    std::unique_ptr<orion::gpu::Device> device;
    try {
        device = orion::gpu::Device::create();
    } catch (const std::exception& e) {
        report(false, "GPU device available", e.what());
        return;
    }
    using Graph = std::unique_ptr<pipe::DevelopPipeline>;
    const auto graph = [&](const orion::raw::BayerImage& img) {
        return std::make_unique<pipe::DevelopPipeline>(*device, std::string(ORION_SHADER_DIR), img);
    };
    const auto render = [](Graph& g, const pipe::Adjustments& a) {
        g->apply(a);
        g->render();
        const std::uint32_t w = g->outputWidth(), h = g->outputHeight();
        std::vector<std::uint8_t> px(std::size_t(w) * h * 4);
        g->output().download(px.data(), std::size_t(w) * 4, w, h);
        return px;
    };
    const auto ran = [](Graph& g, const char* name) {
        for (const auto& n : g->graph().lastRun())
            if (n.name == name) return n.executed;
        return false;
    };
    pipe::Adjustments plainAdj{};
    plainAdj.wb = pipe::WhiteBalance{};

    // A dark frame with one light, as testFilmGraphGpu's.
    constexpr std::uint32_t kW = 512, kH = 384, kLight = 16;
    auto lit = filmFrame(kW, kH, 60);
    for (std::uint32_t y = kH / 2 - kLight / 2; y < kH / 2 + kLight / 2; ++y)
        for (std::uint32_t x = kW / 2 - kLight / 2; x < kW / 2 + kLight / 2; ++x)
            lit.samples[std::size_t(y) * kW + x] = 4000;

    Graph dev;
    try {
        dev = graph(lit);
    } catch (const std::exception& e) {
        report(false, "develop graph builds", e.what());
        return;
    }
    const auto plain = render(dev, plainAdj);
    const std::uint32_t w = dev->outputWidth(), h = dev->outputHeight();
    // Mean of all three channels over a square ring round the light.
    const auto ring = [&](const std::vector<std::uint8_t>& px, int from, int to) {
        double sum = 0;
        int n = 0;
        for (std::uint32_t y = 0; y < h; ++y)
            for (std::uint32_t x = 0; x < w; ++x) {
                const int r = std::max(std::abs(int(x) - int(w / 2)), std::abs(int(y) - int(h / 2)));
                if (r < from || r > to) continue;
                for (int c = 0; c < 3; ++c) sum += px[(std::size_t(y) * w + x) * 4 + std::size_t(c)];
                n += 3;
            }
        return sum / std::max(n, 1);
    };

    // A.1: Strength 0 pushes nothing, so turning it up must push the stock
    // picked meanwhile, not render its matrix through the old stock's table.
    {
        pipe::Adjustments a = plainAdj;
        a.filmStock = 1;
        render(dev, a);
        a.filmAmount = 0.0f;
        render(dev, a);
        a.filmStock = 5;
        render(dev, a);
        a.filmAmount = 1.0f;
        const auto switched = render(dev, a);
        Graph fresh = graph(lit);
        const auto direct = render(fresh, a);
        report(switched == direct, "Strength 0, another stock, Strength 1: the same bytes as that stock applied fresh");

        // A sidecar that opens at Strength 0 has had no table written at all.
        Graph opened = graph(lit);
        pipe::Adjustments off = a;
        off.filmAmount = 0.0f;
        render(opened, off);
        report(render(opened, a) == direct, "a photo opened at Strength 0, then turned up, renders its stock");
        render(dev, plainAdj);
    }

    // Glow and Fog at 0, no stock: no node of theirs runs, and the bytes are the same.
    {
        pipe::Adjustments a = plainAdj;
        a.filmGlow = 1.0f;
        a.filmFog = 1.0f;
        render(dev, a);
        a.filmGlow = 0.0f;
        a.filmFog = 0.0f;
        const auto back = render(dev, a);
        report(back == plain && !ran(dev, "film:glow + fog") && !ran(dev, "film:glow subsample"),
               "Glow and Fog at 0 with no stock: their nodes off, the photograph to the byte");
    }

    // Glow moves light from the lamp into its surround.
    {
        pipe::Adjustments a = plainAdj;
        a.filmGlow = 1.0f;
        const auto glow = render(dev, a);
        report(ran(dev, "film:glow + fog") && !ran(dev, "film:fog blur v2"), "Glow runs its chain and not Fog's");
        const double nearBefore = ring(plain, kLight / 2 + 3, kLight / 2 + 30);
        const double nearAfter = ring(glow, kLight / 2 + 3, kLight / 2 + 30);
        const double coreBefore = ring(plain, 0, kLight / 2 - 3), coreAfter = ring(glow, 0, kLight / 2 - 3);
        report(nearAfter > nearBefore + 8.0 && coreAfter <= coreBefore,
               "Glow spreads the light into its surround, and the light itself is no brighter",
               "surround " + std::to_string(nearBefore) + " -> " + std::to_string(nearAfter) + ", core " +
                   std::to_string(coreBefore) + " -> " + std::to_string(coreAfter));
    }

    {
        pipe::Adjustments a = plainAdj;
        a.filmFog = 1.0f;
        render(dev, a);
        report(ran(dev, "film:fog blur v2"), "Fog runs its passes");
    }

    // On a flat field there is nothing to spread: Glow and Fog leave it be.
    {
        Graph flat = graph(filmFrame(kW, kH, 900));
        const auto before = render(flat, plainAdj);
        pipe::Adjustments a = plainAdj;
        a.filmGlow = 1.0f;
        a.filmFog = 1.0f;
        const auto after = render(flat, a);
        int worst = 0;
        // The demosaic's own border is not flat, and a blur carries the
        // interior into it: the field is judged inside it.
        const std::uint32_t fw = flat->outputWidth(), fh = flat->outputHeight();
        for (std::uint32_t y = 8; y + 8 < fh; ++y)
            for (std::uint32_t x = 8; x + 8 < fw; ++x)
                for (int c = 0; c < 3; ++c) {
                    const std::size_t i = (std::size_t(y) * fw + x) * 4 + std::size_t(c);
                    worst = std::max(worst, std::abs(int(after[i]) - int(before[i])));
                }
        // The chain is half floats: a mean of a constant is that constant to
        // a part in a thousand, which the display shows as a code or two.
        report(worst <= 2, "Glow and Fog at 1 leave a flat field as it was, to two display codes",
               "worst " + std::to_string(worst));
    }

    // A grey ramp stays a ramp under Fog and Glow: they lift its black and
    // lower its contrast, and never reverse it.
    {
        auto ramp = filmFrame(kW, kH, 0);
        for (std::uint32_t y = 0; y < kH; ++y)
            for (std::uint32_t x = 0; x < kW; ++x)
                ramp.samples[std::size_t(y) * kW + x] = std::uint16_t(8 + x * 3800 / kW);
        Graph g = graph(ramp);
        const auto before = render(g, plainAdj);
        pipe::Adjustments a = plainAdj;
        a.filmFog = 1.0f;
        a.filmGlow = 1.0f;
        const auto after = render(g, a);
        const std::uint32_t gw = g->outputWidth(), row = g->outputHeight() / 2;
        bool monotone = true;
        // Inside the demosaic's border, which is not a ramp to begin with.
        for (std::uint32_t x = 9; x + 8 < gw; ++x)
            for (int c = 0; c < 3; ++c)
                monotone &= after[(std::size_t(row) * gw + x) * 4 + std::size_t(c)] + 1 >=
                            after[(std::size_t(row) * gw + x - 1) * 4 + std::size_t(c)];
        const auto at = [&](const std::vector<std::uint8_t>& px, std::uint32_t x) {
            return int(px[(std::size_t(row) * gw + x) * 4 + 1]);
        };
        report(monotone && at(after, 8) > at(before, 8) && at(after, gw - 9) - at(after, 8) < at(before, gw - 9) - at(before, 8),
               "a grey ramp under Fog and Glow stays in order, with its black lifted and its range narrowed",
               std::string(monotone ? "" : "out of order; ") + "black " + std::to_string(at(before, 8)) + " -> " +
                   std::to_string(at(after, 8)) + ", white " + std::to_string(at(before, gw - 9)) + " -> " +
                   std::to_string(at(after, gw - 9)));
    }

    report(!pipe::DevelopPipeline::regionSupports([] { pipe::Adjustments a; a.filmGlow = 0.5f; return a; }()) &&
               !pipe::DevelopPipeline::regionSupports([] { pipe::Adjustments a; a.filmFog = 0.5f; return a; }()),
           "a region graph refuses Glow and Fog, which read the whole frame");

    // The C call the tab reads a stock's Glow and Fog from.
    float glow = -1, fog = -1, unused = 0;
    report(orion_film_stock_glow_fog(4, &glow, &fog) == ORION_OK && glow == film::stock(4)->glow &&
               fog == film::stock(4)->fog && glow > 0.0f &&
               orion_film_stock_glow_fog(0, &unused, &unused) == ORION_ERR_BAD_ARG &&
               orion_film_stock_glow_fog(1, nullptr, &unused) == ORION_ERR_BAD_ARG,
           "orion_film_stock_glow_fog gives a stock's Glow and Fog, and refuses no stock or a null out");
}
