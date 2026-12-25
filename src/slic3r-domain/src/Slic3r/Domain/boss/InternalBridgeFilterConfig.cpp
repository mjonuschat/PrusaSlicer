///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/ Copyright (c) OrcaSlicer 2024 Ioannis Giannakas @igiannakas
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "boss/features/internal-bridge-filter/InternalBridgeFilterFeature.hpp"

#include "boss/foundation/BossL.hpp"
#include "Slic3r/Domain/ConfigDef.hpp"
#include "Slic3r/Domain/ConfigDefUtils.hpp"

namespace Slic3r::Boss {

void InternalBridgeFilterFeature::register_config(Domain::ConfigDefinitions& defs)
{
    using namespace Slic3r::Domain;

    ConfigItemDef* def = defs.add("dont_filter_internal_bridges", typeid(EnumWrapper));
    def->location      = FDMConfigLocation::Print;
    def->overrides_in  = {FDMConfigLocation::Object};
    def->category      = ConfigItemDef::Category::Print_Infill;
    def->option_group  = ConfigItemDef::OptionGroup::Print_Infill_Advanced;
    def->order         = 9;
    def->gui_type      = ConfigItemDef::GUIType::combobox;
    def->label         = BossL("Filter out small internal bridges");
    def->tooltip       = BossL(
        "Controls which small internal overhangs become internal bridges. Filter skips small "
        "internal bridges, which prints faster and works well on most models. Limited filtering "
        "keeps fewer small internal overhangs out. It mainly adds internal bridges under steeply "
        "sloped top surfaces, which reduces pillowing there. No filtering also bridges the small "
        "overhangs of partly supported surfaces, which can add many bridges. Narrow strips along "
        "the perimeters stay unbridged in every mode."
    );
    def->init_fn = init_with(
        InternalBridgeFilter::Filter,
        EnumValueDefs{
            {static_cast<int>(InternalBridgeFilter::Filter), "disabled", BossL("Filter")},
            {static_cast<int>(InternalBridgeFilter::Limited), "limited", BossL("Limited filtering")},
            {static_cast<int>(InternalBridgeFilter::NoFilter), "nofilter", BossL("No filtering")},
        }
    );
}

} // namespace Slic3r::Boss
