#include "boss/test-fixtures/bridge-fill-fixture/BridgeFillFixtureFeature.hpp"

#include "Slic3r/Domain/ConfigDef.hpp"
#include "Slic3r/Domain/ConfigDefUtils.hpp"

namespace Slic3r::Boss::Test {

void BridgeFillFixtureFeature::register_config(Domain::ConfigDefinitions& defs)
{
    using namespace Slic3r::Domain;

    // Both default to off so this fixture is inert for every other test built
    // against the fixture composition.
    ConfigItemDef* lines = defs.add("boss_test_bridge_fill_lines", typeid(bool));
    lines->location = FDMConfigLocation::Print;
    lines->category = ConfigItemDef::Category::Hidden;
    lines->init_fn  = init_with(false);

    ConfigItemDef* reverse = defs.add("boss_test_bridge_fill_reverse", typeid(bool));
    reverse->location = FDMConfigLocation::Print;
    reverse->category = ConfigItemDef::Category::Hidden;
    reverse->init_fn  = init_with(false);
}

} // namespace Slic3r::Boss::Test
