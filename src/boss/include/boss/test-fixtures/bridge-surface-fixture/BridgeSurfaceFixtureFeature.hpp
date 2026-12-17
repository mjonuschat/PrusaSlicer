// Test-only fixture proving the bridge_surface registry's call sites in
// LayerRegion.cpp and PrintObject.cpp reach a real, generator-discovered
// feature -- never a real BOSS feature, never discovered by a default build.
// Only reachable by a build that overrides BOSS_FEATURES_DIR to
// src/boss/include/boss/test-fixtures.
#pragma once

#include <optional>
#include <string_view>
#include <vector>

// Forward-declared, not included: slic3r-domain compiles this header for the
// config registration and must not depend on libslic3r.
namespace Slic3r {
class PrintObjectConfigView;
class Surface;
}
namespace Slic3r::Boss {
struct ExternalBridgeContext;
struct InternalBridgeFilterRule;
}
namespace Slic3r::Domain {
class ConfigDefinitions;
}

namespace Slic3r::Boss::Test {

struct BridgeSurfaceFixtureFeature {
    static constexpr int id = 900901;
    static constexpr std::string_view key = "boss-test-bridge-surface-fixture";
    static constexpr std::string_view label = "BOSS test bridge-surface fixture";

    static void register_config(Domain::ConfigDefinitions &defs);
    static void expand_external_bridges(const Slic3r::Boss::ExternalBridgeContext &ctx, std::vector<Surface> &bridges);
    static std::optional<Slic3r::Boss::InternalBridgeFilterRule> internal_bridge_filter(const PrintObjectConfigView &config);
};

} // namespace Slic3r::Boss::Test
