///|/ Copyright (c) OrcaSlicer 2026 Hanif Koh @HanifKoh
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "Slic3r/Biz/Algorithms/ModelObject.hpp"
#include "Slic3r/Biz/Algorithms/ModelVolume.hpp"
#include "Slic3r/Biz/Algorithms/TriangleMesh.hpp"
#include "Slic3r/Biz/Utils/CutUtils.hpp"
#include "Slic3r/Domain/Model.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <limits>

using namespace Slic3r;
using namespace Slic3r::Biz;
using Catch::Matchers::WithinAbs;
using Domain::CutConnectorType;
using Domain::ModelObject;
using Domain::ModelVolume;
using Domain::ModelVolumeType;
using Domain::Transform3d;
using Domain::Transformation;
using Domain::rotation_transform;
using Domain::scale_transform;
using Domain::translation_transform;
using Domain::Vec3d;

namespace {

// Mesh vertices are floats, so measurements through a rotated cut frame carry rounding.
constexpr double EPS = 1e-4;

// The extent of a cut part along the cut normal, measured from the cut face.
struct PartExtent
{
    double solid_face{std::numeric_limits<double>::quiet_NaN()};
    double hole_depth{0.};
    double hole_overlap{0.};
    double peg_height{0.};
};

PartExtent measure_part(const ModelObject& part, const Transform3d& to_cut_frame, bool upper)
{
    const double sign = upper ? 1. : -1.;
    PartExtent extent;
    for (const ModelVolume* volume : part.volumes) {
        const Domain::BoundingBox3d bb = Algorithms::ModelVolume::transformed_bounding_box(
            *volume, to_cut_frame * volume->get_matrix()
        );
        const double near_end = sign * (upper ? bb.min.z() : bb.max.z());
        const double far_end  = sign * (upper ? bb.max.z() : bb.min.z());
        if (!volume->cut_info.is_connector) {
            extent.solid_face = near_end;
        } else if (volume->type() == ModelVolumeType::NEGATIVE_VOLUME) {
            extent.hole_depth   = far_end;
            extent.hole_overlap = -near_end;
        } else {
            extent.peg_height = -near_end;
        }
    }
    return extent;
}

struct CutResult
{
    PartExtent upper;
    PartExtent lower;
    double dowel_length{0.};
};

// Cuts a cube with one connector, placed on the plane the way the cut tool places it.
CutResult cut_cube_with_connector(
    const Transform3d& cut_matrix, CutConnectorType type, double depth, double depth_tolerance
)
{
    Domain::Model model;
    ModelObject* object       = model.add_object();
    Domain::TriangleMesh cube = Algorithms::TriangleMesh::make_cube(25., 25., 25.);
    cube.translate(Domain::Vec3f(-12.5f, -12.5f, -12.5f));
    Algorithms::ModelObject::add_volume(object, cube);
    object->add_instance();

    const Transformation cut_trafo(cut_matrix);
    const Transform3d rotation = cut_trafo.get_rotation_matrix();
    const bool is_dowel        = type == CutConnectorType::Dowel;
    const double height        = is_dowel ? 2. * depth : depth;
    const Vec3d normal         = rotation * Vec3d::UnitZ();
    const Vec3d position       = cut_trafo.get_offset() - (is_dowel ? depth : 0.) * normal;

    ModelVolume* connector = Algorithms::ModelObject::add_volume(
        object,
        Domain::TriangleMesh(Algorithms::TriangleMesh::its_make_cylinder(1., 1.)),
        ModelVolumeType::NEGATIVE_VOLUME
    );
    connector->set_transformation(
        translation_transform(position) * rotation * scale_transform(Vec3d(2., 2., height))
    );
    connector->cut_info = {type, 0., depth_tolerance};

    Cut cut(object, 0, cut_matrix, {.keep_as_parts = false, .create_dowels = is_dowel});
    const Domain::ModelObjectPtrs& parts = cut.perform_with_plane();
    REQUIRE(parts.size() == (is_dowel ? 3 : 2));

    const Transform3d to_cut_frame = cut_matrix.inverse();
    CutResult result{
        .upper = measure_part(*parts[0], to_cut_frame, true),
        .lower = measure_part(*parts[1], to_cut_frame, false),
    };
    if (is_dowel) {
        const ModelVolume& dowel = *parts[2]->volumes.front();
        const Domain::BoundingBox3d bb =
            Algorithms::ModelVolume::transformed_bounding_box(dowel, dowel.get_matrix());
        result.dowel_length = bb.max.z() - bb.min.z();
    }
    return result;
}

Transform3d generate_cut_matrix()
{
    return GENERATE(
        Transform3d(Transform3d::Identity()),
        Transform3d(translation_transform(Vec3d(1., 2., 3.)) * rotation_transform(Vec3d(0.4, 0.3, 0.)))
    );
}

} // namespace

TEST_CASE("The hole of a plug or snap is as deep as the peg plus the tolerance", "[cut]")
{
    const Transform3d cut_matrix = generate_cut_matrix();
    const double depth           = 3.;
    const double tolerance       = GENERATE(0., 0.1, 1.);
    const CutConnectorType type  = GENERATE(CutConnectorType::Plug, CutConnectorType::Snap);

    const CutResult result = cut_cube_with_connector(cut_matrix, type, depth, tolerance);

    CHECK_THAT(result.upper.solid_face, WithinAbs(0., EPS));
    CHECK_THAT(result.upper.hole_depth, WithinAbs(depth + tolerance, EPS));
    CHECK(result.upper.hole_overlap > EPS);
    CHECK_THAT(result.lower.solid_face, WithinAbs(0., EPS));
    CHECK_THAT(result.lower.peg_height, WithinAbs(depth, EPS));
}

TEST_CASE("Each hole of a dowel is as deep as half the dowel plus the tolerance", "[cut]")
{
    const Transform3d cut_matrix = generate_cut_matrix();
    const double depth           = 3.;
    const double tolerance       = GENERATE(0., 0.1, 1.);

    const CutResult result =
        cut_cube_with_connector(cut_matrix, CutConnectorType::Dowel, depth, tolerance);

    for (const PartExtent& part : {result.upper, result.lower}) {
        CHECK_THAT(part.solid_face, WithinAbs(0., EPS));
        CHECK_THAT(part.hole_depth, WithinAbs(depth + tolerance, EPS));
        CHECK(part.hole_overlap > EPS);
    }
    CHECK_THAT(result.dowel_length, WithinAbs(2. * depth, EPS));
}
