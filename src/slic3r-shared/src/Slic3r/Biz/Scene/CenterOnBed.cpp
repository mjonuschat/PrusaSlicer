#include "Slic3r/Biz/Scene/CenterOnBed.hpp"

#include "Slic3r/Biz/Algorithms/BoundingBox.hpp"
#include "Slic3r/Biz/Algorithms/ModelObject.hpp"
#include "Slic3r/Biz/Algorithms/Point.hpp"
#include "Slic3r/Biz/Scene/Lock.hpp"
#include "Slic3r/Biz/Scene/SceneInteractor.hpp"
#include "Slic3r/Domain/Project.hpp"

#include <algorithm>
#include <set>

namespace Slic3r::Biz::Scene {

namespace {

using Instances = std::set<const Domain::ModelInstance*>;

Domain::BedRef find_target_bed(const SceneInteractor& scene_interactor, const Instances& instances)
{
    for (const auto& container : scene_interactor.selected_project_config_containers()) {
        for (const auto& bed_instance : container->bed_instances()) {
            const auto& placed = bed_instance->model_instances;
            const auto placed_count = std::ranges::count_if(
                placed,
                [&instances](const Domain::ModelInstance* instance) { return instances.contains(instance); }
            );
            if (static_cast<std::size_t>(placed_count) == instances.size()) {
                return {container->id().id, bed_instance->id().id};
            }
        }
    }
    return scene_interactor.bed_selection().last_selected_bed();
}

} // namespace

std::optional<Domain::Vec2d> center_on_bed_offset(const SceneInteractor& scene_interactor)
{
    const ObjectSelection& selection = scene_interactor.object_selection();
    if (selection.empty() || selection.mode != SelectionMode::Instance || selection.contains_wipe_tower()
        || is_selection_locked(scene_interactor))
    {
        return std::nullopt;
    }

    const Domain::Project& project = scene_interactor.selected_project();
    Instances instances;
    Domain::BoundingBox3d bounding_box;
    for (const Domain::ElementRef& element : selection.elements) {
        const Domain::ModelInstance* instance =
            project.find_instance_by_id(element.object_id, element.instance_id);
        instances.insert(instance);
        bounding_box = Algorithms::BoundingBox::merge(
            bounding_box,
            Algorithms::ModelObject::instance_bounding_box(
                *project.find_object_by_id(element.object_id), *instance
            )
        );
    }

    const Domain::BedRef target = find_target_bed(scene_interactor, instances);
    const Domain::ConfigContainer* container = project.find_config_container(target.config_container_id);
    if (container == nullptr) {
        return std::nullopt;
    }
    const Domain::BedInstance& bed_instance = container->find_bed_instance(target.instance_id);
    if (bed_instance.locked) {
        return std::nullopt;
    }
    const Domain::Vec2d bed_center = container->bed().center()
        + Algorithms::Point::to_2d(bed_instance.transformation.get_offset());

    const Domain::Vec2d offset =
        bed_center - Algorithms::Point::to_2d(Algorithms::BoundingBox::center(bounding_box));
    if (offset.cwiseAbs().maxCoeff() < Domain::EPSILON) {
        return std::nullopt;
    }
    return offset;
}

} // namespace Slic3r::Biz::Scene
