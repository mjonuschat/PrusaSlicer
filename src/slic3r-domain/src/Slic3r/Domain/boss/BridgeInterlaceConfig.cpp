///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "boss/features/bridge-interlace/BridgeInterlaceFeature.hpp"

#include "boss/foundation/BossL.hpp"
#include "Slic3r/Domain/ConfigDef.hpp"
#include "Slic3r/Domain/ConfigDefUtils.hpp"

namespace Slic3r::Boss {

void BridgeInterlaceFeature::register_config(Domain::ConfigDefinitions& defs)
{
    using namespace Slic3r::Domain;

    ConfigItemDef* def = defs.add("bridge_interlace_lines", typeid(bool));
    def->location      = FDMConfigLocation::Print;
    def->overrides_in  = {FDMConfigLocation::Tool, FDMConfigLocation::Object, FDMConfigLocation::Volume};
    def->label         = BossL("Interlace bridge lines");
    def->category      = ConfigItemDef::Category::Print_Infill;
    def->option_group  = ConfigItemDef::OptionGroup::Print_Infill_Advanced;
    def->order         = 10;
    def->gui_type      = ConfigItemDef::GUIType::checkbox;
    def->tooltip       = BossL(
        "Prints bridge lines in two passes: first every other line, then the lines between them. "
        "A line is not printed right after its neighbour, so it cools and becomes stiff before "
        "the next line touches it. A bridge of only two or three lines cannot avoid this once. "
        "This adds a travel move between the lines. Applies to bridges over air."
    );
    def->init_fn = init_with(false);
}

} // namespace Slic3r::Boss
