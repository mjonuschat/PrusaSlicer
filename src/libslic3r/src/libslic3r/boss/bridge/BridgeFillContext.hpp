#pragma once

namespace Slic3r {
class PrintRegion;
class Surface;
} // namespace Slic3r

namespace Slic3r::Boss {

// Non-owning; the caller's group_fills() / make_fills() locals outlive every
// registry call made against this context.
struct BridgeFillContext {
    const PrintRegion &region;
    const Surface     &surface;
};

} // namespace Slic3r::Boss
