///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "libslic3r/boss/bridge/anchor_overlap/BridgeAnchorOverlap.hpp"

#include "libslic3r/ClipperUtils.hpp"

namespace Slic3r::Boss {

Surfaces expand_bridges_into_perimeters(const Surfaces &bridges, coord_t amount,
                                        const ExPolygons &fill_area,
                                        const ExPolygons &inner_edge_of_external_perimeter)
{
    if (amount <= 0)
        return bridges;

    const ExPolygons reach = intersection_ex(offset_ex(fill_area, float(amount)), inner_edge_of_external_perimeter);
    // Other infill thinner than this is a gap from rounding, not infill to keep clear of.
    const float sliver = scaled<float>(0.01);

    Surfaces out;
    out.reserve(bridges.size());
    for (const Surface &bridge : bridges) {
        const ExPolygons own{bridge.expolygon};
        const ExPolygons other_infill = opening_ex(diff_ex(fill_area, own), sliver);
        const ExPolygons allowed      = diff_ex(union_ex(reach, own), other_infill);
        // Growth can reach past a narrow strip of other infill. A piece there does not touch the
        // bridge, so it is dropped.
        for (ExPolygon &expolygon : intersection_ex(offset_ex(own, float(amount)), allowed))
            if (!intersection_ex(ExPolygons{expolygon}, own).empty())
                out.emplace_back(bridge, std::move(expolygon));
    }
    return out;
}

} // namespace Slic3r::Boss
