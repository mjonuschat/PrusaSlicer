#pragma once

#include <string_view>
#include <vector>

// Forward-declared, not included: slic3r-domain compiles this header for the
// config registration and must not depend on libslic3r.
namespace Slic3r { class Surface; }
namespace Slic3r::Domain { class ConfigDefinitions; }
namespace Slic3r::Boss { struct ExternalBridgeContext; }

namespace Slic3r::Boss {

struct BridgeAnchorOverlapFeature {
    static constexpr int id = 10303;
    static constexpr std::string_view key = "bridge-anchor-overlap";
    static constexpr std::string_view label = "Extra bridge anchor overlap";

    static void register_config(Domain::ConfigDefinitions &defs);
    static void expand_external_bridges(const ExternalBridgeContext &ctx, std::vector<Surface> &bridges);
};

} // namespace Slic3r::Boss
