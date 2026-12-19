/*  Film model — see FilmModel.h. ⚠ `reference` is the shader's arithmetic in
 *  C++, line for line; change one and the parity test makes you change the
 *  other (film.slang).
 */

#include "pipe/FilmModel.h"

#include "pipe/HueSatMap.h"

#include <algorithm>
#include <cmath>

namespace orion::pipe::film {

namespace {

/// Fritsch–Carlson monotone cubic through one layer's printed points. The
/// same interpolation as ToneCurve.cpp: a printed H&D curve has no wiggle, so
/// neither may the table.
float monotone(const Curve& c, int layer, float x) {
    const int n = c.count;
    const auto X = [&](int i) { return c.p[i].logH; };
    const auto Y = [&](int i) { return c.p[i].d[layer]; };
    int k = 0;
    while (k < n - 2 && x > X(k + 1)) ++k;
    const auto secant = [&](int i) { return (Y(i + 1) - Y(i)) / (X(i + 1) - X(i)); };
    const auto tangent = [&](int i) {
        if (i == 0) return secant(0);
        if (i == n - 1) return secant(n - 2);
        const float a = secant(i - 1), b = secant(i);
        if (a * b <= 0.0f) return 0.0f;
        // Harmonic mean: Fritsch & Butland's form of the monotone condition.
        return 2.0f * a * b / (a + b);
    };
    const float h = X(k + 1) - X(k);
    const float t = (x - X(k)) / h;
    const float t2 = t * t, t3 = t2 * t;
    return (2 * t3 - 3 * t2 + 1) * Y(k) + (t3 - 2 * t2 + t) * h * tangent(k) +
           (-2 * t3 + 3 * t2) * Y(k + 1) + (t3 - t2) * h * tangent(k + 1);
}

/// The green (or only) layer's gradient at mid-grey, over ±0.5 log H.
float midGamma(const Stock& s) {
    const auto up = density(s, s.midLogH + 0.5f), down = density(s, s.midLogH - 0.5f);
    return std::max(std::abs(up[1] - down[1]), 0.05f);
}

}  // namespace

std::array<float, 3> density(const Stock& s, float logH) {
    const Curve& c = *s.curve;
    std::array<float, 3> d{};
    const float first = c.p[0].logH, last = c.p[c.count - 1].logH;
    for (int k = 0; k < 3; ++k) {
        if (logH <= first) {
            d[k] = c.p[0].d[k];
        } else if (logH < last) {
            d[k] = monotone(c, k, logH);
        } else if (s.kind == Kind::Reversal) {
            d[k] = c.p[c.count - 1].d[k];
        } else {
            // Past the printed range a negative keeps building density, ever
            // more slowly. The datasheets stop where the curve is still
            // climbing; this continues it at its last slope, rolling off over
            // one log10 unit (research/UNSOURCED.md §35).
            const auto& a = c.p[c.count - 2];
            const auto& b = c.p[c.count - 1];
            const float slope = std::max((b.d[k] - a.d[k]) / (b.logH - a.logH), 0.0f);
            d[k] = b.d[k] + slope * (1.0f - std::exp(-(logH - last)));
        }
    }
    return d;
}

Derived derive(const Stock& s) {
    Derived out;
    // Mid-grey on an entry, not between two: read linearly across a kink in
    // the printed curve, a mid-grey between entries came out up to 6e-4 off
    // neutral (Gold 200's blue).
    const float step = (kLutBelow + kLutAbove) / float(kLutSize - 1);
    out.lo = s.midLogH - std::round(kLutBelow / step) * step;
    out.hi = out.lo + kLutBelow + kLutAbove;
    const auto mid = density(s, s.midLogH);
    const auto up = density(s, s.midLogH + 0.5f);
    const auto down = density(s, s.midLogH - 0.5f);
    const auto floor = density(s, out.lo);
    const float sign = s.kind == Kind::Reversal ? -1.0f : 1.0f;

    // Each layer is divided by its own gradient, as a scanner calibrated to
    // the film sets each channel's gain, and then multiplied by the stock's
    // green gradient over its reference's (Portra 400 for a negative, Velvia
    // 50 for a slide): a scan or print of fixed contrast passes the film's
    // own contrast through, since a system's gamma is the product of its
    // stages' (Hunt 2004). Each reference keeps the unit contrast it had.
    const float contrast = midGamma(s) / midGamma(kStocks[s.kind == Kind::Reversal ? 4 : 0]);
    float gamma[3];
    for (int k = 0; k < 3; ++k) {
        gamma[k] = std::max(std::abs(up[k] - down[k]), 0.05f) / contrast;
        out.scan[k] = (mid[k] - floor[k]) / gamma[k];
    }
    out.lut.resize(std::size_t(kLutSize) * 4, 0.0f);
    for (std::uint32_t i = 0; i < kLutSize; ++i) {
        const float x = out.lo + (out.hi - out.lo) * float(i) / float(kLutSize - 1);
        const auto d = density(s, x);
        for (int k = 0; k < 3; ++k)
            out.lut[i * 4 + std::size_t(k)] = sign * (d[k] - mid[k]) / gamma[k];
    }
    if (s.kind == Kind::Reversal) {
        // Clear film, in the table's units, and the quadratic that carries the
        // slide's own contrast at mid-grey up to the scanner's white there.
        const float white = kSlideWhiteStops * 0.30103f;   // log10 2
        for (int k = 0; k < 3; ++k) {
            const float top = std::max(out.lut[(kLutSize - 1) * 4 + std::size_t(k)], 0.05f);
            out.scan[k] = std::max((white - kReversalContrast * top) / (top * top), 0.0f);
        }
    }
    return out;
}

namespace {
/// A white of luminance 1 in linear Rec.2020, at Orion's white-balance locus.
std::array<float, 3> whiteRgb(const WhiteBalance& wb) {
    float x = 0.0f, y = 0.0f;
    whitePointXy(wb, x, y);
    const float xyz[3] = {x / y, 1.0f, (1.0f - x - y) / y};
    static const huesat::Mat3 toRgb = huesat::invert(huesat::kRec2020ToXyzD65);
    std::array<float, 3> rgb{};
    for (int r = 0; r < 3; ++r)
        rgb[r] = toRgb[r * 3] * xyz[0] + toRgb[r * 3 + 1] * xyz[1] + toRgb[r * 3 + 2] * xyz[2];
    return rgb;
}
}  // namespace

Stock balanced(const Stock& s, const WhiteBalance& scene) {
    // The datasheets' "daylight" is 5500 K on the daylight locus, where
    // Orion's Daylight preset sits; tungsten is on the Planckian.
    const WhiteBalance design{s.designK, s.designK >= 4000.0f ? kDaylightTint : 0.0f};
    const auto lit = whiteRgb(scene), made = whiteRgb(design);
    Stock out = s;
    for (int k = 0; k < 3; ++k) {
        const float* m = s.exposure[k];
        // The row's own response to white is kept: Redscale's green and
        // blue rows are far below one on purpose.
        const float own = std::max(m[0] * made[0] + m[1] * made[1] + m[2] * made[2], 1e-6f);
        const float white = m[0] + m[1] + m[2];
        for (int j = 0; j < 3; ++j) out.exposure[k][j] = m[j] * lit[j] * white / own;
    }
    return out;
}

float lutAt(const Derived& t, int layer, float logH) {
    const float u = std::clamp((logH - t.lo) / (t.hi - t.lo), 0.0f, 1.0f);
    const float f = u * float(kLutSize - 1);
    const auto i0 = std::min(std::uint32_t(f), kLutSize - 2);
    const float w = f - float(i0);
    const float a = t.lut[i0 * 4 + std::size_t(layer)];
    const float b = t.lut[(i0 + 1) * 4 + std::size_t(layer)];
    return a + (b - a) * w;
}

std::array<float, 3> reference(const Stock& s, const Derived& t, const float rgb[3],
                               const float surround[3], float amount, float halation) {
    const float a[3] = {s.halation * halation, s.halation * halation * s.haloGreen, 0.0f};
    float d[3];
    for (int k = 0; k < 3; ++k) {
        const float* m = s.exposure[k];
        const float e = m[0] * rgb[0] + m[1] * rgb[1] + m[2] * rgb[2];
        const float b = m[0] * surround[0] + m[1] * surround[1] + m[2] * surround[2];
        const float lit = std::max((e + a[k] * b) / (1.0f + a[k]), 1e-6f);
        d[k] = lutAt(t, s.kind == Kind::Mono ? 0 : k,
                     std::log10(lit / kMidGrey) + s.midLogH);
    }
    if (s.kind == Kind::Mono) {
        d[1] = d[2] = d[0];
    } else {
        const float mean = (d[0] + d[1] + d[2]) / 3.0f;
        for (float& v : d) v += s.interimage * (v - mean);
    }
    std::array<float, 3> out{};
    for (int k = 0; k < 3; ++k) {
        float film;
        const int l = s.kind == Kind::Mono ? 0 : k;
        if (s.kind == Kind::Reversal) {
            const float up = std::max(d[k], 0.0f);
            film = kMidGrey * std::pow(10.0f, kReversalContrast * d[k] + t.scan[l] * up * up);
        } else {
            film = kMidGrey * std::max(std::pow(10.0f, t.scan[l] + d[k]) - 1.0f, 0.0f) /
                   (std::pow(10.0f, t.scan[l]) - 1.0f);
        }
        out[std::size_t(k)] = rgb[k] + (film - rgb[k]) * amount;
    }
    return out;
}

}  // namespace orion::pipe::film
