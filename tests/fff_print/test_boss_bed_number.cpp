#include <catch2/catch_test_macros.hpp>

#include "libslic3r/Print.hpp"
#include "Slic3r/Biz/Algorithms/Model.hpp"
#include "Slic3r/Biz/Algorithms/ModelObject.hpp"
#include "Slic3r/Biz/Slicing/BackgroundProcess.hpp"

#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;
using Biz::Algorithms::ModelObject::add_volume;

TEST_CASE("Custom G-code gets the number of the sliced bed", "[Print][bed_number]")
{
    TestConfig config;
    config.printer.items.opt("start_gcode").set("; bed={bed_number}");

    Domain::Model model;
    for (int i{0}; i < 2; ++i) {
        Domain::ModelObject* object{model.add_object()};
        add_volume(object, mesh(TestMesh::cube_20x20x20));
        object->add_instance();
        Biz::Algorithms::ModelObject::ensure_on_bed(*object);
    }
    Biz::Algorithms::Model::center_instances_around_point(model, {100, 100});

    const auto metadata{create_dummy_selected_preset_metadata(config.hw_config)};
    const auto gcode_metadata{Biz::Slicing::build_gcode_metadata({}, metadata, config)};
    Domain::Bed bed;
    Domain::BedInstance first{bed};
    Domain::BedInstance second{bed};
    first.set_index(1);
    second.set_index(2);
    first.model_instances.push_back(model.objects[0]->instances.front());
    second.model_instances.push_back(model.objects[1]->instances.front());

    const auto update = [&](Print& print, Domain::BedInstance& bed_instance) {
        return print.update(
            model,
            config,
            bed_instance,
            metadata,
            Biz::Slicing::build_metadata_serializer(gcode_metadata, metadata, config)
        );
    };

    Print first_print;
    update(first_print, first);
    first_print.validate();
    CHECK(Test::contains(Test::gcode(first_print), "; bed=01"));

    Print second_print;
    update(second_print, second);
    second_print.validate();
    CHECK(Test::contains(Test::gcode(second_print), "; bed=02"));
    REQUIRE(second_print.is_step_done(psGCodeExport));

    update(second_print, second);
    CHECK(second_print.is_step_done(psGCodeExport));

    // The first bed is removed, so the second bed becomes number 1.
    second.set_index(1);
    const auto result{update(second_print, second)};

    CHECK(std::holds_alternative<Biz::Slicing::ApplyStatus::Changed>(result.status));
    CHECK_FALSE(second_print.is_step_done(psGCodeExport));
    CHECK(Test::contains(Test::gcode(second_print), "; bed=01"));
}
