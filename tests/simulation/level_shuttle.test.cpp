// SPDX-License-Identifier: GPL-3.0-or-later
#include "simulation/level_shuttle.hpp"

#include "simulation/coaster.hpp"

#include <algorithm>
#include <cmath>
#include <doctest/doctest.h>
#include <vector>

using namespace rct3;
using namespace rct3::simulation;

namespace
{
    /// Three stations 16 m long on 88 m of level track, 20 m apart, and a 14 m train standing at the first.
    Coaster line()
    {
        Coaster c;
        c.distance = { 0, 16, 36, 52, 72, 88 };
        c.height = { 0, 0, 0, 0, 0, 0 };
        c.kinds = { Stretch::Station, Stretch::Plain, Stretch::Station, Stretch::Plain, Stretch::Station, Stretch::Station };
        c.closed = false;
        c.train_length = 14;
        c.start = 16;
        c.at = 16;
        c.stops = { 36, 72 };
        c.shuttle = Shuttle::Level;
        c.fixed_speed = 6;
        return c;
    }

    /// Sets `c` off and runs it until it stops; the seconds it took.
    f32 run(Coaster* c, bool* home = nullptr)
    {
        c->running = true;
        f32 seconds = 0;
        bool back = false;
        for (; c->running && seconds < 200; seconds += 0.05f)
            back = drive(c, 0.05f);
        if (home != nullptr)
            *home = back;
        return seconds;
    }
} // namespace

TEST_CASE("a level shuttle's train stops at each station on its way out and on its way back")
{
    Coaster c = line();
    std::vector<f32> stood;
    std::vector<usize> stations;
    bool home = false;
    for (i32 i = 0; i < 4; ++i)
    {
        CHECK_FALSE(home);
        run(&c, &home);
        stood.push_back(c.at);
        stations.push_back(standing_at(&c).value_or(99));
    }
    CHECK(stood == std::vector<f32> { 52, 88, 52, 16 });
    CHECK(stations == std::vector<usize> { 1, 2, 1, 0 });
    CHECK(home);
    CHECK(c.travelled == 0);
    // Set off again, it goes out.
    run(&c);
    CHECK(c.at == 52);
}

TEST_CASE("a level shuttle's train runs at the ride's speed and slows over its last metres to creep in")
{
    Coaster c = line();
    c.running = true;
    f32 fastest = 0;
    while (c.at < 47.5f)
    {
        drive(&c, 0.05f);
        fastest = std::max(fastest, c.speed);
    }
    CHECK(fastest == doctest::Approx(6));
    CHECK(c.speed == doctest::Approx(6));
    while (c.at < 50)
        drive(&c, 0.05f);
    CHECK(c.speed == doctest::Approx(3).epsilon(0.15)); // Half way down its ramp
    while (c.at < 51.5f)
        drive(&c, 0.05f);
    CHECK(c.speed == doctest::Approx(1.2f)); // A fifth of the ride's speed
    // 36 m: 32 at 6 m/s, 0.6 s more for speeding up, then 1.7 s down the ramp.
    Coaster timed = line();
    CHECK(run(&timed) == doctest::Approx(7.65f).epsilon(0.02));
}

TEST_CASE("a level shuttle's train goes back the way it came, the other way along its track")
{
    Coaster c = line();
    run(&c);
    run(&c);
    c.running = true;
    drive(&c, 1.0f);
    CHECK(c.speed < 0);
    CHECK(c.at < 88);
    CHECK_FALSE(c.crashed);
}

TEST_CASE("a level shuttle's train does not stop at a station too short for it")
{
    SUBCASE("one on the way")
    {
        Coaster c = line();
        c.distance = { 0, 16, 42, 52, 72, 88 }; // The middle one is 10 m long
        run(&c);
        CHECK(c.at == 88);
        CHECK(standing_at(&c) == 2u);
        run(&c);
        CHECK(c.at == 16);
    }
    SUBCASE("the last, off whose end it runs")
    {
        Coaster c = line();
        c.train_length = 20;
        run(&c);
        CHECK(c.crashed);
        CHECK(c.at == 88);
    }
}

TEST_CASE("a level shuttle with one station keeps its train standing there")
{
    Coaster c = line();
    c.stops.clear();
    run(&c);
    CHECK(c.at == 16);
    CHECK_FALSE(c.crashed);
    CHECK(standing_at(&c) == 0u);
}

TEST_CASE("a level shuttle's lap is timed out and back")
{
    const Coaster c = line();
    const auto lap = lap_seconds(c);
    REQUIRE(lap);
    CHECK(*lap > 4 * 7.5f);
    CHECK(*lap < 4 * 9.5f);
}
