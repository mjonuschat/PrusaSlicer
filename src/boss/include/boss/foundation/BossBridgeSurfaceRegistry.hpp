#pragma once

#include <optional>
#include <type_traits>

#include "boss/foundation/BossRegistryCommon.hpp"
#include "libslic3r/Surface.hpp"
#include "libslic3r/boss/bridge/BridgeSurfaceContext.hpp"

namespace Slic3r {
class PrintObjectConfigView;
} // namespace Slic3r

namespace Slic3r::Boss {

// Detects which bridge-surface operations a feature declares, so a feature
// implements only the operations it contributes. Same idiom as
// BossSolidFillPolicyRegistry -- do not add a virtual base class here.
template<class Feature, class = void>
struct HasExpandExternalBridges : std::false_type {};

template<class Feature>
struct HasExpandExternalBridges<
    Feature,
    std::void_t<decltype(Feature::expand_external_bridges(std::declval<const ExternalBridgeContext &>(),
                                                          std::declval<Surfaces &>()))>>
    : std::true_type {};

template<class Feature, class = void>
struct HasInternalBridgeFilter : std::false_type {};

template<class Feature>
struct HasInternalBridgeFilter<
    Feature,
    std::void_t<decltype(Feature::internal_bridge_filter(std::declval<const PrintObjectConfigView &>()))>>
    : std::true_type {};

// Hooks of the prepare-infill stage that decide which areas become bridges.
template<class... Features>
struct BossBridgeSurfaceRegistry {
private:
    static_assert(boss_ids_are_unique<Features...>(),
                  "duplicate BOSS feature id in this registry's composition");

public:
    // Chain: each feature may change the external bridge surfaces of a layer
    // region, in the registry's fold order.
    static void expand_external_bridges(const ExternalBridgeContext &ctx, Surfaces &bridges)
    {
        (fold_expand_external_bridges<Features>(ctx, bridges), ...);
    }

    // First-decisive-wins: the first feature that returns a rule sets how
    // bridge_over_infill() filters small internal overhangs.
    static std::optional<InternalBridgeFilterRule> internal_bridge_filter(const PrintObjectConfigView &config)
    {
        std::optional<InternalBridgeFilterRule> result;
        ((result = result.has_value() ? result : fold_internal_bridge_filter<Features>(config)), ...);
        return result;
    }

private:
    template<class Feature>
    static void fold_expand_external_bridges(const ExternalBridgeContext &ctx, Surfaces &bridges)
    {
        if constexpr (HasExpandExternalBridges<Feature>::value)
            Feature::expand_external_bridges(ctx, bridges);
    }

    template<class Feature>
    static std::optional<InternalBridgeFilterRule> fold_internal_bridge_filter(const PrintObjectConfigView &config)
    {
        if constexpr (HasInternalBridgeFilter<Feature>::value)
            return Feature::internal_bridge_filter(config);
        else
            return std::nullopt;
    }
};

} // namespace Slic3r::Boss
