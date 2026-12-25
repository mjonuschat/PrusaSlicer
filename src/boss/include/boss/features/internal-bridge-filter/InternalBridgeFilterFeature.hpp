#pragma once

#include <optional>
#include <string_view>

// Forward-declared, not included: slic3r-domain compiles this header for the
// config registration and must not depend on libslic3r.
namespace Slic3r { class PrintObjectConfigView; }
namespace Slic3r::Domain { class ConfigDefinitions; }
namespace Slic3r::Boss { struct InternalBridgeFilterRule; }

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
    static std::optional<InternalBridgeFilterRule> internal_bridge_filter(const PrintObjectConfigView &config);
};

} // namespace Slic3r::Boss
