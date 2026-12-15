#pragma once

#include <string_view>

namespace Slic3r::Domain { class ConfigDefinitions; }

namespace Slic3r::Boss {

enum class InternalBridgeFilter
{
    Filter,
    Limited,
    NoFilter
};

struct InternalBridgeFilterFeature {
    static constexpr int id = 10304;
    static constexpr std::string_view key = "internal-bridge-filter";
    static constexpr std::string_view label = "Internal bridge filter";

    static void register_config(Domain::ConfigDefinitions &defs);
};

} // namespace Slic3r::Boss
