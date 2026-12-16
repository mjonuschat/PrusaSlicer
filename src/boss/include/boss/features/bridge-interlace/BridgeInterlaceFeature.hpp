#pragma once

#include <optional>
#include <string_view>

#include "Slic3r/Domain/ConfigDefsFDM.hpp"
#include "Slic3r/Domain/Polyline.hpp"
#include "Slic3r/Domain/Types.hpp"

// Forward-declared, not included: slic3r-domain compiles this header for the
// config registration and must not depend on libslic3r.
namespace Slic3r::Domain { class ConfigDefinitions; }
namespace Slic3r::Boss { struct BridgeFillContext; }

namespace Slic3r::Boss {

struct BridgeInterlaceFeature {
    static constexpr int id = 10305;
    static constexpr std::string_view key = "bridge-interlace";
    static constexpr std::string_view label = "Interlace bridge lines";

    static void register_config(Domain::ConfigDefinitions &defs);
    static std::optional<Domain::InfillPattern> bridge_pattern(const BridgeFillContext &ctx);
    static bool order_bridge_lines(const BridgeFillContext &ctx, Domain::coord_t spacing, Domain::Polylines &lines);
};

} // namespace Slic3r::Boss
