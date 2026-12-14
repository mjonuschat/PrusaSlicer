///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#pragma once

#include "libslic3r/ExtrusionEntity.hpp"
#include "libslic3r/ExtrusionEntityCollection.hpp"
#include "libslic3r/Layer.hpp"
#include "libslic3r/LayerRegion.hpp"
#include "libslic3r/Print.hpp"
#include "Slic3r/Biz/Algorithms/TriangleMesh.hpp"
#include "Slic3r/Domain/TriangleMesh.hpp"

// Shared helpers for the BOSS bridge tests. Feature branches include this file
// and do not edit it. A change to it goes to foundation first, so that the
// nightly compose never merges two versions of it.
namespace Slic3r::Test {

inline void collect_bridge_infill_polylines(const ExtrusionEntity &entity, Domain::Polylines &dst)
{
    if (const auto *collection = dynamic_cast<const ExtrusionEntityCollection *>(&entity)) {
        for (const ExtrusionEntity *child : collection->entities)
            collect_bridge_infill_polylines(*child, dst);
    } else if (const auto *path = dynamic_cast<const ExtrusionPath *>(&entity)) {
        if (path->role() == ExtrusionRole::BridgeInfill)
            dst.push_back(path->polyline);
    }
}

inline Domain::Polylines bridge_infill_polylines(const Print &print)
{
    Domain::Polylines polylines;
    for (const Layer *layer : print.get_object(0)->layers())
        for (size_t region_id = 0; region_id < layer->region_count(); ++region_id)
            collect_bridge_infill_polylines(layer->get_region(region_id)->fills(), polylines);
    return polylines;
}

// A rectangular slot of slot_length x slot_width (along X and Y), closed by
// walls on all four sides and covered by a roof. The roof is a bridge that is
// anchored on every side.
inline Domain::TriangleMesh closed_slot_mesh(double slot_length, double slot_width, double slot_height,
                                             double wall, double roof)
{
    namespace triangle_mesh = Biz::Algorithms::TriangleMesh;
    const double outer_length = slot_length + 2. * wall;
    const double outer_width  = slot_width + 2. * wall;

    const auto box = [](double x, double y, double z, double at_x, double at_y, double at_z) {
        Domain::TriangleMesh mesh = triangle_mesh::make_cube(x, y, z);
        mesh.translate(Domain::Vec3f(float(at_x), float(at_y), float(at_z)));
        return mesh;
    };

    Domain::TriangleMesh mesh = box(outer_length, wall, slot_height, 0., 0., 0.);
    mesh.merge(box(outer_length, wall, slot_height, 0., wall + slot_width, 0.));
    mesh.merge(box(wall, slot_width, slot_height, 0., wall, 0.));
    mesh.merge(box(wall, slot_width, slot_height, wall + slot_length, wall, 0.));
    mesh.merge(box(outer_length, outer_width, roof, 0., 0., slot_height));
    return mesh;
}

} // namespace Slic3r::Test
