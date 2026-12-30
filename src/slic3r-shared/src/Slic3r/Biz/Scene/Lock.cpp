#include "Slic3r/Biz/Scene/Lock.hpp"

#include "Slic3r/Biz/Scene/SceneInteractor.hpp"
#include "Slic3r/Domain/Model.hpp"
#include "Slic3r/Domain/Project.hpp"

#include <algorithm>

namespace Slic3r::Biz::Scene {

bool is_shape_locked(const Domain::ModelObject& object)
{
    return object.locked
        || std::ranges::any_of(
            object.instances,
            [](const Domain::ModelInstance* instance) { return instance->locked; }
        );
}

bool is_locked(const Domain::Project& project, const Domain::ElementRef& element)
{
    if (element.is_wipe_tower()) {
        const Domain::BedInstance* bed =
            project.find_bed_instance_by_id(element.wipe_tower_id.bed_instance_id);
        return bed != nullptr && bed->locked;
    }
    const Domain::ModelObject* object = project.find_object_by_id(element.object_id);
    if (object == nullptr) {
        return false;
    }
    if (element.has_volume()) {
        const Domain::ModelVolume* volume =
            project.find_volume_by_id(element.object_id, element.volume_id);
        return volume != nullptr && volume->is_model_part() && is_shape_locked(*object);
    }
    const Domain::ModelInstance* instance =
        project.find_instance_by_id(element.object_id, element.instance_id);
    return object->locked || (instance != nullptr && instance->locked);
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

bool is_selection_shape_locked(const SceneInteractor& scene_interactor)
{
    if (is_selection_locked(scene_interactor)) {
        return true;
    }
    const Domain::Project& project = scene_interactor.selected_project();
    return std::ranges::any_of(
        scene_interactor.object_selection().elements,
        [&project](const Domain::ElementRef& element)
        {
            const Domain::ModelObject* object = project.find_object_by_id(element.object_id);
            return object != nullptr && !element.has_volume() && is_shape_locked(*object);
        }
    );
}

} // namespace Slic3r::Biz::Scene
