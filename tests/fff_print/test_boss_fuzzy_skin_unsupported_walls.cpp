///|/ Copyright (c) OrcaSlicer 2026 Rodrigo Faselli @RF47
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "Slic3r/Biz/Algorithms/BoundingBox.hpp"
#include "Slic3r/Biz/Algorithms/TriangleMesh.hpp"
#include "libslic3r/Arachne/utils/ExtrusionLine.hpp"
#include "libslic3r/ExtrusionEntityCollection.hpp"
#include "libslic3r/Layer.hpp"
#include "libslic3r/PerimeterGenerator.hpp"
#include "libslic3r/Print.hpp"
// Needs the declarations of the headers above.
#include "libslic3r/Feature/FuzzySkin/FuzzySkin.hpp"
#include "test_data.hpp"

using namespace Slic3r;
using Domain::PerimeterGeneratorType;
using Test::TestConfig;

namespace {

TestConfig fuzzy_skin_config(const PerimeterGeneratorType perimeter_generator)
{
    TestConfig config{1};
    config.print.items.opt("perimeter_generator").set(perimeter_generator);
    config.print.items.opt("layer_height").set(0.2);
    config.print.items.opt("first_layer_height").set(Domain::FloatOrPercentage{0.2});
    // One perimeter, so every perimeter point belongs to the fuzzy wall.
    config.print.items.opt("perimeters").set(1);
    config.print.items.opt("fuzzy_skin").set(Domain::FuzzySkinType::External);
    config.print.items.opt("fuzzy_skin_thickness").set(0.3);
    config.print.items.opt("fuzzy_skin_point_dist").set(0.8);
    return config;
}

const Layer& layer_at(const Print& print, const double print_z)
{
    for (const Layer* layer : print.objects().front()->layers()) {
        if (std::abs(layer->print_z - print_z) < 1e-4)
            return *layer;
    }
    FAIL("There is no layer at " << print_z);
    throw std::logic_error("unreachable");
}

// How far the points of the walls along one axis stray across it, over the middle 60% of the walls.
double wall_spread(const Layer& layer, const int along)
{
    const int across       = 1 - along;
    const BoundingBox bbox = get_extents(layer.lslices);
    const Point size       = bbox.max - bbox.min;
    const coord_t begin    = bbox.min[along] + size[along] / 5;
    const coord_t end      = bbox.max[along] - size[along] / 5;

    Points points;
    for (const LayerRegion* region : layer.regions())
        region->perimeters().collect_points(points);

    coord_t spread = 0;
    for (const bool low_side : {true, false}) {
        coord_t lowest  = bbox.max[across];
        coord_t highest = bbox.min[across];
        for (const Point& point : points) {
            const bool on_low_side = point[across] < bbox.min[across] + size[across] / 2;
            if (point[along] > begin && point[along] < end && on_low_side == low_side) {
                lowest  = std::min(lowest, point[across]);
                highest = std::max(highest, point[across]);
            }
        }
        spread = std::max(spread, highest - lowest);
    }
    return unscale<double>(spread);
}

} // namespace

// The mesh is a deck of 50 x 10 mm from z = 5 to z = 8 on two pillars, with a span of 40 mm between them.
TEST_CASE("Fuzzy skin leaves the walls of a bridge smooth", "[boss][surface]")
{
    const auto perimeter_generator =
        GENERATE(PerimeterGeneratorType::Classic, PerimeterGeneratorType::Arachne);
    CAPTURE(perimeter_generator);

    Print print;
    Test::init_and_process_print({Test::TestMesh::bridge}, print, fuzzy_skin_config(perimeter_generator));

    const Layer& bridge = layer_at(print, 5.2);
    CHECK(wall_spread(bridge, X) < 0.001);
    // The short walls stand on the pillars.
    CHECK(wall_spread(bridge, Y) > 0.1);

    // One layer up, the long walls rest on the deck.
    CHECK(wall_spread(layer_at(print, 5.6), X) > 0.1);
}

// Two blocks above each other in one object, with a gap from z = 3 to z = 5.
TEST_CASE("Fuzzy skin leaves the walls above an empty layer smooth", "[boss][surface]")
{
    const auto perimeter_generator =
        GENERATE(PerimeterGeneratorType::Classic, PerimeterGeneratorType::Arachne);
    CAPTURE(perimeter_generator);

    Domain::TriangleMesh mesh     = Biz::Algorithms::TriangleMesh::make_cube(20., 20., 3.);
    Domain::TriangleMesh floating = mesh;
    floating.translate(Domain::Vec3f(0.f, 0.f, 5.f));
    mesh.merge(floating);

    Print print;
    Test::init_and_process_print({mesh}, print, fuzzy_skin_config(perimeter_generator));

    CHECK(wall_spread(layer_at(print, 5.2), X) < 0.001);
    CHECK(wall_spread(layer_at(print, 5.6), X) > 0.1);
}

namespace {

// Applies fuzzy skin to the outline of a 20 mm square that starts at the origin.
Arachne::ExtrusionLine fuzzy_square(const Arachne::ExtrusionLine& square, const ExPolygon& supported)
{
    const TestConfig config = fuzzy_skin_config(PerimeterGeneratorType::Arachne);
    const auto full_config{std::make_shared<const Domain::FullConfigFDM>(config.get_full_config())};
    const Domain::ObjectSettings object_settings;
    const Domain::VolumeSettings volume_settings;
    PrintRegionConfigView region_config{
        full_config,
        Domain::PartialConfig{{object_settings}, full_config->hw_config()},
        {Domain::PartialConfig{{volume_settings}, full_config->hw_config()}}
    };
    region_config.finalize();
    return Feature::FuzzySkin::apply_fuzzy_skin(
        square, region_config, {}, 1, 0, true, 0.2, ExPolygons{supported}
    );
}

Arachne::ExtrusionLine make_square()
{
    const coord_t size = scaled<coord_t>(20.);
    Arachne::ExtrusionLine square(0, false, true);
    for (const Point& point : {Point{0, 0}, Point{size, 0}, Point{size, size}, Point{0, size}, Point{0, 0}})
        square.junctions.emplace_back(point, scaled<coord_t>(0.45), 0);
    return square;
}

ExPolygon make_rectangle(const double min_x, const double min_y, const double max_x, const double max_y)
{
    ExPolygon rectangle;
    rectangle.contour.points = {
        Point{scaled<coord_t>(min_x), scaled<coord_t>(min_y)},
        Point{scaled<coord_t>(max_x), scaled<coord_t>(min_y)},
        Point{scaled<coord_t>(max_x), scaled<coord_t>(max_y)},
        Point{scaled<coord_t>(min_x), scaled<coord_t>(max_y)}
    };
    return rectangle;
}

} // namespace

TEST_CASE("Fuzzy skin keeps a partly supported Arachne wall closed", "[boss][surface]")
{
    // The wall starts and ends in the supported half.
    const Arachne::ExtrusionLine square = make_square();
    const Arachne::ExtrusionLine fuzzy  = fuzzy_square(square, make_rectangle(-1., -1., 10., 21.));

    CHECK(fuzzy.size() > square.size());
    CHECK(fuzzy.front().p == fuzzy.back().p);
}

TEST_CASE("Fuzzy skin leaves a short supported piece of a wall straight", "[boss][surface]")
{
    // Only the corner at 20, 20 is supported, with 0.5 mm of wall on each side.
    const Arachne::ExtrusionLine square = make_square();
    const Arachne::ExtrusionLine fuzzy  = fuzzy_square(square, make_rectangle(19.5, 19.5, 21., 21.));

    CHECK(fuzzy.getLength() == square.getLength());
}
