///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/ Copyright (c) CuraEngine 2025 Erwan Mathieu @wawanbreton
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#pragma once

#include "libslic3r/Polyline.hpp"
#include "libslic3r/libslic3r.h"

namespace Slic3r::Boss {

// Orders parallel bridge lines in two passes: every other row first, then the rows
// between them, so that no line prints right after its neighbour (a bridge of two or
// three rows cannot avoid one such step). Lines less than half a spacing apart across
// the bridge form one row and stay together. Each pass goes back and forth to keep the
// travel between the lines short.
Polylines interlace_bridge_lines(Polylines lines, coord_t spacing);

} // namespace Slic3r::Boss
