/*  Crystal grain's host half: FilmGrain.h, research/film-grain-crystal.md. */

#include "pipe/FilmGrain.h"

#include "pipe/FilmModel.h"

#include <algorithm>
#include <cmath>

namespace orion::pipe::film {

namespace {

constexpr float kPi = 3.14159265f;
constexpr float kLog10e = 0.43429448f;
constexpr float kLn10 = 2.30258509f;
/// The radius is clamped to this many sigmas each side (film_crystal.slang).
constexpr float kClampSigmas = 3.0f;

/// E[exp(2 s Z)] for Z standard normal clamped to +-kClampSigmas: the mean
/// grain area over pi r_median^2, as the kernel draws radii.
float areaFactor(float s) {
    constexpr int n = 600;
    const float dz = 2.0f * kClampSigmas / n;
    double sum = 0.0, mass = 0.0;
    for (int i = 0; i < n; ++i) {
        const float z = -kClampSigmas + (float(i) + 0.5f) * dz;
        const double w = std::exp(-0.5 * z * z) * dz / std::sqrt(2.0 * kPi);
        sum += w * std::exp(2.0 * s * z);
        mass += w;
    }
    const double tail = (1.0 - mass) / 2.0;   // the clamped mass, at each end
    return float(sum + tail * (std::exp(2.0 * s * kClampSigmas) + std::exp(-2.0 * s * kClampSigmas)));
}

}  // namespace

bool hasGranularity(int stock) {
    return stock >= 1 && stock < kGranularityRows && film::stock(stock) != nullptr;
}

float selwynUm(float rms) {
    return rms / 1000.0f * std::sqrt(kPi) * (kApertureUm / 2.0f);
}

float grainAreaUm2(float rms) {
    // Nutting-Siedentopf at net density 1: G^2 = log10(e) * a * D.
    const float g = selwynUm(rms);
    return g * g / kLog10e / kBooleanExcess;
}

CrystalParams crystalParams(int index, const Derived& t, float pitchUm, std::uint32_t w,
                            std::uint32_t h) {
    CrystalParams p{};
    const Stock* s = stock(index);
    if (!s || !hasGranularity(index) || pitchUm <= 0.0f) return p;
    const bool slide = s->kind == Kind::Reversal;
    const bool mono = s->kind == Kind::Mono;
    p.size[0] = w;
    p.size[1] = h;
    p.layers = mono ? 1u : 3u;
    p.seed = kCrystalSeed;
    p.spread = kRadiusSpread;
    p.sign = slide ? -1.0f : 1.0f;
    const float factor = areaFactor(kRadiusSpread);
    for (int k = 0; k < 3; ++k) {
        const float area = grainAreaUm2(kGranularity[index].rms[k]);
        const float median = std::sqrt(area / (kPi * factor)) / pitchUm;
        const float largest = median * std::exp(kRadiusSpread * kClampSigmas);
        // Cells at least the largest grain wide, a whole number to a pixel, so
        // a grain reaches only into the cells next to its own and every cell
        // lies in one pixel, whose density it takes.
        const float fit = std::floor(1.0f / largest);
        // ponytail: a frame this coarse (pixels over 64 grains wide: under
        // ~3,300 px long for the finest stock) holds tens of thousands of grains
        // a pixel and shows none of them; it is not rendered, and stays Standard.
        if (fit > 64.0f) return {};
        const auto cells = std::uint32_t(std::max(fit, 1.0f));
        const float cell = pitchUm / float(cells);
        p.cells[k] = cells;
        p.radius[k] = median;
        p.cap[k] = std::min(largest, 1.0f / float(cells));
        // Nutting: coverage 1 - 10^-D, so lambda * E[a] = D ln 10.
        p.lambda[k] = kLn10 * cell * cell / area;
        const float want = kSubPerRadius / median;
        p.sub[k] = std::clamp(std::uint32_t(std::ceil(want / 32.0f)) * 32u, kSubMin, kSubMax);

        // The table holds sign * (D - D_mid) / gamma (FilmModel.cpp): gamma is
        // read back from it, so this follows whatever the table is.
        const int layer = mono ? 0 : k;
        const float x0 = s->midLogH - 0.5f, x1 = s->midLogH + 0.5f;
        const float dD = density(*s, x1)[std::size_t(layer)] - density(*s, x0)[std::size_t(layer)];
        const float dT = lutAt(t, layer, x1) - lutAt(t, layer, x0);
        p.gamma[k] = std::abs(dT) > 1e-6f ? std::abs(dD / dT) : 1.0f;
        // Net of base and fog: a negative's base is the table's floor, which
        // `scan` measures from; a slide's clear film is the table's top.
        p.floor[k] = slide ? t.lut[(kLutSize - 1) * 4 + std::size_t(layer)] : t.scan[layer];
    }
    return p;
}

}  // namespace orion::pipe::film
