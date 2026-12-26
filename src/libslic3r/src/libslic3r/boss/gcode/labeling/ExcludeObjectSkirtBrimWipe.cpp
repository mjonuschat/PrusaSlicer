#include "boss/features/exclude-object-skirt-brim-wipe/ExcludeObjectSkirtBrimWipeFeature.hpp"

#include <algorithm>
#include <cstdio>
#include <string>

#include "Slic3r/Biz/Algorithms/DouglasPeucker.hpp"
#include "libslic3r/ClipperUtils.hpp"
#include "libslic3r/Geometry/ConvexHull.hpp"
#include "libslic3r/Point.hpp"
#include "libslic3r/Polygon.hpp"
#include "libslic3r/Print.hpp"

namespace Slic3r::Boss {

namespace {

std::string sanitize_klipper_name(std::string name)
{
    // Klipper's EXCLUDE_OBJECT_DEFINE parser and common filesystem/shell tooling both choke on
    // this set, so it is banned the same way LabelObjects.cpp bans it for per-instance names.
    const std::string banned = "\b\t\n\v\f\r \"#%&\'*-./:;<>\\";
    std::replace_if(name.begin(), name.end(), [&banned](char c) { return banned.find(c) != std::string::npos; }, '_');
    return name;
}

constexpr double skirt_ring_width = 1.; // mm

Polygon simplified_hull(const Points& points)
{
    Polygon hull = Geometry::convex_hull(points);
    Biz::Algorithms::DouglasPeucker::douglas_peucker(hull, 50000.f);
    return hull;
}

// Turns a convex outline into a ring. A host draws the skirt over the whole plate, so a solid
// shape hides the objects inside it. Klipper takes one point list per object, so the list runs
// round the outer edge, cuts inward and runs round the hole in the opposite direction. The
// opposite direction keeps the hole empty under both the non-zero and the even-odd fill rule.
Points ring(const Polygon& outer)
{
    Points points        = outer.points;
    const Polygons holes = offset(outer, -float(scale_(skirt_ring_width)));
    if (holes.empty())
        return points;

    Points hole = holes.front().points;
    std::reverse(hole.begin(), hole.end());
    const Point start  = points.front();
    const auto nearest = std::min_element(
        hole.begin(),
        hole.end(),
        [&start](const Point& a, const Point& b)
        {
            return (a - start).cast<double>().squaredNorm()
                < (b - start).cast<double>().squaredNorm();
        }
    );
    // Start the hole next to the outer start, which keeps the cut as short as the band is wide.
    std::rotate(hole.begin(), nearest, hole.end());

    points.push_back(start);
    append(points, hole);
    points.push_back(hole.front());
    return points;
}

std::string format_center(const Polygon& outline)
{
    const Point center = outline.centroid();
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer) - 1, "%.3f,%.3f", unscale<float>(center[0]), unscale<float>(center[1]));
    return buffer;
}

std::string format_polygon(const Points& outline)
{
    char buffer[64];
    std::string polygon_str = std::string("[");
    for (const Point &point : outline) {
        std::snprintf(buffer, sizeof(buffer) - 1, "[%.3f,%.3f],", unscale<float>(point[0]), unscale<float>(point[1]));
        polygon_str += buffer;
    }
    polygon_str.pop_back();
    polygon_str += "]";
    return polygon_str;
}

} // namespace

std::vector<LabelObjectsDeclaration> ExcludeObjectSkirtBrimWipeFeature::declare(const LabelObjectsPolicyContext &ctx)
{
    std::vector<LabelObjectsDeclaration> result;

    if (! ctx.print->skirt_convex_hull().empty()) {
        // No center: Fluidd puts a cancel icon there, inside the hole, and skips a shape
        // without one. The ZZ_ prefix sorts the skirt after the objects: KlipperScreen gives a
        // touch to the first bounding box in name order, and this box covers every object.
        const Polygon outline = simplified_hull(ctx.print->skirt_convex_hull());
        result.push_back(
            {sanitize_klipper_name("ZZ_Skirt/Brim"), {}, format_polygon(ring(outline))}
        );
    }

    // wipe_tower_data() reports whether this print currently has a wipe tower, unlike
    // can_have_wipe_tower() which only reports whether the print's configuration could ever
    // produce one -- using the latter would declare a synthetic Wipe Tower object on prints
    // that have no wipe tower at all.
    if (ctx.print->wipe_tower_data().has_value()) {
        Points wipe_tower_pts = ctx.print->first_layer_wipe_tower_corners();
        if (! wipe_tower_pts.empty()) {
            const Polygon outline = simplified_hull(wipe_tower_pts);
            result.push_back(
                {sanitize_klipper_name("Wipe Tower"),
                 format_center(outline),
                 format_polygon(outline.points)}
            );
        }
    }

    return result;
}

} // namespace Slic3r::Boss
