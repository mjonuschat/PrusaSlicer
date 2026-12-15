///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include <catch2/catch_test_macros.hpp>

#include "boss/features/internal-bridge-filter/InternalBridgeFilterFeature.hpp"

#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;
using Boss::InternalBridgeFilter;

namespace {

constexpr const char *filter_key = "dont_filter_internal_bridges";

} // namespace

TEST_CASE("dont_filter_internal_bridges defaults to Filter", "[boss][bridge]")
{
    TestConfig config;
    CHECK(config.print.items.opt(filter_key).get<InternalBridgeFilter>() == InternalBridgeFilter::Filter);
}

TEST_CASE("dont_filter_internal_bridges keeps each of its three values", "[boss][bridge]")
{
    for (const InternalBridgeFilter mode : {InternalBridgeFilter::Filter, InternalBridgeFilter::Limited, InternalBridgeFilter::NoFilter}) {
        TestConfig config;
        config.print.items.opt(filter_key).set(mode);
        CHECK(config.print.items.opt(filter_key).get<InternalBridgeFilter>() == mode);
    }
}
