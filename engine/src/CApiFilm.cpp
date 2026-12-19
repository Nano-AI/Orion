/*  The film stocks' names, categories, grain, glow and fog, for the Film tab's picker,
 *  and the film fields' conversion. Split from
 *  CApi.cpp for its length. Static data only: nothing here can throw.
 */

#include "CApiFilm.h"

#include "pipe/FilmStocks.h"

#include <algorithm>
#include <cmath>

namespace {
const orion::pipe::film::Stock* stockAt(int32_t stock) {
    return orion::pipe::film::stock(static_cast<int>(stock));
}
}  // namespace

void orion::capi::filmFromC(const OrionAdjustments& in, orion::pipe::Adjustments& out) noexcept {
    out.filmStock = (in.film_stock >= 0 && in.film_stock <= orion::pipe::film::kStockCount) ? in.film_stock : 0;
    // std::clamp passes a NaN through.
    const auto finite = [](float v, float lo, float hi, float fallback) {
        return std::isfinite(v) ? std::clamp(v, lo, hi) : fallback;
    };
    out.filmAmount = finite(in.film_amount, 0.0f, 1.0f, 1.0f);
    out.filmHalation = finite(in.film_halation, 0.0f, 3.0f, 1.0f);
    out.filmGlow = finite(in.film_glow, 0.0f, 1.0f, 0.0f);
    out.filmFog = finite(in.film_fog, 0.0f, 1.0f, 0.0f);
    out.filmBalance = in.film_balance != 0 ? 1 : 0;
    out.filmGrainMode = in.film_grain_mode == 1 ? 1 : 0;
}

int32_t orion_film_stock_count(void) {
    return orion::pipe::film::kStockCount;
}

const char* orion_film_stock_name(int32_t stock) {
    const auto* s = stockAt(stock);
    return s ? s->name : "";
}

const char* orion_film_stock_category(int32_t stock) {
    const auto* s = stockAt(stock);
    return s && s->category ? s->category : "";
}

OrionStatus orion_film_stock_grain(int32_t stock, float* amount, float* size) {
    const auto* s = stockAt(stock);
    if (!s || !amount || !size) return ORION_ERR_BAD_ARG;
    *amount = s->grainAmount;
    *size = s->grainSize;
    return ORION_OK;
}

OrionStatus orion_film_stock_glow_fog(int32_t stock, float* glow, float* fog) {
    const auto* s = stockAt(stock);
    if (!s || !glow || !fog) return ORION_ERR_BAD_ARG;
    *glow = s->glow;
    *fog = s->fog;
    return ORION_OK;
}
