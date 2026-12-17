#include "boss/test-fixtures/bridge-fill-fixture/BridgeFillFixtureFeature.hpp"

#include "libslic3r/boss/bridge/BridgeFillContext.hpp"

#include "libslic3r/ConfigViews.hpp"
#include "libslic3r/Print.hpp"

namespace Slic3r::Boss::Test {

std::optional<Domain::InfillPattern> BridgeFillFixtureFeature::bridge_pattern(const Slic3r::Boss::BridgeFillContext &ctx)
{
    if (! ctx.region.config().get<bool>("boss_test_bridge_fill_lines"))
        return std::nullopt;
    return Domain::InfillPattern::ipMonotonicLines;
}

bool BridgeFillFixtureFeature::order_bridge_lines(const Slic3r::Boss::BridgeFillContext &ctx, Domain::coord_t, Domain::Polylines &lines)
{
    if (! ctx.region.config().get<bool>("boss_test_bridge_fill_reverse"))
        return false;
    // Split the lines into single segments and print the even segments first, then the odd
    // ones: an order that sorting for short travel would change.
    Domain::Polylines segments;
    for (const Domain::Polyline &line : lines)
        for (size_t i = 1; i < line.points.size(); ++i)
            segments.emplace_back(Domain::Polyline{line.points[i - 1], line.points[i]});
    Domain::Polylines ordered;
    for (size_t first : {size_t(0), size_t(1)})
        for (size_t i = first; i < segments.size(); i += 2)
            ordered.push_back(segments[i]);
    lines = std::move(ordered);
    return true;
}

} // namespace Slic3r::Boss::Test
