/*  The film stocks' names and grain, for the Film tab's picker. Split from
 *  CApi.cpp for its length. Static data only: nothing here can throw.
 */

#include "orion/orion.h"

#include "pipe/FilmStocks.h"

namespace {
const orion::pipe::film::Stock* stockAt(int32_t stock) {
    return orion::pipe::film::stock(static_cast<int>(stock));
}
}  // namespace

int32_t orion_film_stock_count(void) {
    return orion::pipe::film::kStockCount;
}

const char* orion_film_stock_name(int32_t stock) {
    const auto* s = stockAt(stock);
    return s ? s->name : "";
}

OrionStatus orion_film_stock_grain(int32_t stock, float* amount, float* size) {
    const auto* s = stockAt(stock);
    if (!s || !amount || !size) return ORION_ERR_BAD_ARG;
    *amount = s->grainAmount;
    *size = s->grainSize;
    return ORION_OK;
}
