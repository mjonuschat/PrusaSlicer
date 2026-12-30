///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/ Copyright (c) CuraEngine 2025 Erwan Mathieu @wawanbreton
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "libslic3r/boss/bridge/interlace/BridgeInterlace.hpp"

#include "boss/features/bridge-interlace/BridgeInterlaceFeature.hpp"
#include "libslic3r/Print.hpp"
#include "libslic3r/Surface.hpp"
#include "libslic3r/boss/bridge/BridgeFillContext.hpp"

#include <algorithm>
#include <numeric>
#include <vector>

namespace Slic3r::Boss {

namespace {

// The direction of the bridge lines, taken from the longest line.
Vec2d line_direction(const Polylines &lines)
{
    const auto longest = std::max_element(lines.begin(), lines.end(), [](const Polyline &a, const Polyline &b) {
        return (a.last_point() - a.first_point()).cast<double>().squaredNorm() <
               (b.last_point() - b.first_point()).cast<double>().squaredNorm();
    });
    return (longest->last_point() - longest->first_point()).cast<double>().normalized();
}

} // namespace

Polylines interlace_bridge_lines(Polylines lines, coord_t spacing)
{
    if (lines.size() < 2)
        return lines;

    const Vec2d along  = line_direction(lines);
    const Vec2d across = Vec2d(-along.y(), along.x());

    std::vector<double> position(lines.size());
    for (size_t i = 0; i < lines.size(); ++i)
        position[i] = lines[i].first_point().cast<double>().dot(across);

    std::vector<size_t> order(lines.size());
    std::iota(order.begin(), order.end(), size_t(0));
    std::stable_sort(order.begin(), order.end(), [&position](size_t a, size_t b) { return position[a] < position[b]; });

    // Group the lines into rows: a line more than half a spacing from the first line of the
    // current row starts a new row. Pieces of one line split by a hole share a row.
    std::vector<std::vector<size_t>> rows;
    double                           row_start = 0.;
    for (size_t k = 0; k < order.size(); ++k) {
        const size_t i = order[k];
        if (k == 0 || position[i] - row_start > 0.5 * double(spacing)) {
            rows.emplace_back();
            row_start = position[i];
        }
        rows.back().push_back(i);
    }

    // The odd rows print first, then the even rows, as in CuraEngine. The change between the
    // passes then goes from the last odd row to the first row, which are not neighbours once
    // there are four rows or more. Within a pass, every other row runs backwards, and a
    // backward row prints its pieces from the far end.
    Polylines out;
    out.reserve(lines.size());
    for (size_t first_row : {size_t(1), size_t(0)}) {
        bool backwards = false;
        for (size_t r = first_row; r < rows.size(); r += 2) {
            // Print the pieces of a row in the direction of the row, whatever order the fill gave them.
            std::vector<size_t> &pieces = rows[r];
            std::sort(pieces.begin(), pieces.end(), [&lines, &along](size_t a, size_t b) {
                return lines[a].first_point().cast<double>().dot(along) < lines[b].first_point().cast<double>().dot(along);
            });
            if (backwards)
                std::reverse(pieces.begin(), pieces.end());
            for (size_t i : pieces) {
                Polyline &line = lines[i];
                if (((line.last_point() - line.first_point()).cast<double>().dot(along) < 0.) != backwards)
                    line.reverse();
                out.push_back(std::move(line));
            }
            backwards = !backwards;
        }
    }
    return out;
}

namespace {

// Interlacing applies to bridges over air when the setting is on.
bool interlaces(const BridgeFillContext &ctx)
{
    return ctx.surface.is_external() && ctx.surface.is_bridge() &&
           ctx.region.extruder_config_value<bool>("bridge_interlace_lines", FlowRole::frSolidInfill);
}

} // namespace

std::optional<Domain::InfillPattern> BridgeInterlaceFeature::bridge_pattern(const BridgeFillContext &ctx)
{
    // Unlinked lines, so that interlace_bridge_lines() can order them freely.
    if (! interlaces(ctx))
        return std::nullopt;
    return Domain::InfillPattern::ipMonotonicLines;
}

bool BridgeInterlaceFeature::order_bridge_lines(const BridgeFillContext &ctx, Domain::coord_t spacing, Domain::Polylines &lines)
{
    if (! interlaces(ctx))
        return false;
    lines = interlace_bridge_lines(std::move(lines), spacing);
    return true;
}

} // namespace Slic3r::Boss
