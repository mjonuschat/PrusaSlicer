///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "Slic3r/Biz/GCodeReader/GCodeReader.hpp"

#include "boss_bridge_test_utils.hpp"
#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;
using Biz::GCodeReader::GCodeReader;

namespace {

TestConfig bridge_config(bool interlace)
{
    TestConfig config;
    config.print.items.opt("top_solid_layers").set(0);
    config.print.items.opt("bridge_interlace_lines").set(interlace);
    return config;
}

// The crossing lines of the bridge infill in print order: extruding moves longer than 3 mm
// while the G-code type is "Bridge infill".
std::vector<Linef> bridge_moves(const std::string &gcode)
{
    std::vector<Linef> moves;
    bool               in_bridge = false;
    GCodeReader        parser;
    parser.parse_buffer(gcode, [&moves, &in_bridge](GCodeReader &self, const GCodeReader::GCodeLine &line) {
        if (line.raw().rfind(";TYPE:", 0) == 0)
            in_bridge = line.raw() == ";TYPE:Bridge infill";
        else if (in_bridge && line.extruding(self) && line.dist_XY(self) > 3.f)
            moves.emplace_back(Vec2d(self.x(), self.y()), Vec2d(line.new_X(self), line.new_Y(self)));
    });
    return moves;
}

// Start positions of the rows: a position more than half a spacing from the first position of
// the current row starts a new row.
std::vector<double> row_starts_of(std::vector<double> positions, double spacing)
{
    std::sort(positions.begin(), positions.end());
    std::vector<double> row_starts;
    for (double p : positions)
        if (row_starts.empty() || p - row_starts.back() > 0.5 * spacing)
            row_starts.push_back(p);
    return row_starts;
}

struct RowSteps
{
    int neighbours = 0; // consecutive moves in rows next to each other
    int others     = 0; // consecutive moves in the same row or further apart
};

// Counts how the consecutive crossing moves step from row to row.
RowSteps row_steps(const std::vector<Linef> &moves, double spacing)
{
    size_t longest = 0;
    for (size_t i = 1; i < moves.size(); ++i)
        if ((moves[i].b - moves[i].a).norm() > (moves[longest].b - moves[longest].a).norm())
            longest = i;
    const Vec2d along  = (moves[longest].b - moves[longest].a).normalized();
    const Vec2d across = Vec2d(-along.y(), along.x());

    std::vector<double> position;
    for (const Linef &move : moves)
        position.push_back(move.a.dot(across));

    const std::vector<double> row_starts = row_starts_of(position, spacing);
    const auto row_of = [&row_starts](double p) {
        return int(std::upper_bound(row_starts.begin(), row_starts.end(), p) - row_starts.begin()) - 1;
    };

    RowSteps steps;
    for (size_t i = 1; i < moves.size(); ++i) {
        if (std::abs(row_of(position[i]) - row_of(position[i - 1])) == 1 &&
            std::abs(position[i] - position[i - 1]) < 1.5 * spacing)
            ++steps.neighbours;
        else
            ++steps.others;
    }
    return steps;
}

double bridge_spacing(const TestConfig &config)
{
    Print print;
    init_and_process_print({TestMesh::bridge}, print, config);
    return print.get_object(0)->layers().front()->get_region(0)->bridging_flow(FlowRole::frSolidInfill).spacing();
}

} // namespace

TEST_CASE("bridge_interlace_lines defaults to off", "[boss][bridge]")
{
    TestConfig config;
    CHECK(config.print.items.opt("bridge_interlace_lines").get<bool>() == false);
}

TEST_CASE("With interlace off the bridge stays one linked serpentine", "[boss][bridge]")
{
    const TestConfig config = bridge_config(false);
    Print print;
    init_and_process_print({TestMesh::bridge}, print, config);
    CHECK(bridge_infill_polylines(print).size() == 1);

    const std::vector<Linef> moves = bridge_moves(Slic3r::Test::slice({TestMesh::bridge}, config));
    REQUIRE(moves.size() >= 4);
    const RowSteps steps = row_steps(moves, bridge_spacing(config));
    CHECK(steps.others == 0);
}

TEST_CASE("Interlaced bridge lines never print next to their neighbour", "[boss][bridge]")
{
    const TestConfig         config = bridge_config(true);
    const std::vector<Linef> moves  = bridge_moves(Slic3r::Test::slice({TestMesh::bridge}, config));
    REQUIRE(moves.size() >= 4);
    CHECK(row_steps(moves, bridge_spacing(config)).neighbours == 0);
}

TEST_CASE("Interlacing also applies with a Rectilinear top pattern", "[boss][bridge]")
{
    TestConfig config = bridge_config(true);
    config.print.items.opt("top_fill_pattern").set(Domain::InfillPattern::ipRectilinear);
    const std::vector<Linef> moves = bridge_moves(Slic3r::Test::slice({TestMesh::bridge}, config));
    REQUIRE(moves.size() >= 4);
    CHECK(row_steps(moves, bridge_spacing(config)).neighbours == 0);
}
