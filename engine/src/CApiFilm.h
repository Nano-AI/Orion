/*  The C facade's film fields, read into the engine's Adjustments. Split out
 *  so a test can hold the conversion to its rules (tests_film.cpp).
 */

#pragma once

#include "orion/orion.h"
#include "pipe/Adjustments.h"

namespace orion::capi {

/// film_stock outside 0..count (a newer build's sidecar) is no film, not the
/// last stock; a non-finite slider reads as its default; the rest clamp.
void filmFromC(const OrionAdjustments& in, orion::pipe::Adjustments& out) noexcept;

}  // namespace orion::capi
