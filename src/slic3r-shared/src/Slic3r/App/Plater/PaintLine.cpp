///|/ Copyright (c) preFlight 2024 - 2026 oozeBot R&D @oozebot
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "Slic3r/App/Plater/PaintLine.hpp"

#include "Slic3r/App/Plater/PlaterSceneLayer.hpp"
#include "Slic3r/App/Render/Device.hpp"
#include "Slic3r/App/Render/GeometryBuilder.hpp"
#include "Slic3r/App/Scene/MeshRenderNodeComponent.hpp"
#include "Slic3r/App/Scene/NodeBuilder.hpp"
#include "Slic3r/App/Scene/Scene.hpp"
#include "Slic3r/Math.hpp"

#include <cmath>

namespace Slic3r::App::Plater {

using Domain::ColorRGBA;
using Domain::Vec2d;
using Domain::Vec3d;

namespace {
constexpr double VerticalSnapAngleDegrees = 5.;

Render::Material flat_material(Render::Device& device, const ColorRGBA& color)
{
    return Render::Material{}
        .set_shader(device.context().shader_manager().shader("flat"))
        .set_uniform("uniform_color", color);
}
}

Vec2d mouse_position_of(const Scene::Camera& camera, const Vec3d& world_position)
{
    const Vec3d ndc{camera.project_to_ndc(world_position)};
    const Render::Rect& viewport{camera.viewport()};

    return {
        viewport.x + 0.5 * (ndc.x() + 1.) * viewport.width,
        viewport.y + 0.5 * (1. - ndc.y()) * viewport.height
    };
}

std::optional<Vec3d> snap_to_vertical(const Vec3d& start, const Vec3d& end)
{
    const Vec3d line{end - start};
    const double length{line.norm()};
    if (length < Domain::EPSILON
        || std::abs(line.z()) < length * std::cos(Slic3r::deg2rad(VerticalSnapAngleDegrees)))
    {
        return std::nullopt;
    }

    return Vec3d{start.x(), start.y(), end.z()};
}

PaintLinePreview::PaintLinePreview()  = default;
PaintLinePreview::~PaintLinePreview() = default;

void PaintLinePreview::init_node(Render::Device& device, Scene::Scene& scene, Scene::Node& parent_node)
{
    m_device   = &device;
    m_geometry = std::make_unique<Render::Geometry>(device);

    Scene::NodeBuilder builder{scene};
    builder.set_debug_name("PaintOnGizmoBase - Line preview node")
        .set_mesh(
            m_geometry.get(),
            flat_material(device, ColorRGBA::WHITE()),
            int(PlaterSceneLayer::AlwaysOnTop)
        )
        .set_enabled(false);

    std::unique_ptr<Scene::Node> node = builder.build();
    m_node                            = node.get();
    scene.add_child(node.release(), &parent_node);
}

void PaintLinePreview::show(const Vec3d& start, const Vec3d& end, const ColorRGBA& color)
{
    ASSERT(m_node != nullptr);

    auto* render_component =
        dynamic_cast<Scene::MeshRenderNodeComponent*>(m_node->render_component());
    ASSERT(render_component != nullptr);

    std::unique_ptr<Render::Geometry> geometry = Render::geometry_from_lines(
        *m_device,
        std::vector<Domain::Vec3f>{start.cast<float>(), end.cast<float>()}
    );
    render_component->set_geometry(geometry.get());
    m_geometry = std::move(geometry);

    render_component->replace_material(flat_material(*m_device, color));
    m_node->set_enabled(true);
}

void PaintLinePreview::hide()
{
    if (m_node != nullptr) {
        m_node->set_enabled(false);
    }
}

} // namespace Slic3r::App::Plater
