// src/slic3r-domain/src/Slic3r/Domain/boss/test_fixtures/ConfigFixtureConfig.cpp
#include "boss/test-fixtures/config-fixture/ConfigFixtureFeature.hpp"

#include "Slic3r/Domain/ConfigDef.hpp"
#include "Slic3r/Domain/ConfigDefUtils.hpp"

namespace Slic3r::Boss::Test {

namespace {

// The values differ from the positions in the list, so mixing up the two fails a test.
enum class FixtureMode
{
    First  = 10,
    Second = 20,
    Third  = 30
};

const Domain::EnumValueDefs& fixture_modes()
{
    static const Domain::EnumValueDefs modes{
        {static_cast<int>(FixtureMode::First), "first", "First"},
        {static_cast<int>(FixtureMode::Second), "second", "Second"},
        {static_cast<int>(FixtureMode::Third), "third", "Third"},
    };
    return modes;
}

} // namespace

void ConfigFixtureFeature::register_config(Domain::ConfigDefinitions& defs)
{
    using namespace Slic3r::Domain;

    // Category::Hidden: never shown even if a Settings GUI is built later.
    // This option has no real-world meaning -- it exists only so a test
    // can assert it was actually registered by the real
    // fdm_config_init_fn() call site, not simulated.
    ConfigItemDef* def = defs.add("boss_test_fixture_flag", typeid(bool));
    def->location = FDMConfigLocation::Printer;
    def->category = ConfigItemDef::Category::Hidden;
    def->init_fn  = init_with(false);

    // Category::Hidden: never shown even if a Settings GUI is built later.
    // This option has no real-world meaning -- it exists only so a test
    // can assert it was actually registered by the real
    // fdm_config_init_fn() call site, not simulated.
    def = defs.add("boss_test_fixture_purge", typeid(bool));
    def->location = FDMConfigLocation::Printer;
    def->category = ConfigItemDef::Category::Hidden;
    def->init_fn  = init_with(false);

    // One option per way BOSS 2.9 stored a setting, for the legacy project import tests.
    def = defs.add("boss_test_fixture_density", typeid(Percentage));
    def->location     = FDMConfigLocation::Print;
    def->overrides_in = {FDMConfigLocation::Tool, FDMConfigLocation::Object, FDMConfigLocation::Volume};
    def->category     = ConfigItemDef::Category::Hidden;
    def->init_fn      = init_with(Percentage{100.});

    def = defs.add("boss_test_fixture_mode", typeid(EnumWrapper));
    def->location     = FDMConfigLocation::Print;
    def->overrides_in = {FDMConfigLocation::Object};
    def->category     = ConfigItemDef::Category::Hidden;
    def->init_fn      = init_with(FixtureMode::First, fixture_modes());

    def = defs.add("boss_test_fixture_slot_mode", typeid(EnumWrapper));
    def->location     = FDMConfigLocation::Print;
    def->overrides_in = {FDMConfigLocation::Tool, FDMConfigLocation::Filament};
    def->category     = ConfigItemDef::Category::Hidden;
    def->init_fn      = init_with(FixtureMode::First, fixture_modes());

    def = defs.add("boss_test_fixture_prime", typeid(double));
    def->location = FDMConfigLocation::Filament;
    def->category = ConfigItemDef::Category::Hidden;
    def->init_fn  = init_with(0.);
}

} // namespace Slic3r::Boss::Test
