///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "libslic3r/boss/bridge/anchor_overlap/BridgeAnchorOverlap.hpp"

#include <algorithm>

#include "boss/features/bridge-anchor-overlap/BridgeAnchorOverlapFeature.hpp"
#include "libslic3r/ClipperUtils.hpp"
#include "libslic3r/LayerRegion.hpp"
#include "libslic3r/Print.hpp"
#include "libslic3r/boss/bridge/BridgeSurfaceContext.hpp"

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

void BridgeAnchorOverlapFeature::expand_external_bridges(const ExternalBridgeContext &ctx, Surfaces &bridges)
{
    const LayerRegion &layerm = ctx.layerm;
    const auto anchor_overlap =
        layerm.region().extruder_config_value<Domain::Percentage>("bridge_anchor_overlap", FlowRole::frPerimeter);
    if (anchor_overlap.value <= 0. || layerm.region().extruder_config_value<int>("perimeters", FlowRole::frPerimeter) < 2)
        return;
    const double perimeter_width = layerm.flow(frPerimeter).width();
    const double amount          = std::min(anchor_overlap.get_abs_value(perimeter_width), perimeter_width);
    // The growth stops at the inner edge of the external perimeter, so it never enters the outer wall.
    const ExPolygons inner_edge  = offset_ex(union_safety_offset_ex(to_expolygons(layerm.slices().surfaces)),
                                             -float(layerm.flow(frExternalPerimeter).scaled_width()));
    bridges = expand_bridges_into_perimeters(bridges, scaled<coord_t>(amount), layerm.fill_expolygons(), inner_edge);
}

} // namespace Slic3r::Boss
