#include <catch2/catch_test_macros.hpp>

#include "Slic3r/App/Plater/PaintLine.hpp"
#include "Slic3r/App/Scene/Ray.hpp"

using namespace Slic3r;
using Slic3r::App::Plater::mouse_position_of;
using Slic3r::App::Plater::snap_to_vertical;
using Slic3r::Domain::Vec2d;
using Slic3r::Domain::Vec3d;

TEST_CASE("The ray at the mouse position of a point goes through the point", "[PaintLine]")
{
    App::Scene::Camera camera;
    camera.set_viewport({100, 50, 800, 600});

    // Off the view axis, so that a flipped Y axis misses the point.
    const Vec3d point{camera.position() + 100. * camera.forward() + 10. * camera.right() + 7. * camera.up()};
    const Vec2d mouse{mouse_position_of(camera, point)};
    const App::Scene::Ray ray{camera.ray_at(mouse.x(), mouse.y())};

    CHECK((point - ray.origin).cross(ray.direction.normalized()).norm() < 1e-6);
}

TEST_CASE("A line within 5 degrees of the Z axis snaps to vertical", "[PaintLine]")
{
    const Vec3d start{1., 2., 3.};

    const std::optional<Vec3d> up{snap_to_vertical(start, {1.5, 2., 13.})};
    REQUIRE(up.has_value());
    CHECK(*up == Vec3d{1., 2., 13.});

    const std::optional<Vec3d> down{snap_to_vertical(start, {1., 2.5, -7.})};
    REQUIRE(down.has_value());
    CHECK(*down == Vec3d{1., 2., -7.});
}

TEST_CASE("A line more than 5 degrees from the Z axis does not snap", "[PaintLine]")
{
    const Vec3d start{1., 2., 3.};

    CHECK_FALSE(snap_to_vertical(start, {2., 2., 13.}).has_value());
    CHECK_FALSE(snap_to_vertical(start, {11., 2., 3.}).has_value());
    CHECK_FALSE(snap_to_vertical(start, start).has_value());
}
