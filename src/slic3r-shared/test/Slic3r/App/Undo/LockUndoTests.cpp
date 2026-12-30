#include "Slic3r/App/Plater/ThumbnailImageGenerator.hpp"
#include "Slic3r/App/Platform/StdMainThreadDispatcher.hpp"
#include "Slic3r/App/Scene/IGizmo.hpp"
#include "Slic3r/App/Scene/IGizmoController.hpp"
#include "Slic3r/App/Undo/Store.hpp"
#include "Slic3r/Biz/Algorithms/TriangleMesh.hpp"
#include "Slic3r/Biz/ObjectList/ObjectListInteractor.hpp"
#include "Slic3r/Biz/ProjectInteractor.hpp"
#include "Slic3r/Directories.hpp"
#include "Slic3r/TestUtils/AppInstanceMessageHandlerScope.hpp"
#include "Slic3r/TestUtils/JobManagerScope.hpp"
#include "Slic3r/TestUtils/ScopedThreadDispatcher.hpp"
#include "Slic3r/Log.hpp"
#include "Slic3r/TestUtils/TestData.hpp"
#include "Slic3r/TestUtils/TestTempDir.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace Slic3r;

namespace {

struct NoTools final : App::Scene::IGizmoController
{
    void deactivate_current_tool() override {}
    void activate_tool(App::Scene::ToolType) override {}
    App::Scene::ToolType current_tool_type() const override { return App::Scene::ToolType::None; }
    App::Undo::ToolsState tools_state() const override { return {}; }
    void set_tools_state(const App::Undo::ToolsState&) override {}
    App::Scene::NodePickResults repick() const override { return {}; }
};

struct LockUndoFixture
{
    LockUndoFixture()
    {
        // The undo store starts a backup of the project, which goes to the data directory.
        set_data_dir(data_dir.path().string());
        project_interactor.preset_interactor().load_preset_bundle(
            Biz::Preset::IO::BundlePaths::make_test_runtime(Tests::get_datadir())
        );
        auto store = std::make_unique<App::Undo::Store>(project_interactor);
        undo       = store.get();
        undo->set_gizmo_controller(&no_tools);
        project_interactor.set_undo_provider(std::move(store));
        project_interactor.new_project();
        dispatcher.dispatch_enqueued();
    }

    Tests::TestTempDir data_dir;
    NoTools no_tools;
    Domain::Workbench workbench;
    App::Platform::StdMainThreadDispatcher dispatcher;
    Tests::AppInstanceMessageHandlerScope app_instance_message_handler_scope{dispatcher};
    Tests::JobManagerScope job_manager_scope{dispatcher};
    App::Plater::ThumbnailImageGenerator thumbnail_image_generator;
    Biz::ProjectInteractor project_interactor{workbench, dispatcher, thumbnail_image_generator};
    Biz::Scene::SceneInteractor& scene_interactor{project_interactor.scene_interactor()};
    Tests::ScopedThreadDispatcher thread_dispatcher{dispatcher};
    App::Undo::Store* undo{nullptr};

    const Domain::BedInstance& bed(std::size_t index = 0)
    {
        return *project_interactor.selected_project()
                    .config_containers()
                    .front()
                    ->bed_instances()
                    .at(index);
    }

    const Biz::ObjectList::Bed& bed_row(std::size_t index = 0)
    {
        return scene_interactor.object_list_interactor()
            .printer_groups(project_interactor.selected_project_id())
            .lock()
            ->at(0)
            .beds_list->at(index);
    }

    Domain::BedRef bed_ref(std::size_t index = 0)
    {
        return {project_interactor.selected_config_container_id(), bed(index).id().id};
    }
};

} // namespace

TEST_CASE_METHOD(LockUndoFixture, "Undo and redo restore the lock of an object", "[undo]")
{
    const Domain::ElementRef box =
        scene_interactor.new_object_from_mesh(Biz::Algorithms::TriangleMesh::make_cube(20., 20., 5.))
            .front();
    undo->take_snapshot(Biz::UndoSnapshotType::AddCube);
    scene_interactor.set_object_locked(box, true);
    undo->take_snapshot(Biz::UndoSnapshotType::Lock);

    const auto is_locked = [&]()
    { return project_interactor.selected_project().model().objects.front()->locked; };

    undo->select_snapshot(Biz::UndoSnapshotSelection::Prev{});
    CHECK_FALSE(is_locked());
    undo->select_snapshot(Biz::UndoSnapshotSelection::Next{});
    CHECK(is_locked());
}

TEST_CASE_METHOD(LockUndoFixture, "Undo and redo restore the lock of a bed", "[undo]")
{
    scene_interactor.new_object_from_mesh(Biz::Algorithms::TriangleMesh::make_cube(20., 20., 5.));
    undo->take_snapshot(Biz::UndoSnapshotType::AddCube);
    REQUIRE(bed().model_instances.size() == 1);
    scene_interactor.set_bed_locked(bed_ref(), true);
    undo->take_snapshot(Biz::UndoSnapshotType::Lock);

    undo->select_snapshot(Biz::UndoSnapshotSelection::Prev{});
    CHECK_FALSE(bed().locked);
    CHECK_FALSE(bed_row().locked);
    CHECK_FALSE(bed().model_instances.front()->locked);
    undo->select_snapshot(Biz::UndoSnapshotSelection::Next{});
    CHECK(bed().locked);
    CHECK(bed_row().locked);
    CHECK(bed().model_instances.front()->locked);
}

TEST_CASE_METHOD(LockUndoFixture, "Undo and redo restore the name of a bed", "[undo]")
{
    const std::string default_name{bed().name()};
    scene_interactor.set_bed_name(bed_ref(), "Front");
    undo->take_snapshot(Biz::UndoSnapshotType::RenameBed);

    undo->select_snapshot(Biz::UndoSnapshotSelection::Prev{});
    CHECK(bed().name() == default_name);
    CHECK(bed_row().name == default_name);
    undo->select_snapshot(Biz::UndoSnapshotSelection::Next{});
    CHECK(bed().name() == "Front");
    CHECK(bed_row().name == "Front");
}

TEST_CASE_METHOD(LockUndoFixture, "Undoing the deletion of a bed restores its name", "[undo]")
{
    scene_interactor.add_bed_instance(project_interactor.selected_config_container_id());
    undo->take_snapshot(Biz::UndoSnapshotType::AddBed);
    scene_interactor.set_bed_name(bed_ref(1), "Back");
    undo->take_snapshot(Biz::UndoSnapshotType::RenameBed);
    scene_interactor.remove_bed_instance(bed_ref(1));
    undo->take_snapshot(Biz::UndoSnapshotType::DeleteBed);

    undo->select_snapshot(Biz::UndoSnapshotSelection::Prev{});
    CHECK(bed(1).name() == "Back");
    CHECK(bed_row(1).name == "Back");
}
