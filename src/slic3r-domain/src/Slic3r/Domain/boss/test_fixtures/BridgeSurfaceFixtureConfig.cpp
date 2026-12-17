#include "boss/test-fixtures/bridge-surface-fixture/BridgeSurfaceFixtureFeature.hpp"

#include "Slic3r/Domain/ConfigDef.hpp"
#include "Slic3r/Domain/ConfigDefUtils.hpp"

namespace Slic3r::Boss::Test {

void BridgeSurfaceFixtureFeature::register_config(Domain::ConfigDefinitions& defs)
{
    using namespace Slic3r::Domain;

    // Both default to off so this fixture is inert for every other test built
    // against the fixture composition.
    ConfigItemDef* grow = defs.add("boss_test_bridge_surface_grow", typeid(bool));
    grow->location = FDMConfigLocation::Print;
    grow->category = ConfigItemDef::Category::Hidden;
    grow->init_fn  = init_with(false);

    ConfigItemDef* no_filter = defs.add("boss_test_bridge_surface_no_filter", typeid(bool));
    no_filter->location = FDMConfigLocation::Print;
    no_filter->category = ConfigItemDef::Category::Hidden;
    no_filter->init_fn  = init_with(false);
}

} // namespace Slic3r::Boss::Test
