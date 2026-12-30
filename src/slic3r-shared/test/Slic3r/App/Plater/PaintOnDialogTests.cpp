#include <catch2/catch_test_macros.hpp>

#include "Slic3r/App/Plater/PaintOnFuzzySkinDialog.hpp"
#include "Slic3r/App/Plater/PaintOnSeamsDialog.hpp"
#include "Slic3r/App/Plater/PaintOnSupportsDialog.hpp"

#include <Slic3r/App/Yoga/TestUtils/ImGuiFixture.hpp>

using namespace Slic3r::App::Plater;

TEST_CASE_METHOD(ImGuiFixture, "The painting dialogs can be created", "[PaintOnDialog]")
{
    PaintOnSeamsDialog seams;
    PaintOnSupportsDialog supports;
    PaintOnFuzzySkinDialog fuzzy_skin;
}
