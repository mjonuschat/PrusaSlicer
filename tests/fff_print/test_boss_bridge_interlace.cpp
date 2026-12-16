///|/ Copyright (c) 2026 Morton Jonuschat @mjonuschat
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include <catch2/catch_test_macros.hpp>

#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;

TEST_CASE("bridge_interlace_lines defaults to off", "[boss][bridge]")
{
    TestConfig config;
    CHECK(config.print.items.opt("bridge_interlace_lines").get<bool>() == false);
}
