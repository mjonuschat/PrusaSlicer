///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "libslic3r/Layer.hpp"
#include "libslic3r/LayerRegion.hpp"
#include "libslic3r/Print.hpp"
#include "Slic3r/Biz/Algorithms/ExPolygon.hpp"

#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;
using Domain::FloatOrPercentage;
using Domain::Percentage;

namespace {

const LayerRegion *test_layer_region(const Print &print) { return print.get_object(0)->layers()[10]->get_region(0); }

double fill_area_mm2(const Print &print)
{
    return Biz::Algorithms::ExPolygon::area(test_layer_region(print)->fill_expolygons()) * SCALING_FACTOR * SCALING_FACTOR;
}

double sliced_fill_area(const FloatOrPercentage &infill_overlap, int perimeters = 2,
                        Domain::PerimeterGeneratorType generator = Domain::PerimeterGeneratorType::Arachne)
{
    TestConfig config;
    config.print.items.opt("perimeters").set(perimeters);
    config.print.items.opt("perimeter_generator").set(generator);
    config.print.items.opt("infill_overlap").set(infill_overlap);
    Print print;
    init_and_process_print({TestMesh::cube_20x20x20}, print, config);
    return fill_area_mm2(print);
}

FloatOrPercentage region_value(const TestConfig &config, const std::string &key)
{
    Print print;
    init_and_process_print({TestMesh::cube_20x20x20}, print, config);
    return test_layer_region(print)->region().config().get<std::vector<FloatOrPercentage>>(key).at(0);
}

} // namespace

TEST_CASE("infill_overlap widens the fill area when the perimeter width is automatic", "[boss][config]")
{
    CHECK(sliced_fill_area(FloatOrPercentage{Percentage{25.}}) > sliced_fill_area(FloatOrPercentage{0.}) + 1.);
}

TEST_CASE("infill_overlap has no effect without perimeters", "[boss][config]")
{
    for (const auto generator : {Domain::PerimeterGeneratorType::Arachne, Domain::PerimeterGeneratorType::Classic})
        CHECK(sliced_fill_area(FloatOrPercentage{Percentage{25.}}, 0, generator) ==
              Catch::Approx(sliced_fill_area(FloatOrPercentage{0.}, 0, generator)));
}

TEST_CASE("A percentage of an automatic width resolves against the automatic width", "[boss][config]")
{
    // The automatic infill width is 1.125 x the 0.4 mm nozzle = 0.45 mm.
    TestConfig config;
    const FloatOrPercentage anchor = region_value(config, "infill_anchor");

    REQUIRE_FALSE(anchor.is_percentage());
    CHECK(anchor.get_abs_value(1.) == Catch::Approx(6. * 0.45));
}

TEST_CASE("A percentage of an automatic width falls back to extrusion_width", "[boss][config]")
{
    TestConfig config;
    config.print.items.opt("extrusion_width").set(FloatOrPercentage{0.6});
    const FloatOrPercentage overlap = region_value(config, "infill_overlap");

    REQUIRE_FALSE(overlap.is_percentage());
    CHECK(overlap.get_abs_value(1.) == Catch::Approx(0.25 * 0.6));
}

TEST_CASE("A percentage of an explicit width resolves against that width", "[boss][config]")
{
    TestConfig config;
    config.print.items.opt("perimeter_extrusion_width").set(FloatOrPercentage{0.5});
    const FloatOrPercentage overlap = region_value(config, "infill_overlap");

    REQUIRE_FALSE(overlap.is_percentage());
    CHECK(overlap.get_abs_value(1.) == Catch::Approx(0.125));
}

TEST_CASE("support_material_xy_spacing resolves against the automatic external perimeter width", "[boss][config]")
{
    TestConfig config;
    Print      print;
    init_and_process_print({TestMesh::cube_20x20x20}, print, config);
    const auto spacing = print.get_object(0)->config().get<FloatOrPercentage>("support_material_xy_spacing");

    REQUIRE_FALSE(spacing.is_percentage());
    CHECK(spacing.get_abs_value(1.) == Catch::Approx(0.5 * 0.45));
}
