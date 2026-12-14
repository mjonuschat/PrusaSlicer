///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#pragma once

#include "libslic3r/ExPolygon.hpp"
#include "libslic3r/Surface.hpp"
#include "libslic3r/libslic3r.h"

namespace Slic3r::Boss {

// Grows each bridge surface by amount into the band between fill_area and the
// inner edge of the external perimeter. The bridges keep all of their original
// area. An amount of 0 or less returns the bridges unchanged.
Surfaces expand_bridges_into_perimeters(const Surfaces &bridges, coord_t amount,
                                        const ExPolygons &fill_area,
                                        const ExPolygons &inner_edge_of_external_perimeter);

} // namespace Slic3r::Boss
