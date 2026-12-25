#include <algorithm>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "libslic3r/Fill/Fill.hpp"
#include "libslic3r/Layer.hpp"
#include "libslic3r/Print.hpp"
#include "libslic3r/Surface.hpp"

#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;

// group_fills() trims each fill by the fills before it, so the order is part
// of the slicing result. Upstream puts an internal solid fill before a sparse
// fill of the same extruder.
TEST_CASE("group_fills() orders an internal solid fill before a sparse fill", "[boss][fill]")
{
    TestConfig config;
    config.print.items.opt("skirts").set(0);
    config.print.items.opt("fill_density").set(Domain::Percentage{15.0});
    config.print.items.opt("fill_pattern").set(Domain::InfillPattern::ipGyroid);

    Print print;
    Slic3r::Test::init_and_process_print({TestMesh::pyramid}, print, config);

    bool found_both = false;
    for (const Layer *layer : print.get_object(0)->layers()) {
        const std::vector<SurfaceFill> fills = group_fills(*layer);
        const auto index_of = [&fills](SurfaceType type) {
            const auto it = std::find_if(fills.begin(), fills.end(),
                                         [type](const SurfaceFill &fill) { return fill.surface.surface_type == type; });
            return it - fills.begin();
        };
        const auto solid  = index_of(stInternalSolid);
        const auto sparse = index_of(stInternal);
        if (solid == std::ptrdiff_t(fills.size()) || sparse == std::ptrdiff_t(fills.size()))
            continue;
        found_both = true;
        REQUIRE(fills[solid].params.pattern == Domain::InfillPattern::ipMonotonic);
        REQUIRE(solid < sparse);
    }

    REQUIRE(found_both);
}
