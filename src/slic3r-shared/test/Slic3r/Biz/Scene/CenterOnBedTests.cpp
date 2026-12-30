#include "Slic3r/App/Plater/ThumbnailImageGenerator.hpp"
#include "Slic3r/App/Platform/StdMainThreadDispatcher.hpp"
#include "Slic3r/Biz/Algorithms/BoundingBox.hpp"
#include "Slic3r/Biz/Algorithms/ModelObject.hpp"
#include "Slic3r/Biz/Algorithms/TriangleMesh.hpp"
#include "Slic3r/Biz/ProjectInteractor.hpp"
#include "Slic3r/Biz/Scene/CenterOnBed.hpp"
#include "Slic3r/Biz/Scene/SceneInteractor.hpp"
#include "Slic3r/Directories.hpp"
#include "Slic3r/TestUtils/AppInstanceMessageHandlerScope.hpp"
#include "Slic3r/TestUtils/JobManagerScope.hpp"
#include "Slic3r/TestUtils/ScopedThreadDispatcher.hpp"
#include "Slic3r/TestUtils/TestData.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using namespace Slic3r;
using namespace Slic3r::Biz;
using Catch::Approx;
using Domain::ElementRef;
using Domain::Transform3d;
using Domain::Vec2d;
using Domain::Vec3d;

namespace {

struct CenterOnBedFixture
{
    CenterOnBedFixture()
    {
        set_data_dir(Tests::get_datadir().string());
        project_interactor.preset_interactor().load_preset_bundle(
            Preset::IO::BundlePaths::make_test_runtime(Tests::get_datadir())
        );
        project_interactor.new_project();
    }

    const Domain::ConfigContainer& container() const
    {
        return *project_interactor.selected_project().config_containers().front();
    }

    Vec2d bed_center(size_t bed_index) const
    {
        const Vec3d offset = container().bed_instances()[bed_index]->transformation.get_offset();
        return container().bed().center() + Vec2d{offset.x(), offset.y()};
    }

    // Adds a box, rotated around Z, with the minimum corner of its unrotated shape at the position.
    ElementRef add_box(const Vec3d& size, const Vec2d& position, double z = 0., double angle = 0.)
    {
        const Domain::ElementRefs added = scene_interactor.new_object_from_mesh(
            Algorithms::TriangleMesh::make_cube(size.x(), size.y(), size.z())
        );
        Transform3d transform = Transform3d::Identity();
        transform.translate(Vec3d{position.x(), position.y(), z});
        transform.rotate(Eigen::AngleAxisd(angle, Vec3d::UnitZ()));
        scene_interactor.transform_selection(transform.matrix());
        return added.front();
    }

    void select(const std::vector<ElementRef>& elements)
    {
        scene_interactor.set_object_selection({Scene::SelectionMode::Instance, elements});
    }

    void center()
    {
        const std::optional<Vec2d> offset = Scene::center_on_bed_offset(scene_interactor);
        REQUIRE(offset);
        Transform3d transform = Transform3d::Identity();
        transform.translate(Vec3d{offset->x(), offset->y(), 0.});
        scene_interactor.transform_selection(transform.matrix());
    }

    Domain::BoundingBox3d bounding_box(const std::vector<ElementRef>& elements) const
    {
        Domain::BoundingBox3d result;
        for (const ElementRef& element : elements) {
            const Domain::Project& project = project_interactor.selected_project();
            result = Algorithms::BoundingBox::merge(
                result,
                Algorithms::ModelObject::instance_bounding_box(
                    *project.find_object_by_id(element.object_id),
                    *project.find_instance_by_id(element.object_id, element.instance_id)
                )
            );
        }
        return result;
    }

    void check_centered(const std::vector<ElementRef>& elements, size_t bed_index) const
    {
        const Vec3d center = Algorithms::BoundingBox::center(bounding_box(elements));
        CHECK(center.x() == Approx(bed_center(bed_index).x()));
        CHECK(center.y() == Approx(bed_center(bed_index).y()));
    }

    Domain::Workbench workbench;
    App::Platform::StdMainThreadDispatcher dispatcher;
    Tests::AppInstanceMessageHandlerScope app_instance_message_handler_scope{dispatcher};
    Tests::JobManagerScope job_manager_scope{dispatcher};
    App::Plater::ThumbnailImageGenerator thumbnail_image_generator;
    ProjectInteractor project_interactor{workbench, dispatcher, thumbnail_image_generator};
    Scene::SceneInteractor& scene_interactor{project_interactor.scene_interactor()};
    Tests::ScopedThreadDispatcher thread_dispatcher{dispatcher};
};

} // namespace

TEST_CASE_METHOD(CenterOnBedFixture, "Center moves an object to the bed center in XY only", "[scene]")
{
    const ElementRef box = add_box({20., 10., 5.}, {30., 40.}, 7.);
    select({box});

    center();

    check_centered({box}, 0);
    CHECK(bounding_box({box}).min.z() == Approx(7.));
    CHECK_FALSE(Scene::center_on_bed_offset(scene_interactor));
}

TEST_CASE_METHOD(CenterOnBedFixture, "Center uses the outline of a rotated object", "[scene]")
{
    const ElementRef box = add_box({40., 10., 5.}, {60., 60.}, 0., 0.5);
    select({box});

    center();

    check_centered({box}, 0);
}

TEST_CASE_METHOD(CenterOnBedFixture, "Center keeps the layout of several objects", "[scene]")
{
    const ElementRef first  = add_box({20., 20., 5.}, {10., 10.});
    const ElementRef second = add_box({10., 10., 5.}, {60., 45.});
    select({first, second});
    const Vec3d distance = bounding_box({second}).min - bounding_box({first}).min;

    center();

    check_centered({first, second}, 0);
    CHECK((bounding_box({second}).min - bounding_box({first}).min).isApprox(distance));
}

TEST_CASE_METHOD(CenterOnBedFixture, "Center picks the bed of the selected objects", "[scene]")
{
    scene_interactor.add_bed_instance(container().id().id);
    const Domain::BedRef first_bed{container().id().id, container().bed_instances()[0]->id().id};
    const Vec2d second_bed_corner = bed_center(1) - Vec2d{50., 50.};
    const ElementRef on_second_bed = add_box({20., 20., 5.}, second_bed_corner);
    REQUIRE(container().bed_instances()[1]->model_instances.size() == 1);
    scene_interactor.bed_selection().select_one(first_bed);

    SECTION("objects on one bed stay there when another bed is active")
    {
        select({on_second_bed});
        center();
        check_centered({on_second_bed}, 1);
    }

    SECTION("objects on several beds go to the active bed")
    {
        const ElementRef on_first_bed = add_box({20., 20., 5.}, {30., 30.});
        REQUIRE(container().bed_instances()[0]->model_instances.size() == 1);
        scene_interactor.bed_selection().select_one(first_bed);
        select({on_first_bed, on_second_bed});
        center();
        check_centered({on_first_bed, on_second_bed}, 0);
    }

    SECTION("objects off the beds go to the active bed")
    {
        const ElementRef off_bed = add_box({20., 20., 5.}, {-500., -500.});
        scene_interactor.bed_selection().select_one(first_bed);
        select({off_bed});
        center();
        check_centered({off_bed}, 0);
    }
}

TEST_CASE_METHOD(CenterOnBedFixture, "Center is not available without whole objects", "[scene]")
{
    const ElementRef box = add_box({20., 10., 5.}, {30., 40.});

    SECTION("empty selection")
    {
        scene_interactor.clear_object_selection();
        CHECK_FALSE(Scene::center_on_bed_offset(scene_interactor));
    }

    SECTION("one part of an object")
    {
        select({box});
        REQUIRE(Scene::center_on_bed_offset(scene_interactor));
        const Domain::ElementRefs part = scene_interactor.add_volume_from_mesh(
            Algorithms::TriangleMesh::make_cube(5., 5., 5.), Domain::ModelVolumeType::MODEL_PART
        );
        scene_interactor.set_object_selection({Scene::SelectionMode::Volume, part});
        REQUIRE(scene_interactor.object_selection().mode == Scene::SelectionMode::Volume);
        CHECK_FALSE(Scene::center_on_bed_offset(scene_interactor));
    }
}
