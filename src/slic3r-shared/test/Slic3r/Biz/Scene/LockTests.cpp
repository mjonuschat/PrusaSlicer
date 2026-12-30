#include "Slic3r/App/Plater/ThumbnailImageGenerator.hpp"
#include "Slic3r/App/Platform/StdMainThreadDispatcher.hpp"
#include "Slic3r/Biz/Algorithms/TriangleMesh.hpp"
#include "Slic3r/Biz/ProjectInteractor.hpp"
#include "Slic3r/Biz/Scene/CenterOnBed.hpp"
#include "Slic3r/Biz/Scene/Lock.hpp"
#include "Slic3r/Biz/Scene/SceneInteractor.hpp"
#include "Slic3r/Biz/Format/3mf.hpp"
#include "Slic3r/Directories.hpp"
#include "Slic3r/Log.hpp"
#include "Slic3r/TestUtils/AppInstanceMessageHandlerScope.hpp"
#include "Slic3r/TestUtils/JobManagerScope.hpp"
#include "Slic3r/TestUtils/ScopedThreadDispatcher.hpp"
#include "Slic3r/TestUtils/TestData.hpp"
#include "Slic3r/TestUtils/TestTempDir.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <thread>

using namespace Slic3r;
using namespace Slic3r::Biz;
using Domain::ElementRef;
using Domain::ModelVolumeType;
using Domain::Transform3d;
using Domain::Vec3d;

namespace {

struct LockFixture
{
    LockFixture()
    {
        set_data_dir(Tests::get_datadir().string());
        project_interactor.preset_interactor().load_preset_bundle(
            Preset::IO::BundlePaths::make_test_runtime(Tests::get_datadir())
        );
        project_interactor.new_project();
    }

    ElementRef add_box(const Vec3d& position)
    {
        const Domain::ElementRefs added =
            scene_interactor.new_object_from_mesh(Algorithms::TriangleMesh::make_cube(20., 20., 5.));
        move(position);
        return added.front();
    }

    ElementRef add_part(const ElementRef& object, ModelVolumeType type)
    {
        select({object});
        return scene_interactor
            .add_volume_from_mesh(Algorithms::TriangleMesh::make_cube(5., 5., 5.), type)
            .front();
    }

    void select(const std::vector<ElementRef>& elements)
    {
        scene_interactor.set_object_selection({
            elements.front().has_volume() ? Scene::SelectionMode::Volume :
                                            Scene::SelectionMode::Instance,
            elements
        });
    }

    void move(const Vec3d& offset)
    {
        Transform3d transform = Transform3d::Identity();
        transform.translate(offset);
        scene_interactor.transform_selection(transform.matrix());
    }

    const Domain::ModelObject& object(const ElementRef& element) const
    {
        return *project_interactor.selected_project().find_object_by_id(element.object_id);
    }

    Vec3d offset(const ElementRef& element) const
    {
        const Domain::Project& project = project_interactor.selected_project();
        return element.has_volume() ?
            project.find_volume_by_id(element.object_id, element.volume_id)->get_offset() :
            project.find_instance_by_id(element.object_id, element.instance_id)->get_offset();
    }

    const Domain::ConfigContainer& container() const
    {
        return *project_interactor.selected_project().config_containers().front();
    }

    Domain::BedRef bed_ref(size_t index) const
    {
        return {container().id().id, container().bed_instances()[index]->id().id};
    }

    // A position on the bed, relative to its center.
    Vec3d on_bed(size_t index, const Vec3d& position) const
    {
        const Domain::Vec2d center = container().bed().center();
        return container().bed_instances()[index]->transformation.get_offset()
            + Vec3d{center.x(), center.y(), 0.} + position;
    }

    size_t objects_on_bed(size_t index) const
    {
        return container().bed_instances()[index]->model_instances.size();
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

const Vec3d START{50., 50., 0.};
const Vec3d MOVE{10., 5., 0.};

} // namespace

TEST_CASE_METHOD(LockFixture, "A locked object does not move until it is unlocked", "[scene]")
{
    const ElementRef box = add_box(START);
    scene_interactor.set_object_locked(box, true);
    CHECK(object(box).locked);
    CHECK(Scene::is_selection_locked(scene_interactor));

    move(MOVE);
    CHECK(offset(box).isApprox(START));

    scene_interactor.set_object_locked(box, false);
    CHECK_FALSE(Scene::is_selection_locked(scene_interactor));
    move(MOVE);
    CHECK(offset(box).isApprox(START + MOVE));
}

TEST_CASE_METHOD(LockFixture, "A locked object is not mirrored or given a new transformation", "[scene]")
{
    const ElementRef box     = add_box(START);
    const Transform3d before = object(box).instances.front()->get_matrix();
    scene_interactor.set_object_locked(box, true);

    scene_interactor.mirror_selection(Domain::Axis::X);
    CHECK(object(box).volumes.front()->mirror_axes() == Domain::MirrorAxes{});

    scene_interactor.set_element_transforms({{box, Domain::SquareMatrix4d::Identity()}});
    CHECK(object(box).instances.front()->get_matrix().isApprox(before));
}

TEST_CASE_METHOD(LockFixture, "A selection with a locked object does not move at all", "[scene]")
{
    const ElementRef locked   = add_box(START);
    const ElementRef unlocked = add_box({100., 100., 0.});
    scene_interactor.set_object_locked(locked, true);

    select({locked, unlocked});
    move(MOVE);
    CHECK(offset(unlocked).isApprox(Vec3d{100., 100., 0.}));

    select({unlocked});
    move(MOVE);
    CHECK(offset(unlocked).isApprox(Vec3d{100., 100., 0.} + MOVE));
}

TEST_CASE_METHOD(LockFixture, "Only the solid parts of a locked object are locked", "[scene]")
{
    const ElementRef box      = add_box(START);
    const ElementRef part     = add_part(box, ModelVolumeType::MODEL_PART);
    const ElementRef modifier = add_part(box, ModelVolumeType::PARAMETER_MODIFIER);
    const ElementRef blocker  = add_part(box, ModelVolumeType::SUPPORT_BLOCKER);
    const ElementRef negative = add_part(box, ModelVolumeType::NEGATIVE_VOLUME);
    scene_interactor.set_object_locked(box, true);

    select({part});
    const Vec3d part_offset = offset(part);
    move(MOVE);
    CHECK(offset(part).isApprox(part_offset));

    for (const ElementRef& element : {modifier, blocker, negative}) {
        select({element});
        const Vec3d before = offset(element);
        move(MOVE);
        CHECK(offset(element).isApprox(before + MOVE));
    }
}

TEST_CASE_METHOD(LockFixture, "The lock applies to all instances of an object", "[scene]")
{
    const ElementRef box = add_box(START);
    select({box});
    const ElementRef copy = scene_interactor.add_instance({40., 0.}).front();
    scene_interactor.set_object_locked(box, true);

    select({copy});
    const Vec3d before = offset(copy);
    move(MOVE);
    CHECK(offset(copy).isApprox(before));

    SECTION("separated objects stay locked")
    {
        REQUIRE(scene_interactor.can_extract_selected_instances());
        scene_interactor.extract_selected_instances();
        const auto& objects = project_interactor.selected_project().model().objects;
        REQUIRE(objects.size() == 2);
        CHECK(objects[0]->locked);
        CHECK(objects[1]->locked);
    }
}

TEST_CASE_METHOD(LockFixture, "A locked object cannot be split to objects, merged or centered", "[scene]")
{
    const ElementRef box   = add_box(START);
    const ElementRef part  = add_part(box, ModelVolumeType::MODEL_PART);
    const ElementRef other = add_box({100., 100., 0.});

    const auto check_available = [&](bool available)
    {
        select({box});
        CHECK(scene_interactor.can_split_selection_to_objects() == available);
        CHECK(Scene::center_on_bed_offset(scene_interactor).has_value() == available);
        select({box, other});
        CHECK(scene_interactor.can_merge_selection_into_object() == available);
    };
    check_available(true);
    scene_interactor.set_object_locked(box, true);
    check_available(false);
}

TEST_CASE_METHOD(LockFixture, "A pasted copy of a locked object is unlocked", "[scene]")
{
    const ElementRef box = add_box(START);
    scene_interactor.set_object_locked(box, true);

    const Domain::ModelObjectPtrs copies = scene_interactor.clone_objects_from_project(
        project_interactor.selected_project_id(), {box}
    );
    REQUIRE(copies.size() == 1);
    CHECK_FALSE(copies.front()->locked);
    CHECK(object(box).locked);
}

TEST_CASE_METHOD(LockFixture, "Everything on a locked bed is locked until it is unlocked", "[scene]")
{
    scene_interactor.add_bed_instance(container().id().id);
    const ElementRef on_first  = add_box(on_bed(0, {0., 0., 0.}));
    const ElementRef on_second = add_box(on_bed(1, {0., 0., 0.}));
    scene_interactor.set_object_locked(on_first, true);
    scene_interactor.set_object_locked(on_first, false);
    scene_interactor.set_bed_locked(bed_ref(0), true);
    CHECK(container().bed_instances()[0]->locked);

    select({on_first});
    const Vec3d before = offset(on_first);
    move(MOVE);
    CHECK(offset(on_first).isApprox(before));

    select({on_second});
    const Vec3d second_before = offset(on_second);
    move(MOVE);
    CHECK(offset(on_second).isApprox(second_before + MOVE));

    const Domain::Project& project = project_interactor.selected_project();
    const auto wipe_tower          = [&](size_t bed)
    {
        return ElementRef{
            Domain::SlicingId{project_interactor.selected_project_id(), bed_ref(bed).instance_id}
        };
    };
    CHECK(Scene::is_locked(project, wipe_tower(0)));
    CHECK_FALSE(Scene::is_locked(project, wipe_tower(1)));

    scene_interactor.set_bed_locked(bed_ref(0), false);
    select({on_first});
    move(MOVE);
    CHECK(offset(on_first).isApprox(before + MOVE));
}

TEST_CASE_METHOD(LockFixture, "Unlocking a bed keeps the locks of its objects", "[scene]")
{
    const ElementRef box = add_box(on_bed(0, {0., 0., 0.}));
    scene_interactor.set_object_locked(box, true);
    scene_interactor.set_bed_locked(bed_ref(0), true);
    scene_interactor.set_bed_locked(bed_ref(0), false);
    select({box});
    CHECK(Scene::is_selection_locked(scene_interactor));
}

TEST_CASE_METHOD(LockFixture, "An object moved onto a locked bed goes back", "[scene]")
{
    scene_interactor.add_bed_instance(container().id().id);
    const ElementRef box = add_box(on_bed(1, {0., 0., 0.}));
    scene_interactor.set_bed_locked(bed_ref(0), true);
    const Vec3d before = offset(box);

    select({box});
    move(on_bed(0, {0., 0., 0.}) - on_bed(1, {0., 0., 0.}));

    CHECK(offset(box).isApprox(before));
    CHECK(objects_on_bed(0) == 0);
    CHECK(objects_on_bed(1) == 1);
}

TEST_CASE_METHOD(LockFixture, "A new object can be moved away from a locked bed", "[scene]")
{
    scene_interactor.add_bed_instance(container().id().id);
    scene_interactor.set_bed_locked(bed_ref(0), true);

    // The object is created on the locked bed.
    const ElementRef box =
        scene_interactor.new_object_from_mesh(Algorithms::TriangleMesh::make_cube(20., 20., 5.))
            .front();
    move(START);
    CHECK(offset(box).isApprox(START));
    move(on_bed(1, {0., 0., 0.}) - START);
    CHECK(objects_on_bed(0) == 0);
    CHECK(objects_on_bed(1) == 1);
}

TEST_CASE_METHOD(LockFixture, "A copy on a locked bed locks the shape of the object", "[scene]")
{
    scene_interactor.add_bed_instance(container().id().id);
    const ElementRef first = add_box(on_bed(0, {0., 0., 0.}));
    select({first});
    const Vec3d to_second   = on_bed(1, {0., 0., 0.}) - on_bed(0, {0., 0., 0.});
    const ElementRef second = scene_interactor.add_instance({to_second.x(), to_second.y()}).front();
    REQUIRE(objects_on_bed(1) == 1);
    scene_interactor.set_bed_locked(bed_ref(0), true);

    select({second});
    CHECK_FALSE(Scene::is_selection_locked(scene_interactor));
    CHECK(Scene::is_selection_shape_locked(scene_interactor));

    const Vec3d before = offset(second);
    move(MOVE);
    CHECK(offset(second).isApprox(before + MOVE));

    // The scale tool changes the parts of the object, which the locked copy shares.
    const Transform3d part = object(first).volumes.front()->get_matrix();
    Transform3d scale      = Transform3d::Identity();
    scale.scale(2.);
    Scene::TransformMemento memento;
    memento.forced_volume_mode = true;
    scene_interactor.transform_selection(scale.matrix(), memento);
    scene_interactor.finalize_transform_selection(memento, false);
    CHECK(object(first).volumes.front()->get_matrix().isApprox(part));

    Transform3d tilt = Transform3d::Identity();
    tilt.rotate(Eigen::AngleAxisd(0.5, Vec3d::UnitX()));
    scene_interactor.transform_selection(tilt.matrix());
    CHECK(object(first).volumes.front()->get_matrix().isApprox(part));

    scene_interactor.mirror_selection(Domain::Axis::X);
    CHECK(object(first).volumes.front()->mirror_axes() == Domain::MirrorAxes{});
}

TEST_CASE_METHOD(LockFixture, "Center does not move objects onto a locked bed", "[scene]")
{
    const ElementRef box = add_box({-500., -500., 0.});
    REQUIRE(Scene::center_on_bed_offset(scene_interactor));
    scene_interactor.set_bed_locked(bed_ref(0), true);
    select({box});
    CHECK_FALSE(Scene::center_on_bed_offset(scene_interactor));
}

TEST_CASE_METHOD(LockFixture, "The lock of a bed is saved in the project", "[scene]")
{
    scene_interactor.add_bed_instance(container().id().id);
    add_box(on_bed(0, {0., 0., 0.}));
    add_box(on_bed(1, {0., 0., 0.}));
    scene_interactor.set_bed_locked(bed_ref(1), true);

    const Tests::TestTempDir temp_dir;
    const boost::filesystem::path file_path = temp_dir.path() / "locked_bed.3mf";
    store_3mf(file_path.string(), project_interactor.selected_project());

    const Domain::SelectionId first_project = project_interactor.selected_project_id();
    project_interactor.load_project(file_path);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (project_interactor.selected_project_id() == first_project
           && std::chrono::steady_clock::now() < deadline)
    {
        dispatcher.dispatch_enqueued();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE(project_interactor.selected_project_id() != first_project);

    REQUIRE(container().bed_instances().size() == 2);
    REQUIRE(objects_on_bed(0) == 1);
    REQUIRE(objects_on_bed(1) == 1);
    CHECK_FALSE(container().bed_instances()[0]->locked);
    CHECK_FALSE(container().bed_instances()[0]->model_instances.front()->locked);
    CHECK(container().bed_instances()[1]->locked);
    CHECK(container().bed_instances()[1]->model_instances.front()->locked);
}
