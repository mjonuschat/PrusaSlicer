// Test-only fixture proving the bridge_fill registry's two Fill.cpp call
// sites reach a real, generator-discovered feature -- never a real BOSS
// feature, never discovered by a default build. Only reachable by a build
// that overrides BOSS_FEATURES_DIR to src/boss/include/boss/test-fixtures.
#pragma once

#include <optional>
#include <string_view>

#include "Slic3r/Domain/ConfigDefsFDM.hpp"
#include "Slic3r/Domain/Polyline.hpp"
#include "Slic3r/Domain/Types.hpp"

// Forward-declared, not included: slic3r-domain compiles this header for the
// config registration and must not depend on libslic3r.
namespace Slic3r::Boss {
struct BridgeFillContext;
}

namespace Slic3r::Domain {
class ConfigDefinitions;
}

namespace Slic3r::Boss::Test {

struct BridgeFillFixtureFeature {
    static constexpr int id = 900902;
    static constexpr std::string_view key = "boss-test-bridge-fill-fixture";
    static constexpr std::string_view label = "BOSS test bridge-fill fixture";

    static void register_config(Domain::ConfigDefinitions &defs);
    static std::optional<Domain::InfillPattern> bridge_pattern(const Slic3r::Boss::BridgeFillContext &ctx);
    static bool order_bridge_lines(const Slic3r::Boss::BridgeFillContext &ctx, Domain::coord_t spacing, Domain::Polylines &lines);
};

} // namespace Slic3r::Boss::Test
