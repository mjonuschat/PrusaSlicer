///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "libslic3r/ClipperUtils.hpp"
#include "libslic3r/ExPolygon.hpp"
#include "libslic3r/Surface.hpp"
#include "libslic3r/boss/bridge/anchor_overlap/BridgeAnchorOverlap.hpp"
#include "Slic3r/Biz/Algorithms/ExPolygon.hpp"

using namespace Slic3r;
using namespace Slic3r::Biz;

namespace {

Polygon rectangle(double x0, double y0, double x1, double y1)
{
    return Polygon{Point{scaled<coord_t>(x0), scaled<coord_t>(y0)}, Point{scaled<coord_t>(x1), scaled<coord_t>(y0)},
                   Point{scaled<coord_t>(x1), scaled<coord_t>(y1)}, Point{scaled<coord_t>(x0), scaled<coord_t>(y1)}};
}

ExPolygon rectangle_with_hole(const Polygon &outer, Polygon hole)
{
    hole.reverse();
    return ExPolygon(outer, hole);
}

double area_mm2(const ExPolygons &expolygons) { return Algorithms::ExPolygon::area(expolygons) * SCALING_FACTOR * SCALING_FACTOR; }

Surface bridge(const Polygon &contour)
{
    Surface surface(stBottomBridge, ExPolygon(contour));
    surface.bridge_angle = 1.;
    surface.thickness    = 0.2;
    return surface;
}

const ExPolygons fill_area{ExPolygon(rectangle(0., 0., 20., 6.))};
const coord_t    growth = scaled<coord_t>(0.4);
const ExPolygons inner_edge{ExPolygon(rectangle(-1., -1., 21., 7.))};

} // namespace

TEST_CASE("Expansion by 0 returns the bridges unchanged", "[boss][bridge]")
{
    const Surfaces in{bridge(rectangle(0., 0., 20., 6.))};
    const Surfaces out = Boss::expand_bridges_into_perimeters(in, 0, fill_area, inner_edge);

    REQUIRE(out.size() == in.size());
    CHECK(area_mm2(diff_ex(to_expolygons(in), to_expolygons(out))) < 1e-6);
    CHECK(area_mm2(diff_ex(to_expolygons(out), to_expolygons(in))) < 1e-6);
    CHECK(out.front().bridge_angle == 1.);
    CHECK(out.front().surface_type == stBottomBridge);
}

TEST_CASE("Expansion keeps the original bridge area", "[boss][bridge]")
{
    const Surfaces in{bridge(rectangle(0., 0., 20., 6.))};
    const Surfaces out = Boss::expand_bridges_into_perimeters(in, growth, fill_area, inner_edge);

    CHECK(area_mm2(diff_ex(to_expolygons(in), to_expolygons(out))) < 1e-6);
    for (const Surface &surface : out) {
        CHECK(surface.bridge_angle == 1.);
        CHECK(surface.thickness == 0.2);
    }
}

TEST_CASE("Added area stays in the perimeter band", "[boss][bridge]")
{
    const Surfaces   in{bridge(rectangle(0., 0., 20., 6.))};
    const Surfaces   out   = Boss::expand_bridges_into_perimeters(in, growth, fill_area, inner_edge);
    const ExPolygons added = diff_ex(to_expolygons(out), to_expolygons(in));

    CHECK(area_mm2(intersection_ex(added, fill_area)) < 1e-3);
    CHECK(area_mm2(diff_ex(added, inner_edge)) < 1e-3);
    CHECK(area_mm2(added) == Catch::Approx((2. * 20. + 2. * 6.) * 0.4).epsilon(0.1));
}

TEST_CASE("The grown bridge is one piece without holes", "[boss][bridge]")
{
    // The bridge edge stops a few micrometres short of the fill area edge, as in a real slice.
    const Surfaces in{bridge(rectangle(0.002, 0.002, 19.998, 5.998))};
    const Surfaces out = Boss::expand_bridges_into_perimeters(in, growth, fill_area, inner_edge);

    REQUIRE(out.size() == 1);
    CHECK(out.front().expolygon.holes.empty());
}

TEST_CASE("No bridge piece appears beyond a strip of other infill", "[boss][bridge]")
{
    // A 0.2 mm strip of other infill lies between the bridge and the perimeter band. The growth of
    // 0.4 mm reaches past the strip, but a piece there would not touch the bridge.
    const Surfaces in{bridge(rectangle(0.2, 0.2, 19.8, 5.8))};
    const Surfaces out = Boss::expand_bridges_into_perimeters(in, growth, fill_area, inner_edge);

    REQUIRE(out.size() == 1);
    CHECK(area_mm2(diff_ex(to_expolygons(out), to_expolygons(in))) < 1e-6);
}

TEST_CASE("Growth stops at the inner edge of the external perimeter", "[boss][bridge]")
{
    const Surfaces in{bridge(rectangle(0., 0., 20., 6.))};
    const Surfaces out = Boss::expand_bridges_into_perimeters(in, scaled<coord_t>(5.), fill_area, inner_edge);

    CHECK(area_mm2(diff_ex(to_expolygons(out), inner_edge)) < 1e-3);
    CHECK(area_mm2(diff_ex(to_expolygons(out), to_expolygons(in))) > 0.);
}

TEST_CASE("Two close bridges and a part with a hole stay in the band", "[boss][bridge]")
{
    const Polygon    inner_hole = rectangle(9., 2., 11., 4.);
    const ExPolygons fill{rectangle_with_hole(rectangle(0., 0., 20., 6.), rectangle(8., 1., 12., 5.))};
    const ExPolygons edge{rectangle_with_hole(rectangle(-1., -1., 21., 7.), inner_hole)};
    const Surfaces   in{bridge(rectangle(0., 0., 8., 6.)), bridge(rectangle(12.5, 0., 20., 6.))};

    const Surfaces   out     = Boss::expand_bridges_into_perimeters(in, growth, fill, edge);
    const ExPolygons band    = diff_ex(edge, fill);
    const ExPolygons allowed = union_ex(to_expolygons(in), band);

    CHECK(area_mm2(diff_ex(union_ex(to_expolygons(out)), allowed)) < 1e-3);
    CHECK(area_mm2(intersection_ex(union_ex(to_expolygons(out)), ExPolygons{ExPolygon(inner_hole)})) < 1e-3);
    CHECK(area_mm2(diff_ex(to_expolygons(out), to_expolygons(in))) > 0.);
}
