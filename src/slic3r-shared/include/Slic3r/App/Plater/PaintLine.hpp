///|/ Copyright (c) preFlight 2024 - 2026 oozeBot R&D @oozebot
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#pragma once

#include "Slic3r/App/Scene/Camera.hpp"
#include "Slic3r/Domain/Color.hpp"
#include "Slic3r/Domain/Point.hpp"

#include <memory>
#include <optional>

namespace Slic3r::App::Render {
class Device;
class Geometry;
} // namespace Slic3r::App::Render

namespace Slic3r::App::Scene {
class Node;
class Scene;
} // namespace Slic3r::App::Scene

namespace Slic3r::App::Plater {

/**
 * @brief The mouse position that shows a world position. It is the inverse of Camera::ray_at().
 */
Domain::Vec2d mouse_position_of(const Scene::Camera& camera, const Domain::Vec3d& world_position);

/**
 * @brief The end of a line that is close to vertical, moved above or below the start.
 * @return std::nullopt when the line is more than 5 degrees from the Z axis of the world.
 */
std::optional<Domain::Vec3d>
snap_to_vertical(const Domain::Vec3d& start, const Domain::Vec3d& end);

/**
 * @brief Scene node that shows a line on top of all objects.
 */
class PaintLinePreview
{
public:
    PaintLinePreview();
    ~PaintLinePreview();

    void init_node(Render::Device& device, Scene::Scene& scene, Scene::Node& parent_node);
    void show(const Domain::Vec3d& start, const Domain::Vec3d& end, const Domain::ColorRGBA& color);
    void hide();

private:
    Render::Device* m_device = nullptr;
    Scene::Node* m_node      = nullptr;
    std::unique_ptr<Render::Geometry> m_geometry;
};

} // namespace Slic3r::App::Plater
