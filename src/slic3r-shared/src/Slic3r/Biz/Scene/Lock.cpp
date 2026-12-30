#include "Slic3r/Biz/Scene/Lock.hpp"

#include "Slic3r/Biz/Scene/SceneInteractor.hpp"
#include "Slic3r/Domain/Model.hpp"
#include "Slic3r/Domain/Project.hpp"

#include <algorithm>

namespace Slic3r::Biz::Scene {

bool is_locked(const Domain::Project& project, const Domain::ElementRef& element)
{
    if (element.is_wipe_tower()) {
        return false;
    }
    const Domain::ModelObject* object = project.find_object_by_id(element.object_id);
    if (object == nullptr || !object->locked) {
        return false;
    }
    if (!element.has_volume()) {
        return true;
    }
    const Domain::ModelVolume* volume =
        project.find_volume_by_id(element.object_id, element.volume_id);
    return volume != nullptr && volume->is_model_part();
}

UndoSnapshotType lock_snapshot_type(bool is_locked)
{
    return is_locked ? UndoSnapshotType::Lock : UndoSnapshotType::Unlock;
}

bool is_selection_locked(const SceneInteractor& scene_interactor)
{
    const Domain::Project& project = scene_interactor.selected_project();
    return std::ranges::any_of(
        scene_interactor.object_selection().elements,
        [&project](const Domain::ElementRef& element) { return is_locked(project, element); }
    );
}

} // namespace Slic3r::Biz::Scene
