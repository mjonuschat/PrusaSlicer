#include <algorithm>
#include <optional>
#include <random>

#include "libslic3r/Algorithm/LineSegmentation/LineSegmentation.hpp"
#include "libslic3r/Arachne/utils/ExtrusionJunction.hpp"
#include "libslic3r/Arachne/utils/ExtrusionLine.hpp"
#include "libslic3r/ClipperUtils.hpp"
#include "libslic3r/PerimeterGenerator.hpp"
#include "libslic3r/Print.hpp"
#include "libslic3r/Point.hpp"
#include "libslic3r/Polygon.hpp"
#include "libslic3r/boss/surface/fuzzyskin/FuzzySkinNoiseProvider.hpp"

#include "FuzzySkin.hpp"
#include "libslic3r/ConfigViews.hpp"
#include "Slic3r/Biz/Algorithms/BoundingBox.hpp"
#include "Slic3r/Domain/ConfigDefsFDM.hpp"
#include "boss/features/structured-fuzzy-skin/StructuredFuzzySkinFeature.hpp"

using namespace Slic3r;

namespace Slic3r::Feature::FuzzySkin {

// Produces a random value between 0 and 1. Thread-safe.
static double random_value()
{
    thread_local std::random_device rd;
    // Hash thread ID for random number seed if no hardware rng seed is available
    thread_local std::mt19937                           gen(rd.entropy() > 0 ? rd() : std::hash<std::thread::id>()(std::this_thread::get_id()));
    thread_local std::uniform_real_distribution<double> dist(0.0, 1.0);
    return dist(gen);
}

static double get_displacement(const PrintRegionConfigView &config, const double slice_z, const Point &sample_point, const double thickness)
{
    using Domain::Boss::FuzzySkinNoiseType;

    const FuzzySkinNoiseType noise_type = config.get<FuzzySkinNoiseType>("fuzzy_skin_noise_type");
    if (noise_type == FuzzySkinNoiseType::Classic)
        return random_value() * (thickness * 2.) - thickness;

    return Slic3r::Boss::FuzzySkinNoiseProvider::get_displacement(
        noise_type,
        config.get<double>("fuzzy_skin_feature_size"),
        config.get<int>("fuzzy_skin_octaves"),
        config.get<double>("fuzzy_skin_persistence"),
        sample_point, slice_z, thickness);
}

void fuzzy_polyline(Points &poly, const bool closed, const double fuzzy_skin_thickness, const double fuzzy_skin_point_distance,
                     const PrintRegionConfigView &config, const double slice_z)
{
    const double min_dist_between_points = fuzzy_skin_point_distance * 3. / 4.; // hardcoded: the point distance may vary between 3/4 and 5/4 the supplied value
    const double range_random_point_dist = fuzzy_skin_point_distance / 2.;
    double       dist_left_over          = random_value() * (min_dist_between_points / 2.); // the distance to be traversed on the line before making the first new point

    Points out;
    out.reserve(poly.size());

    // Skip the first point for open polyline.
    Point *p0 = closed ? &poly.back() : &poly.front();
    for (auto it_pt1 = closed ? poly.begin() : std::next(poly.begin()); it_pt1 != poly.end(); ++it_pt1) {
        Point &p1 = *it_pt1;

        // 'a' is the (next) new point between p0 and p1
        Vec2d  p0p1      = (p1 - *p0).cast<double>();
        double p0p1_size = p0p1.norm();
        double p0pa_dist = dist_left_over;
        for (; p0pa_dist < p0p1_size; p0pa_dist += min_dist_between_points + random_value() * range_random_point_dist) {
            Point  pa = *p0 + (p0p1 * (p0pa_dist / p0p1_size)).cast<coord_t>();
            double r  = get_displacement(config, slice_z, pa, fuzzy_skin_thickness);
            out.emplace_back(pa + (perp(p0p1).cast<double>().normalized() * r).cast<coord_t>());
        }

        dist_left_over = p0pa_dist - p0p1_size;
        p0             = &p1;
    }

    while (out.size() < 3) {
        size_t point_idx = poly.size() - 2;
        out.emplace_back(poly[point_idx]);
        if (point_idx == 0) {
            break;
        }

        --point_idx;
    }

    if (out.size() >= 3) {
        poly = std::move(out);
    }
}

void fuzzy_polygon(Polygon &polygon, double fuzzy_skin_thickness, double fuzzy_skin_point_distance,
                    const PrintRegionConfigView &config, const double slice_z)
{
    fuzzy_polyline(polygon.points, true, fuzzy_skin_thickness, fuzzy_skin_point_distance, config, slice_z);
}

void fuzzy_extrusion_line(Arachne::ExtrusionLine &ext_lines, const double fuzzy_skin_thickness, const double fuzzy_skin_point_distance,
                           const PrintRegionConfigView &config, const double slice_z)
{
    const double min_dist_between_points = fuzzy_skin_point_distance * 3. / 4.; // hardcoded: the point distance may vary between 3/4 and 5/4 the supplied value
    const double range_random_point_dist = fuzzy_skin_point_distance / 2.;
    double       dist_left_over          = random_value() * (min_dist_between_points / 2.); // the distance to be traversed on the line before making the first new point

    Arachne::ExtrusionJunction *p0 = &ext_lines.front();
    Arachne::ExtrusionJunctions out;
    out.reserve(ext_lines.size());
    for (auto &p1 : ext_lines) {
        if (p0->p == p1.p) {
            // Copy the first point.
            out.emplace_back(p1.p, p1.w, p1.perimeter_index);
            continue;
        }

        // 'a' is the (next) new point between p0 and p1
        Vec2d  p0p1      = (p1.p - p0->p).cast<double>();
        double p0p1_size = p0p1.norm();
        double p0pa_dist = dist_left_over;
        for (; p0pa_dist < p0p1_size; p0pa_dist += min_dist_between_points + random_value() * range_random_point_dist) {
            Point  pa = p0->p + (p0p1 * (p0pa_dist / p0p1_size)).cast<coord_t>();
            double r  = get_displacement(config, slice_z, pa, fuzzy_skin_thickness);
            out.emplace_back(pa + (perp(p0p1).cast<double>().normalized() * r).cast<coord_t>(), p1.w, p1.perimeter_index);
        }

        dist_left_over = p0pa_dist - p0p1_size;
        p0             = &p1;
    }

    while (out.size() < 3) {
        size_t point_idx = ext_lines.size() - 2;
        out.emplace_back(ext_lines[point_idx].p, ext_lines[point_idx].w, ext_lines[point_idx].perimeter_index);
        if (point_idx == 0) {
            break;
        }

        --point_idx;
    }

    if (ext_lines.back().p == ext_lines.front().p) {
        // Connect endpoints.
        out.front().p = out.back().p;
    }

    if (out.size() >= 3) {
        ext_lines.junctions = std::move(out);
    }
}

bool should_fuzzify(const PrintRegionConfigView &config, const size_t layer_idx, const size_t perimeter_idx, const bool is_contour)
{
    const Domain::FuzzySkinType fuzzy_skin_type = config.get<Domain::FuzzySkinType>("fuzzy_skin");

    if (fuzzy_skin_type == Domain::FuzzySkinType::None || layer_idx <= 0) {
        return false;
    }

    const bool fuzzify_contours = perimeter_idx == 0;
    const bool fuzzify_holes    = fuzzify_contours && fuzzy_skin_type == Domain::FuzzySkinType::All;

    return is_contour ? fuzzify_contours : fuzzify_holes;
}

std::optional<ExPolygons> supported_area(const ExPolygons *lower_slices, const PrintRegionConfigView &base_config, const PerimeterRegions &perimeter_regions, const size_t layer_idx, const Flow &ext_perimeter_flow)
{
    if (lower_slices == nullptr) {
        return std::nullopt;
    }

    std::optional<double> max_thickness;
    const auto add_config = [&max_thickness, layer_idx](const PrintRegionConfigView &config) {
        if (should_fuzzify(config, layer_idx, 0, true)) {
            max_thickness = std::max(max_thickness.value_or(0.), config.get<double>("fuzzy_skin_thickness"));
        }
    };
    add_config(base_config);
    for (const PerimeterRegion &perimeter_region : perimeter_regions) {
        add_config(perimeter_region.region->config());
    }

    if (!max_thickness) {
        return std::nullopt;
    }

    // The allowance keeps fuzzy skin on sloping walls, which overhang the layer below a little.
    return offset_ex(*lower_slices, float(ext_perimeter_flow.scaled_width() + scaled<double>(*max_thickness)));
}

static std::vector<ExPolygons> clip_to_path(const ExPolygons &area, const Points &path)
{
    namespace BB = Biz::Algorithms::BoundingBox;

    const BoundingBox bbox = BB::inflated(get_extents(path), SCALED_EPSILON);
    return { union_ex(ClipperUtils::clip_clipper_polygons_with_subject_bbox(area, bbox)) };
}

// Fuzzy skin adds at least three points to a path of this length. It garbles a shorter piece of a wall.
static double min_piece_length(const double fuzzy_skin_point_distance) { return 3. * fuzzy_skin_point_distance; }

// Leaves the parts of the path outside of the supported area as they are.
static void fuzzy_supported_polyline(Points &poly, const bool closed, const PrintRegionConfigView &config, const double slice_z, const std::optional<ExPolygons> &supported)
{
    using namespace Slic3r::Algorithm::LineSegmentation;

    const double thickness      = scaled<double>(config.get<double>("fuzzy_skin_thickness"));
    const double point_distance = scaled<double>(config.get<double>("fuzzy_skin_point_dist"));
    if (!supported) {
        fuzzy_polyline(poly, closed, thickness, point_distance, config, slice_z);
        return;
    }

    // The segmentation takes open paths only.
    Polyline path(poly);
    if (closed) {
        path.points.emplace_back(path.points.front());
    }

    PolylineSegments pieces = polyline_segmentation(path, clip_to_path(*supported, poly));
    if (pieces.size() == 1) {
        if (pieces.front().clip_idx != 0) {
            fuzzy_polyline(poly, closed, thickness, point_distance, config, slice_z);
        }
        return;
    }

    poly.clear();
    for (PolylineSegment &piece : pieces) {
        if (piece.clip_idx != 0 && piece.polyline.length() >= min_piece_length(point_distance)) {
            fuzzy_polyline(piece.polyline.points, false, thickness, point_distance, config, slice_z);
        }
        if (!poly.empty() && poly.back() == piece.polyline.front()) {
            poly.pop_back();
        }
        Slic3r::append(poly, std::move(piece.polyline.points));
    }
    if (closed && poly.front() == poly.back()) {
        poly.pop_back();
    }
}

// Leaves the parts of the line outside of the supported area as they are.
static void fuzzy_supported_extrusion_line(Arachne::ExtrusionLine &extrusion, const PrintRegionConfigView &config, const double slice_z, const std::optional<ExPolygons> &supported)
{
    using namespace Slic3r::Algorithm::LineSegmentation;

    const double thickness      = scaled<double>(config.get<double>("fuzzy_skin_thickness"));
    const double point_distance = scaled<double>(config.get<double>("fuzzy_skin_point_dist"));
    if (!supported) {
        fuzzy_extrusion_line(extrusion, thickness, point_distance, config, slice_z);
        return;
    }

    Points path;
    path.reserve(extrusion.size());
    for (const Arachne::ExtrusionJunction &junction : extrusion.junctions) {
        path.emplace_back(junction.p);
    }

    ExtrusionSegments pieces = extrusion_segmentation(extrusion, clip_to_path(*supported, path));
    if (pieces.size() == 1) {
        if (pieces.front().clip_idx != 0) {
            fuzzy_extrusion_line(extrusion, thickness, point_distance, config, slice_z);
        }
        return;
    }

    extrusion.junctions.clear();
    for (ExtrusionSegment &piece : pieces) {
        if (piece.clip_idx != 0 && double(piece.extrusion.getLength()) >= min_piece_length(point_distance)) {
            fuzzy_extrusion_line(piece.extrusion, thickness, point_distance, config, slice_z);
        }
        if (!extrusion.empty() && extrusion.back().p == piece.extrusion.front().p) {
            extrusion.junctions.pop_back();
        }
        Slic3r::append(extrusion.junctions, std::move(piece.extrusion.junctions));
    }
}

Polygon apply_fuzzy_skin(const Polygon &polygon, const PrintRegionConfigView &base_config, const PerimeterRegions &perimeter_regions, const size_t layer_idx, const size_t perimeter_idx, const bool is_contour, const double slice_z, const std::optional<ExPolygons> &supported)
{
    using namespace Slic3r::Algorithm::LineSegmentation;

    auto apply_fuzzy_skin_on_polygon = [&layer_idx, &perimeter_idx, &is_contour, &slice_z, &supported](const Polygon &polygon, const PrintRegionConfigView &config) -> Polygon {
        if (should_fuzzify(config, layer_idx, perimeter_idx, is_contour)) {
            Polygon fuzzified_polygon = polygon;
            fuzzy_supported_polyline(fuzzified_polygon.points, true, config, slice_z, supported);

            return fuzzified_polygon;
        } else {
            return polygon;
        }
    };

    if (perimeter_regions.empty()) {
        return apply_fuzzy_skin_on_polygon(polygon, base_config);
    }

    PolylineRegionSegments segments = polygon_segmentation(polygon, base_config, perimeter_regions);
    if (segments.size() == 1) {
        const PrintRegionConfigView &config = segments.front().config;
        return apply_fuzzy_skin_on_polygon(polygon, config);
    }

    Polygon fuzzified_polygon;
    for (PolylineRegionSegment &segment : segments) {
        const PrintRegionConfigView &config = segment.config;
        if (should_fuzzify(config, layer_idx, perimeter_idx, is_contour)) {
            fuzzy_supported_polyline(segment.polyline.points, false, config, slice_z, supported);
        }

        assert(!segment.polyline.empty());
        if (segment.polyline.empty()) {
            continue;
        } else if (!fuzzified_polygon.empty() && fuzzified_polygon.back() == segment.polyline.front()) {
            // Remove the last point to avoid duplicate points.
            fuzzified_polygon.points.pop_back();
        }

        Slic3r::append(fuzzified_polygon.points, std::move(segment.polyline.points));
    }

    assert(!fuzzified_polygon.empty());
    if (fuzzified_polygon.front() == fuzzified_polygon.back()) {
        // Remove the last point to avoid duplicity between the first and the last point.
        fuzzified_polygon.points.pop_back();
    }

    return fuzzified_polygon;
}

Arachne::ExtrusionLine apply_fuzzy_skin(const Arachne::ExtrusionLine &extrusion, const PrintRegionConfigView &base_config, const PerimeterRegions &perimeter_regions, const size_t layer_idx, const size_t perimeter_idx, const bool is_contour, const double slice_z, const std::optional<ExPolygons> &supported)
{
    using namespace Slic3r::Algorithm::LineSegmentation;
    using namespace Slic3r::Arachne;

    if (perimeter_regions.empty()) {
        if (should_fuzzify(base_config, layer_idx, perimeter_idx, is_contour)) {
            ExtrusionLine fuzzified_extrusion = extrusion;
            fuzzy_supported_extrusion_line(fuzzified_extrusion, base_config, slice_z, supported);

            return fuzzified_extrusion;
        } else {
            return extrusion;
        }
    }

    ExtrusionRegionSegments segments = extrusion_segmentation(extrusion, base_config, perimeter_regions);
    ExtrusionLine           fuzzified_extrusion(extrusion.inset_idx, extrusion.is_odd, extrusion.is_closed);

    for (ExtrusionRegionSegment &segment : segments) {
        const PrintRegionConfigView &config = segment.config;
        if (should_fuzzify(config, layer_idx, perimeter_idx, is_contour)) {
            fuzzy_supported_extrusion_line(segment.extrusion, config, slice_z, supported);
        }

        assert(!segment.extrusion.empty());
        if (segment.extrusion.empty()) {
            continue;
        } else if (!fuzzified_extrusion.empty() && fuzzified_extrusion.back().p == segment.extrusion.front().p) {
            // Remove the last point to avoid duplicate points (We don't care if the width of both points is different.).
            fuzzified_extrusion.junctions.pop_back();
        }

        Slic3r::append(fuzzified_extrusion.junctions, std::move(segment.extrusion.junctions));
    }

    assert(!fuzzified_extrusion.empty());

    return fuzzified_extrusion;
}

} // namespace Slic3r::Feature::FuzzySkin
