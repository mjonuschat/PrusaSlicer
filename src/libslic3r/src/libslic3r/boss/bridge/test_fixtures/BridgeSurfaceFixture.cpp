#include "boss/test-fixtures/bridge-surface-fixture/BridgeSurfaceFixtureFeature.hpp"

#include "libslic3r/ClipperUtils.hpp"
#include "libslic3r/boss/bridge/BridgeSurfaceContext.hpp"
#include "libslic3r/ConfigViews.hpp"
#include "libslic3r/LayerRegion.hpp"
#include "libslic3r/Print.hpp"

namespace Slic3r::Boss::Test {

void BridgeSurfaceFixtureFeature::expand_external_bridges(const Slic3r::Boss::ExternalBridgeContext &ctx, Surfaces &bridges)
{
    if (! ctx.layerm.region().config().get<bool>("boss_test_bridge_surface_grow"))
        return;
    Surfaces grown;
    for (const Surface &bridge : bridges)
        for (ExPolygon &expolygon : offset_ex(bridge.expolygon, scaled<float>(1.)))
            grown.emplace_back(bridge, std::move(expolygon));
    bridges = std::move(grown);
}

std::optional<Slic3r::Boss::InternalBridgeFilterRule> BridgeSurfaceFixtureFeature::internal_bridge_filter(const PrintObjectConfigView &config)
{
    if (! config.get<bool>("boss_test_bridge_surface_no_filter"))
        return std::nullopt;
    return Slic3r::Boss::InternalBridgeFilterRule{1., true};
}

} // namespace Slic3r::Boss::Test
