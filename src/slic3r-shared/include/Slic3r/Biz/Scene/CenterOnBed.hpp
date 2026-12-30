#pragma once

#include <optional>

#include "Slic3r/Domain/Types.hpp"

namespace Slic3r::Biz::Scene {

class SceneInteractor;

/**
 * @brief Computes the move that centers the selected instances on their bed as a group.
 *
 * The target is the bed all the selected instances are placed on. When there is no such bed, it is
 * the last selected bed.
 *
 * @return The move in the XY plane, in world coordinates. No value when whole instances are not
 * selected, when a wipe tower or a locked object is selected, when the target is locked, or when the
 * instances are centered already.
 */
std::optional<Domain::Vec2d> center_on_bed_offset(const SceneInteractor& scene_interactor);

} // namespace Slic3r::Biz::Scene
