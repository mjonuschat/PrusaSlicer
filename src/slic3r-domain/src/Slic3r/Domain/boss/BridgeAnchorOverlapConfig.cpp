///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "boss/features/bridge-anchor-overlap/BridgeAnchorOverlapFeature.hpp"

#include "boss/foundation/BossL.hpp"
#include "Slic3r/Domain/ConfigDef.hpp"
#include "Slic3r/Domain/ConfigDefUtils.hpp"

namespace Slic3r::Boss {

void BridgeAnchorOverlapFeature::register_config(Domain::ConfigDefinitions& defs)
{
    using namespace Slic3r::Domain;

    ConfigItemDef* overlap = defs.add("bridge_anchor_overlap", typeid(Percentage));
    overlap->location = FDMConfigLocation::Print;
    overlap->overrides_in = {FDMConfigLocation::Tool, FDMConfigLocation::Object, FDMConfigLocation::Volume};
    overlap->label = BossL("Extra bridge anchor overlap");
    overlap->category = ConfigItemDef::Category::Print_Infill;
    overlap->option_group = ConfigItemDef::OptionGroup::Print_Infill_Advanced;
    overlap->order        = 8;
    overlap->gui_type = ConfigItemDef::GUIType::textfield;
    overlap->tooltip = BossL("Extra distance that external bridge infill reaches into the inner perimeter, "
                              "added to the infill/perimeters overlap, as a percentage of the perimeter "
                              "extrusion width. The value is limited to 100% (one perimeter width). "
                              "With one perimeter there is no inner perimeter to extend into, so this "
                              "setting has no effect. Set 0 to use the infill/perimeters overlap only.");
    overlap->units = {BossL("%")};
    overlap->min = 0;
    overlap->init_fn = init_with(Percentage{0.});
}

} // namespace Slic3r::Boss
