// Compiles only when BOSS_FEATURES_DIR points at
// src/boss/include/boss/test-fixtures. Proves the call sites of the
// bridge_surface and bridge_fill registries reach a generator-discovered
// feature through a real, processed Print.
#include <algorithm>

#include <catch2/catch_test_macros.hpp>

#include "libslic3r/Fill/Fill.hpp"
#include "libslic3r/Layer.hpp"
#include "libslic3r/LayerRegion.hpp"
#include "libslic3r/Print.hpp"
#include "libslic3r/Surface.hpp"
#include "Slic3r/Biz/Algorithms/ExPolygon.hpp"
#include "Slic3r/Biz/GCodeReader/GCodeReader.hpp"

#include "boss_bridge_test_utils.hpp"
#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;
using Biz::GCodeReader::GCodeReader;

namespace {

// Internal bridges form under top solid layers, so only external bridges are measured
// without them.
double surface_area(TestMesh mesh, SurfaceType type, const char *switch_key, bool on)
{
    TestConfig config;
    if (type == stBottomBridge)
        config.print.items.opt("top_solid_layers").set(0);
    config.print.items.opt(switch_key).set(on);
    Print print;
    init_and_process_print({mesh}, print, config);

    double area = 0.;
    for (const Layer *layer : print.get_object(0)->layers())
        for (const LayerRegion *layerm : layer->regions())
            for (const Surface &surface : layerm->fill_surfaces())
                if (surface.surface_type == type)
                    area += Biz::Algorithms::ExPolygon::area(surface.expolygon);
    return area * SCALING_FACTOR * SCALING_FACTOR;
}

TestConfig bridge_fill_config(bool reverse, bool unlinked_lines)
{
    TestConfig config;
    config.print.items.opt("top_solid_layers").set(0);
    config.print.items.opt("boss_test_bridge_fill_lines").set(unlinked_lines);
    config.print.items.opt("boss_test_bridge_fill_reverse").set(reverse);
    // With a Rectilinear top pattern the default bridge pattern is Rectilinear, whose lines
    // G-code generation sorts for travel.
    if (! unlinked_lines)
        config.print.items.opt("top_fill_pattern").set(Domain::InfillPattern::ipRectilinear);
    return config;
}

// Bridge infill polylines in bed coordinates, as in the G-code.
Domain::Polylines bridge_lines_on_bed(bool unlinked_lines)
{
    Print print;
    init_and_process_print({TestMesh::bridge}, print, bridge_fill_config(false, unlinked_lines));
    Domain::Polylines lines = bridge_infill_polylines(print);
    const Domain::Point shift = print.get_object(0)->instances().front().shift();
    for (Domain::Polyline &line : lines)
        for (Domain::Point &point : line.points)
            point += shift;
    return lines;
}

// The extruding moves of the bridge infill in the order of the G-code.
std::vector<Linef> bridge_gcode_moves(bool reverse, bool unlinked_lines)
{
    std::vector<Linef> moves;
    bool               in_bridge = false;
    GCodeReader        parser;
    parser.parse_buffer(Slic3r::Test::slice({TestMesh::bridge}, bridge_fill_config(reverse, unlinked_lines)),
                        [&moves, &in_bridge](GCodeReader &self, const GCodeReader::GCodeLine &line) {
                            if (line.raw().rfind(";TYPE:", 0) == 0)
                                in_bridge = line.raw() == ";TYPE:Bridge infill";
                            else if (in_bridge && line.extruding(self) && line.dist_XY(self) > 0.f)
                                moves.emplace_back(Vec2d(self.x(), self.y()), Vec2d(line.new_X(self), line.new_Y(self)));
                        });
    return moves;
}

} // namespace

TEST_CASE("expand_external_bridges reaches the external bridges", "[boss][bridge][fixture]")
{
    CHECK(surface_area(TestMesh::bridge, stBottomBridge, "boss_test_bridge_surface_grow", true) >
          surface_area(TestMesh::bridge, stBottomBridge, "boss_test_bridge_surface_grow", false) + 1.);
}

TEST_CASE("internal_bridge_filter reaches bridge_over_infill", "[boss][bridge][fixture]")
{
    CHECK(surface_area(TestMesh::step, stInternalBridge, "boss_test_bridge_surface_no_filter", true) >
          surface_area(TestMesh::step, stInternalBridge, "boss_test_bridge_surface_no_filter", false) + 1.);
}

TEST_CASE("bridge_pattern reaches group_fills", "[boss][bridge][fixture]")
{
    TestConfig config;
    config.print.items.opt("top_solid_layers").set(0);
    config.print.items.opt("boss_test_bridge_fill_lines").set(true);
    Print print;
    init_and_process_print({TestMesh::bridge}, print, config);

    bool found_bridge = false;
    for (const Layer *layer : print.get_object(0)->layers())
        for (const SurfaceFill &fill : group_fills(*layer))
            if (fill.surface.surface_type == stBottomBridge) {
                found_bridge = true;
                CHECK(fill.params.pattern == Domain::InfillPattern::ipMonotonicLines);
            }
    REQUIRE(found_bridge);
}

namespace {

// The order the fixture gives: the even segments first, then the odd ones.
Domain::Polylines two_pass_segments(const Domain::Polylines &lines)
{
    Domain::Polylines segments;
    for (const Domain::Polyline &line : lines)
        for (size_t i = 1; i < line.points.size(); ++i)
            segments.emplace_back(Domain::Polyline{line.points[i - 1], line.points[i]});
    Domain::Polylines ordered;
    for (size_t first : {size_t(0), size_t(1)})
        for (size_t i = first; i < segments.size(); i += 2)
            ordered.push_back(segments[i]);
    return ordered;
}

// The G-code moves match the expected segments one to one, in order and direction (G-code
// coordinates are rounded to 0.001 mm).
void check_gcode_order(const std::vector<Linef> &moves, const Domain::Polylines &expected)
{
    REQUIRE(moves.size() == expected.size());
    for (size_t i = 0; i < moves.size(); ++i) {
        CHECK((moves[i].a - unscaled(expected[i].first_point())).norm() < 0.01);
        CHECK((moves[i].b - unscaled(expected[i].last_point())).norm() < 0.01);
    }
}

} // namespace

TEST_CASE("order_bridge_lines reaches the G-code", "[boss][bridge][fixture]")
{
    const Domain::Polylines forward = bridge_lines_on_bed(true);
    REQUIRE(forward.size() > 1);
    check_gcode_order(bridge_gcode_moves(true, true), two_pass_segments(forward));
}

TEST_CASE("order_bridge_lines keeps its order with a sortable bridge pattern", "[boss][bridge][fixture]")
{
    // A Rectilinear bridge lets G-code generation sort the lines for travel; a reordered
    // bridge must keep the order the feature gave it.
    const Domain::Polylines forward = bridge_lines_on_bed(false);
    REQUIRE(! forward.empty());
    check_gcode_order(bridge_gcode_moves(true, false), two_pass_segments(forward));
}
