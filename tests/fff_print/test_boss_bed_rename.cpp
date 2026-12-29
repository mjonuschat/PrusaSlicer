#include <catch2/catch_test_macros.hpp>

#include "libslic3r/Print.hpp"
#include "Slic3r/Biz/Algorithms/Model.hpp"
#include "Slic3r/Biz/Algorithms/ModelObject.hpp"
#include "Slic3r/Biz/Slicing/BackgroundProcess.hpp"

#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;
using Biz::Algorithms::ModelObject::add_volume;

TEST_CASE("Print::update reports a change only when the bed name changes", "[Print][bed_name]")
{
    TestConfig config;
    config.printer.items.opt("start_gcode").set("; bed={bed_name}");

    Domain::Model model;
    Domain::ModelObject* object{model.add_object()};
    add_volume(object, mesh(TestMesh::cube_20x20x20));
    object->add_instance();
    Biz::Algorithms::ModelObject::ensure_on_bed(*object);
    Biz::Algorithms::Model::center_instances_around_point(model, {100, 100});

    const auto metadata{create_dummy_selected_preset_metadata(config.hw_config)};
    const auto gcode_metadata{Biz::Slicing::build_gcode_metadata({}, metadata, config)};
    Domain::Bed bed;
    Domain::BedInstance bed_instance{bed};
    bed_instance.model_instances.push_back(object->instances.front());
    bed_instance.set_custom_name("Old name");

    Print print;
    const auto update = [&]() {
        return print.update(
            model,
            config,
            bed_instance,
            metadata,
            Biz::Slicing::build_metadata_serializer(gcode_metadata, metadata, config)
        );
    };

    update();
    print.validate();
    CHECK(Test::contains(Test::gcode(print), "; bed=Old name"));
    REQUIRE(print.is_step_done(psGCodeExport));

    update();
    CHECK(print.is_step_done(psGCodeExport));

    bed_instance.set_custom_name("New name");
    const auto result{update()};

    CHECK(std::holds_alternative<Biz::Slicing::ApplyStatus::Changed>(result.status));
    CHECK_FALSE(print.is_step_done(psGCodeExport));
    CHECK(Test::contains(Test::gcode(print), "; bed=New name"));
}
