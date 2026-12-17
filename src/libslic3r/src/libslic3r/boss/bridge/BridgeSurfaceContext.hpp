#pragma once

namespace Slic3r {
class LayerRegion;
} // namespace Slic3r

namespace Slic3r::Boss {

// Non-owning; the caller's LayerRegion outlives every registry call made
// against this context.
struct ExternalBridgeContext {
    const LayerRegion &layerm;
};

// How bridge_over_infill() filters small internal overhangs. The defaults are
// the upstream rule: shrink the unsupported area by 3 spacings and apply the
// partial-support area test.
struct InternalBridgeFilterRule {
    double filter_spacings = 3.;
    bool   skip_area_test  = false;
};

} // namespace Slic3r::Boss
