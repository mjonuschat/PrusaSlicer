#pragma once

#include <string_view>

namespace Slic3r::Domain { class ConfigDefinitions; }

namespace Slic3r::Boss {

struct BridgeInterlaceFeature {
    static constexpr int id = 10305;
    static constexpr std::string_view key = "bridge-interlace";
    static constexpr std::string_view label = "Interlace bridge lines";

    static void register_config(Domain::ConfigDefinitions &defs);
};

} // namespace Slic3r::Boss
