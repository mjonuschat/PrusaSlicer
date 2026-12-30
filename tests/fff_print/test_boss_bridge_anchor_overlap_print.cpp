///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/

#include <catch2/catch_test_macros.hpp>

#include "boss_bridge_test_utils.hpp"
#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;

namespace {

struct BridgeResult
{
    Domain::Polylines polylines;
    double            line_length     = 0.;
    double            perimeter_width = 0.;
};

// Mean length of the straight runs of bridge infill that cross the slot. Consecutive
// segments in the same direction form one run, because a polyline can have extra
// points along a straight line. The short links that join the lines along the slot
// edge are left out. Each run grows at both ends, so a growth of the bridge by d
// makes this value grow by 2 x d.
double mean_bridge_line_length(const Domain::Polylines &polylines)
{
    constexpr double min_crossing_length = 3.;
    double           sum                 = 0.;
    size_t           count               = 0;
    const auto       add_run             = [&](double length) {
        if (length > min_crossing_length) {
            sum += length;
            ++count;
        }
    };
    for (const Domain::Polyline &polyline : polylines) {
        double run = 0.;
        Vec2d  run_direction{0., 0.};
        for (size_t i = 1; i < polyline.points.size(); ++i) {
            const Vec2d  segment = (polyline.points[i] - polyline.points[i - 1]).cast<double>();
            const double length  = segment.norm();
            if (length == 0.)
                continue;
            const Vec2d direction = segment / length;
            if (run > 0. && direction.dot(run_direction) < 0.9999) {
                add_run(unscale<double>(run));
                run = 0.;
            }
            if (run == 0.)
                run_direction = direction;
            run += length;
        }
        add_run(unscale<double>(run));
    }
    REQUIRE(count > 0);
    return sum / double(count);
}

BridgeResult slice_slot(double overlap_percent, int perimeters = 2,
                        Domain::PerimeterGeneratorType generator = Domain::PerimeterGeneratorType::Classic)
{
    TestConfig config;
    config.print.items.opt("perimeters").set(perimeters);
    config.print.items.opt("top_solid_layers").set(0);
    config.print.items.opt("perimeter_generator").set(generator);
    config.print.items.opt("bridge_anchor_overlap").set(Domain::Percentage{overlap_percent});

    Print print;
    init_and_process_print({closed_slot_mesh(20., 6., 2., 0.9, 1.2)}, print, config);

    BridgeResult result;
    result.polylines       = bridge_infill_polylines(print);
    result.perimeter_width = print.get_object(0)->layers().back()->get_region(0)->flow(frPerimeter).width();
    result.line_length     = mean_bridge_line_length(result.polylines);
    return result;
}

bool same_polylines(const Domain::Polylines &a, const Domain::Polylines &b)
{
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (a[i].points != b[i].points)
            return false;
    return true;
}

} // namespace

TEST_CASE("Bridge anchor overlap of 50% extends the bridge by about one perimeter width", "[boss][bridge]")
{
    const BridgeResult base     = slice_slot(0.);
    const BridgeResult extended = slice_slot(50.);
    const double       w        = base.perimeter_width;

    REQUIRE(!base.polylines.empty());
    const double growth = extended.line_length - base.line_length;
    CHECK(growth >= 0.7 * w);
    CHECK(growth <= 1.3 * w);
}

TEST_CASE("Bridge anchor overlap is capped at one perimeter width", "[boss][bridge]")
{
    const BridgeResult base   = slice_slot(0.);
    const double       w      = base.perimeter_width;
    const double       at_100 = slice_slot(100.).line_length - base.line_length;
    const double       at_max = slice_slot(1000.).line_length - base.line_length;

    CHECK(at_100 > 1.4 * w);
    CHECK(at_max <= at_100 + 0.05);
}

TEST_CASE("Bridge anchor overlap works with Arachne perimeters", "[boss][bridge]")
{
    const BridgeResult base     = slice_slot(0., 2, Domain::PerimeterGeneratorType::Arachne);
    const BridgeResult extended = slice_slot(50., 2, Domain::PerimeterGeneratorType::Arachne);

    REQUIRE(!base.polylines.empty());
    CHECK(extended.line_length - base.line_length > 0.5 * base.perimeter_width);
}

TEST_CASE("Bridge anchor overlap has no effect with one perimeter", "[boss][bridge]")
{
    CHECK(same_polylines(slice_slot(100., 1).polylines, slice_slot(0., 1).polylines));
}

TEST_CASE("Bridge anchor overlap has no effect with zero perimeters", "[boss][bridge]")
{
    CHECK(same_polylines(slice_slot(100., 0).polylines, slice_slot(0., 0).polylines));
}
