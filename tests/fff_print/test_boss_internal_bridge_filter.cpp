///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "boss/features/internal-bridge-filter/InternalBridgeFilterFeature.hpp"
#include "libslic3r/Layer.hpp"
#include "libslic3r/LayerRegion.hpp"
#include "libslic3r/Print.hpp"
#include "Slic3r/Biz/Algorithms/ExPolygon.hpp"

#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;
using Boss::InternalBridgeFilter;

namespace {

constexpr const char *filter_key  = "dont_filter_internal_bridges";
constexpr double      area_margin = 0.01;

double internal_bridge_area(TestMesh mesh, InternalBridgeFilter mode)
{
    TestConfig config;
    config.print.items.opt(filter_key).set(mode);
    // The overlap moves the fill boundary, which other branches change. Pin it so that the areas
    // depend only on the bridge filter.
    config.print.items.opt("infill_overlap").set(Domain::FloatOrPercentage{0.});
    Print print;
    init_and_process_print({mesh}, print, config);

    double area = 0.;
    for (const Layer *layer : print.get_object(0)->layers())
        for (const LayerRegion *layerm : layer->regions())
            for (const Surface &surface : layerm->fill_surfaces())
                if (surface.surface_type == stInternalBridge)
                    area += Biz::Algorithms::ExPolygon::area(surface.expolygon);
    return area * SCALING_FACTOR * SCALING_FACTOR;
}

} // namespace

TEST_CASE("dont_filter_internal_bridges defaults to Filter", "[boss][bridge]")
{
    TestConfig config;
    CHECK(config.print.items.opt(filter_key).get<InternalBridgeFilter>() == InternalBridgeFilter::Filter);
}

TEST_CASE("dont_filter_internal_bridges keeps each of its three values", "[boss][bridge]")
{
    for (const InternalBridgeFilter mode : {InternalBridgeFilter::Filter, InternalBridgeFilter::Limited, InternalBridgeFilter::NoFilter}) {
        TestConfig config;
        config.print.items.opt(filter_key).set(mode);
        CHECK(config.print.items.opt(filter_key).get<InternalBridgeFilter>() == mode);
    }
}

TEST_CASE("Filter keeps the internal bridges of today", "[boss][bridge]")
{
    // Filter must give the internal bridge areas of the code without this setting.
    CHECK(internal_bridge_area(TestMesh::slopy_cube, InternalBridgeFilter::Filter) == Catch::Approx(217.479).margin(area_margin));
    CHECK(internal_bridge_area(TestMesh::pyramid, InternalBridgeFilter::Filter) == Catch::Approx(68.8387).margin(area_margin));
    CHECK(internal_bridge_area(TestMesh::step, InternalBridgeFilter::Filter) == Catch::Approx(244.044).margin(area_margin));
}

TEST_CASE("Less internal bridge filtering makes more internal bridges", "[boss][bridge]")
{
    double filter_sum   = 0.;
    double limited_sum  = 0.;
    double nofilter_sum = 0.;
    for (const TestMesh mesh : {TestMesh::slopy_cube, TestMesh::pyramid, TestMesh::step}) {
        const double filter   = internal_bridge_area(mesh, InternalBridgeFilter::Filter);
        const double limited  = internal_bridge_area(mesh, InternalBridgeFilter::Limited);
        const double nofilter = internal_bridge_area(mesh, InternalBridgeFilter::NoFilter);
        CHECK(filter <= limited);
        CHECK(limited <= nofilter);
        filter_sum += filter;
        limited_sum += limited;
        nofilter_sum += nofilter;
    }
    CHECK(limited_sum > filter_sum);
    CHECK(nofilter_sum > filter_sum);
}
