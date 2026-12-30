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
 * The lock of an object applies to all its instances and to its solid parts. Modifiers, support
 * blockers and enforcers, and negative volumes are not locked, because a new one has to be put in
 * place. The lock of a bed applies to its wipe tower and to the instances on it.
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

/**
 * @brief Whether the object or one of its instances is locked.
 */
bool is_shape_locked(const Domain::ModelObject& object);

/**
 * @brief Whether the shape of a selected element must not change.
 *
 * All instances of an object share its shape. One locked instance locks it for the other ones.
 */
bool is_selection_shape_locked(const SceneInteractor& scene_interactor);

} // namespace Slic3r::Biz::Scene
