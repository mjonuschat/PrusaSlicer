#pragma once

#include <optional>
#include <type_traits>

#include "Slic3r/Domain/ConfigDefsFDM.hpp"
#include "boss/foundation/BossRegistryCommon.hpp"
#include "libslic3r/Polyline.hpp"
#include "libslic3r/libslic3r.h"
#include "libslic3r/boss/bridge/BridgeFillContext.hpp"

namespace Slic3r::Boss {

// Detects which bridge-fill operations a feature declares, so a feature
// implements only the operations it contributes. Same idiom as
// BossSolidFillPolicyRegistry -- do not add a virtual base class here.
template<class Feature, class = void>
struct HasBridgePattern : std::false_type {};

template<class Feature>
struct HasBridgePattern<
    Feature,
    std::void_t<decltype(Feature::bridge_pattern(std::declval<const BridgeFillContext &>()))>>
    : std::true_type {};

template<class Feature, class = void>
struct HasOrderBridgeLines : std::false_type {};

template<class Feature>
struct HasOrderBridgeLines<
    Feature,
    std::void_t<decltype(Feature::order_bridge_lines(std::declval<const BridgeFillContext &>(), coord_t{},
                                                     std::declval<Polylines &>()))>>
    : std::true_type {};

// Hooks of the fill stage that decide how a bridge is filled.
template<class... Features>
struct BossBridgeFillRegistry {
private:
    static_assert(boss_ids_are_unique<Features...>(),
                  "duplicate BOSS feature id in this registry's composition");

public:
    // First-decisive-wins: the first feature that returns a pattern replaces
    // the default bridge pattern of group_fills().
    static std::optional<Domain::InfillPattern> bridge_pattern(const BridgeFillContext &ctx)
    {
        std::optional<Domain::InfillPattern> result;
        ((result = result.has_value() ? result : fold_bridge_pattern<Features>(ctx)), ...);
        return result;
    }

    // Chain: each feature may reorder the lines of one bridge fill, in the
    // registry's fold order. spacing is the line spacing the filler used.
    // Returns true when a feature reordered the lines; the caller then keeps
    // that order through G-code generation.
    static bool order_bridge_lines(const BridgeFillContext &ctx, coord_t spacing, Polylines &lines)
    {
        bool ordered = false;
        ((ordered = fold_order_bridge_lines<Features>(ctx, spacing, lines) || ordered), ...);
        return ordered;
    }

private:
    template<class Feature>
    static std::optional<Domain::InfillPattern> fold_bridge_pattern(const BridgeFillContext &ctx)
    {
        if constexpr (HasBridgePattern<Feature>::value)
            return Feature::bridge_pattern(ctx);
        else
            return std::nullopt;
    }

    template<class Feature>
    static bool fold_order_bridge_lines(const BridgeFillContext &ctx, coord_t spacing, Polylines &lines)
    {
        if constexpr (HasOrderBridgeLines<Feature>::value)
            return Feature::order_bridge_lines(ctx, spacing, lines);
        else
            return false;
    }
};

} // namespace Slic3r::Boss
