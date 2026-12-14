#pragma once

#include <string_view>

namespace Slic3r::Domain { class ConfigDefinitions; }

namespace Slic3r::Boss {

struct BridgeAnchorOverlapFeature {
    static constexpr int id = 10303;
    static constexpr std::string_view key = "bridge-anchor-overlap";
    static constexpr std::string_view label = "Extra bridge anchor overlap";

    static void register_config(Domain::ConfigDefinitions &defs);
};

} // namespace Slic3r::Boss
