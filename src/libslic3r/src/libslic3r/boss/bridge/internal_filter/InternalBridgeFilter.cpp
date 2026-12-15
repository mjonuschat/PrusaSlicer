///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/ Copyright (c) OrcaSlicer 2024 Ioannis Giannakas @igiannakas
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "boss/features/internal-bridge-filter/InternalBridgeFilterFeature.hpp"

#include "libslic3r/ConfigViews.hpp"
#include "libslic3r/boss/bridge/BridgeSurfaceContext.hpp"

namespace Slic3r::Boss {

std::optional<InternalBridgeFilterRule> InternalBridgeFilterFeature::internal_bridge_filter(const PrintObjectConfigView &config)
{
    switch (config.get<InternalBridgeFilter>("dont_filter_internal_bridges")) {
    case InternalBridgeFilter::Limited: return InternalBridgeFilterRule{1., false};
    case InternalBridgeFilter::NoFilter: return InternalBridgeFilterRule{1., true};
    case InternalBridgeFilter::Filter: break;
    }
    return std::nullopt;
}

} // namespace Slic3r::Boss
