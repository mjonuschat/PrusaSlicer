#pragma once

#include "Slic3r/Biz/IUndoProvider.hpp"
#include "Slic3r/Domain/ElementRef.hpp"

namespace Slic3r::Domain {
class ModelObject;
class Project;
} // namespace Slic3r::Domain

namespace Slic3r::Biz::Scene {

class SceneInteractor;

/**
 * @brief Whether the element must keep its place.
 *
 * In a locked object the instances and the solid parts are locked. Modifiers, support blockers and
 * enforcers, and negative volumes are not, because a new one has to be put in place.
 */
bool is_locked(const Domain::Project& project, const Domain::ElementRef& element);

/**
 * @return The type of the undo snapshot to take after locking or unlocking.
 */
UndoSnapshotType lock_snapshot_type(bool is_locked);

/**
 * @brief Whether the selection contains a locked element. Such a selection does not move at all,
 * which keeps its layout.
 */
bool is_selection_locked(const SceneInteractor& scene_interactor);

} // namespace Slic3r::Biz::Scene
