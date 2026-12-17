///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "libslic3r/Polyline.hpp"
#include "libslic3r/boss/bridge/interlace/BridgeInterlace.hpp"

using namespace Slic3r;

namespace {

const coord_t spacing = scaled<coord_t>(0.45);

Polyline horizontal_line(double x0, double x1, int row)
{
    return Polyline{Point{scaled<coord_t>(x0), coord_t(row) * spacing}, Point{scaled<coord_t>(x1), coord_t(row) * spacing}};
}

Polylines shuffled_rows(int count)
{
    Polylines lines;
    for (int row = 0; row < count; ++row)
        lines.push_back(horizontal_line(0., 20., (row * 7) % count));
    return lines;
}

// Rows with the anchored rule: sorted by Y, a line more than half a spacing from the
// first line of the current row starts a new row.
std::map<coord_t, int> rows_by_y(const Polylines &lines)
{
    std::vector<coord_t> ys;
    for (const Polyline &line : lines)
        ys.push_back(line.points.front().y());
    std::sort(ys.begin(), ys.end());
    std::map<coord_t, int> rows;
    int     row       = -1;
    coord_t row_start = 0;
    for (coord_t y : ys) {
        if (row < 0 || y - row_start > spacing / 2) {
            ++row;
            row_start = y;
        }
        rows[y] = row;
    }
    return rows;
}

using Segment = std::pair<std::pair<coord_t, coord_t>, std::pair<coord_t, coord_t>>;

int neighbour_steps(const Polylines &out, const std::map<coord_t, int> &rows)
{
    int steps = 0;
    for (size_t i = 1; i < out.size(); ++i)
        if (std::abs(rows.at(out[i].points.front().y()) - rows.at(out[i - 1].points.front().y())) == 1)
            ++steps;
    return steps;
}

std::set<Segment> as_segments(const Polylines &lines)
{
    std::set<Segment> out;
    for (const Polyline &line : lines) {
        std::pair<coord_t, coord_t> a{line.points.front().x(), line.points.front().y()};
        std::pair<coord_t, coord_t> b{line.points.back().x(), line.points.back().y()};
        if (b < a)
            std::swap(a, b);
        out.emplace(a, b);
    }
    return out;
}

} // namespace

TEST_CASE("Interlacing keeps every line exactly once", "[boss][bridge]")
{
    const Polylines in  = shuffled_rows(10);
    const Polylines out = Boss::interlace_bridge_lines(in, spacing);

    REQUIRE(out.size() == in.size());
    CHECK(as_segments(out) == as_segments(in));
}

TEST_CASE("No two neighbouring lines print one after the other", "[boss][bridge]")
{
    const Polylines              out  = Boss::interlace_bridge_lines(shuffled_rows(10), spacing);
    const std::map<coord_t, int> rows = rows_by_y(out);

    CHECK(neighbour_steps(out, rows) == 0);
}

TEST_CASE("A bridge of four lines has no neighbour steps either", "[boss][bridge]")
{
    const Polylines              out  = Boss::interlace_bridge_lines(shuffled_rows(4), spacing);
    const std::map<coord_t, int> rows = rows_by_y(out);
    CHECK(neighbour_steps(out, rows) == 0);
}

TEST_CASE("A split row prints its pieces in the direction of the row", "[boss][bridge]")
{
    Polylines in;
    for (int row = 0; row < 8; ++row)
        if (row >= 2 && row <= 5) {
            in.push_back(horizontal_line(0., 8., row));
            in.push_back(horizontal_line(12., 20., row));
        } else
            in.push_back(horizontal_line(0., 20., row));

    // Rows 2 to 5 hold both a forward and a backward row in each pass.
    const Polylines out = Boss::interlace_bridge_lines(in, spacing);
    for (size_t i = 1; i < out.size(); ++i)
        if (out[i].points.front().y() == out[i - 1].points.front().y())
            // The travel between two pieces of one row only crosses the 4 mm hole.
            CHECK((out[i].first_point() - out[i - 1].last_point()).cast<double>().norm() < scaled<double>(4.5));
}

TEST_CASE("The second set starts after the whole first set", "[boss][bridge]")
{
    const Polylines              out  = Boss::interlace_bridge_lines(shuffled_rows(10), spacing);
    const std::map<coord_t, int> rows = rows_by_y(out);

    int parity_changes = 0;
    for (size_t i = 1; i < out.size(); ++i)
        if (rows.at(out[i].points.front().y()) % 2 != rows.at(out[i - 1].points.front().y()) % 2)
            ++parity_changes;
    CHECK(parity_changes == 1);
}

TEST_CASE("Pieces of one row split by a hole stay together", "[boss][bridge]")
{
    Polylines in;
    for (int row = 0; row < 8; ++row)
        if (row == 4) {
            in.push_back(horizontal_line(0., 8., row));
            in.push_back(horizontal_line(12., 20., row));
        } else
            in.push_back(horizontal_line(0., 20., row));

    const Polylines out = Boss::interlace_bridge_lines(in, spacing);
    REQUIRE(out.size() == in.size());

    std::vector<size_t> row4;
    for (size_t i = 0; i < out.size(); ++i)
        if (out[i].points.front().y() == 4 * spacing)
            row4.push_back(i);
    REQUIRE(row4.size() == 2);
    CHECK(row4[1] == row4[0] + 1);
}

TEST_CASE("Fewer than two lines come back unchanged", "[boss][bridge]")
{
    CHECK(Boss::interlace_bridge_lines({}, spacing).empty());

    const Polylines one{horizontal_line(0., 20., 3)};
    const Polylines out = Boss::interlace_bridge_lines(one, spacing);
    REQUIRE(out.size() == 1);
    CHECK(out.front().points == one.front().points);
}

TEST_CASE("Pieces of a split row print in row order whatever order they arrive in", "[boss][bridge]")
{
    // The far piece of each split row comes first, as the fill may produce it.
    Polylines in;
    for (int row = 0; row < 8; ++row)
        if (row >= 2 && row <= 5) {
            in.push_back(horizontal_line(12., 20., row));
            in.push_back(horizontal_line(0., 8., row));
        } else
            in.push_back(horizontal_line(0., 20., row));

    const Polylines out = Boss::interlace_bridge_lines(in, spacing);
    for (size_t i = 1; i < out.size(); ++i)
        if (out[i].points.front().y() == out[i - 1].points.front().y())
            // The travel between two pieces of one row only crosses the 4 mm hole.
            CHECK((out[i].first_point() - out[i - 1].last_point()).cast<double>().norm() < scaled<double>(4.5));
}
