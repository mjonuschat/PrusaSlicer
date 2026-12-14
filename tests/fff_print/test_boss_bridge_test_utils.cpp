///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include <algorithm>
#include <limits>

#include <catch2/catch_test_macros.hpp>

#include "boss_bridge_test_utils.hpp"
#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;

TEST_CASE("The roof of a closed slot prints as bridge infill that spans the whole slot", "[boss][bridge]")
{
    constexpr double slot_length = 20.;
    constexpr double slot_width  = 6.;

    TestConfig config;
    Print      print;
    init_and_process_print({closed_slot_mesh(slot_length, slot_width, 2., 3., 1.2)}, print, config);

    const Domain::Polylines polylines = bridge_infill_polylines(print);
    REQUIRE(!polylines.empty());

    double min_x = std::numeric_limits<double>::max();
    double min_y = min_x;
    double max_x = std::numeric_limits<double>::lowest();
    double max_y = max_x;
    for (const Domain::Polyline &polyline : polylines)
        for (const Domain::Point &point : polyline.points) {
            min_x = std::min(min_x, unscale<double>(point.x()));
            max_x = std::max(max_x, unscale<double>(point.x()));
            min_y = std::min(min_y, unscale<double>(point.y()));
            max_y = std::max(max_y, unscale<double>(point.y()));
        }

    CHECK(max_x - min_x >= slot_length);
    CHECK(max_y - min_y >= slot_width);
}
