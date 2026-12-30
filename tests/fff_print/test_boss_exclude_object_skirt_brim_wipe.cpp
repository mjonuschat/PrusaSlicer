#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <cstdlib>
#include <regex>
#include <string>
#include <vector>

#include "Slic3r/Biz/Algorithms/ModelObject.hpp"
#include "Slic3r/Biz/Algorithms/ModelVolume.hpp"
#include "Slic3r/Biz/Slicing/BackgroundProcess.hpp"
#include "Slic3r/Domain/Preset/HwConfig.hpp"
#include "libslic3r/Print.hpp"
#include "test_data.hpp"

using namespace Slic3r;
using Test::TestConfig;
using Domain::VolumeSettings;
using Biz::Algorithms::ModelObject::add_volume;
using Biz::Algorithms::ModelObject::ensure_on_bed;
using Biz::Algorithms::ModelVolume::translate;

namespace {

void add_object(
    Domain::Model &model, const std::string &name, const int extruder, const Vec3d &offset = Vec3d::Zero()
)
{
    Domain::ModelObject *object = model.add_object();
    object->name = name;
    Domain::ModelVolume *volume = add_volume(object, Test::mesh(Test::TestMesh::cube_20x20x20));
    translate(*volume, offset);

    VolumeSettings volume_settings;
    volume_settings.overrides.set("extruder", extruder);
    volume->volume_settings = volume_settings;

    object->add_instance();
    ensure_on_bed(*object);
}

std::string slice_model(Domain::Model &model, const TestConfig &config)
{
    Domain::Bed model_bed;
    Domain::BedInstance bed_instance{model_bed};
    for (const Domain::ModelObject *object : model.objects)
        for (Domain::ModelInstance *instance : object->instances)
            bed_instance.model_instances.push_back(instance);

    Print print;
    auto preset_metadata = Test::create_dummy_selected_preset_metadata(Test::create_dummy_hw_config(2));
    auto metadata = Biz::Slicing::build_gcode_metadata({}, preset_metadata, config);
    print.update(
        model,
        config,
        bed_instance,
        preset_metadata,
        Biz::Slicing::build_metadata_serializer(metadata, preset_metadata, config)
    );
    print.validate();
    return Test::gcode(print);
}

std::string definition_line(const std::string& gcode, const std::string& name)
{
    const size_t start = gcode.find("EXCLUDE_OBJECT_DEFINE NAME='" + name + "'");
    REQUIRE(start != std::string::npos);
    return gcode.substr(start, gcode.find('\n', start) - start);
}

std::vector<Vec2d> polygon_points(const std::string& line)
{
    static const std::regex pair{R"(\[(-?[0-9.]+),(-?[0-9.]+)\])"};
    std::vector<Vec2d> points;
    for (std::sregex_iterator it{line.begin(), line.end(), pair}, end; it != end; ++it)
        points.emplace_back(std::stod((*it)[1]), std::stod((*it)[2]));
    return points;
}

// Gives both SVG fill rules: non-zero fills where the winding number is not 0,
// even-odd where it is odd.
int winding_number(const std::vector<Vec2d>& polygon, const Vec2d& point)
{
    int winding = 0;
    for (size_t i = 0; i < polygon.size(); ++i) {
        const Vec2d& a = polygon[i];
        const Vec2d& b = polygon[(i + 1) % polygon.size()];
        if ((a.y() <= point.y()) != (b.y() <= point.y())
            && a.x() + (point.y() - a.y()) / (b.y() - a.y()) * (b.x() - a.x()) > point.x())
            winding += b.y() > a.y() ? 1 : -1;
    }
    return winding;
}

} // namespace

TEST_CASE(
    "Skirt and wipe tower are declared but never wrapped as excludable under Klipper firmware labeling",
    "[LabelObjects]"
)
{
    TestConfig config{2};
    config.printer.items.opt("gcode_flavor").set(Domain::GCodeFlavor::gcfKlipper);
    config.print.items.opt("gcode_label_objects").set(Domain::LabelObjectsStyle::Firmware);
    config.print.items.opt("gcode_comments").set(true);
    config.print.items.opt("wipe_tower").set(true);
    config.print.items.opt("skirts").set(2);
    config.print.items.opt("skirt_height").set(1);

    Domain::Model model;
    add_object(model, "cube_extruder_1", 1);
    add_object(model, "cube_extruder_2", 2, {30.0, 0.0, 0.0});

    const std::string gcode{slice_model(model, config)};

    SECTION("Skirt/Brim and Wipe Tower are declared to the host") {
        CHECK(gcode.find("EXCLUDE_OBJECT_DEFINE NAME='ZZ_Skirt_Brim'") != std::string::npos);
        CHECK(gcode.find("EXCLUDE_OBJECT_DEFINE NAME='Wipe_Tower'") != std::string::npos);
    }

    SECTION("Skirt/Brim and Wipe Tower are never wrapped as excludable") {
        CHECK(gcode.find("EXCLUDE_OBJECT_START NAME='ZZ_Skirt_Brim'") == std::string::npos);
        CHECK(gcode.find("EXCLUDE_OBJECT_START NAME='Wipe_Tower'") == std::string::npos);
    }

    SECTION("Skirt/Brim is a 1 mm ring that leaves the objects uncovered")
    {
        const std::vector<Vec2d> ring = polygon_points(definition_line(gcode, "ZZ_Skirt_Brim"));
        REQUIRE(ring.size() > 6);

        Vec2d min = ring.front();
        Vec2d max = ring.front();
        for (const Vec2d& point : ring) {
            min = min.cwiseMin(point);
            max = max.cwiseMax(point);
        }
        const Vec2d center = (min + max) / 2.;

        CHECK(winding_number(ring, center) == 0);

        // The counter-clockwise outer loop ends where the list returns to its first point.
        const auto outer_end = std::find(ring.begin() + 1, ring.end(), ring.front());
        REQUIRE(outer_end != ring.end());

        size_t long_edges = 0;
        for (auto it = ring.begin(); it != outer_end; ++it) {
            const Vec2d edge = *(it + 1) - *it;
            if (edge.norm() < 5.)
                continue;
            ++long_edges;
            const Vec2d middle = *it + edge / 2.;
            const Vec2d inward = Vec2d{-edge.y(), edge.x()}.normalized();
            CHECK(std::abs(winding_number(ring, middle + 0.5 * inward)) == 1);
            CHECK(winding_number(ring, middle + 1.5 * inward) == 0);
        }
        CHECK(long_edges >= 4);
    }

    SECTION("Only Skirt/Brim has no center, so no cancel icon appears inside the ring")
    {
        CHECK(definition_line(gcode, "ZZ_Skirt_Brim").find("CENTER=") == std::string::npos);
        CHECK(definition_line(gcode, "Wipe_Tower").find("CENTER=") != std::string::npos);
    }
}
