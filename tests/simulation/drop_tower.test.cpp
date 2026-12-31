// SPDX-License-Identifier: GPL-3.0-or-later
#include "simulation/drop_tower.hpp"

#include "simulation/coaster.hpp"

#include <algorithm>
#include <doctest/doctest.h>

using namespace rct3;
using namespace rct3::simulation;

namespace
{
    /// A tower 65 m tall straight up: its base, 11 m tall, and its shaft, its car waiting near the bottom of its base.
    Coaster tower()
    {
        Coaster c;
        c.distance = { 0, 11, 65 };
        c.height = { 0, 11, 65 };
        c.kinds = { Stretch::Station, Stretch::Plain, Stretch::Plain };
        c.train_length = 2;
        c.start = 3;
        c.at = 3;
        c.shuttle = Shuttle::Drop;
        c.launch_speed = 5;
        c.station_speed = 8;
        c.boost_pull = 70;
        c.drag = 0;
        c.top_wait = { 5 };
        c.top_short = { 1 };
        c.running = true;
        return c;
    }

    struct Run
    {
        f32 highest = 0;
        f32 up = 0; ///< Seconds going up
        f32 held = 0;
        f32 fastest_up = 0;
        f32 fastest_down = 0;
        f32 at_foot = 0; ///< Its speed 0.1 m above where it stops
        i32 falls = 0;
    };

    /// A run through, a tick at a time.
    Run run(Coaster* c)
    {
        constexpr f32 kTick = 0.025f;
        Run r;
        bool falling = false;
        for (i32 i = 0; i < 8000; ++i)
        {
            const bool back = drive(c, kTick);
            r.highest = std::max(r.highest, c->at);
            r.up += c->speed > 0 ? kTick : 0;
            r.held += c->speed == 0 && c->at > 20 ? kTick : 0;
            r.fastest_up = std::max(r.fastest_up, c->speed);
            r.fastest_down = std::max(r.fastest_down, -c->speed);
            r.falls += c->speed < 0 && !falling;
            falling = c->speed < 0;
            if (c->at < 3.1f && c->speed < 0)
                r.at_foot = -c->speed;
            if (back)
                break;
        }
        return r;
    }
} // namespace

TEST_CASE("a drop tower's car is hauled up at the launch speed, held just short of the top, and falls")
{
    Coaster c = tower();
    const Run r = run(&c);
    CHECK_FALSE(c.running);
    CHECK(c.at == 3);
    CHECK(r.highest == doctest::Approx(64));
    CHECK(r.fastest_up == doctest::Approx(5));
    // 61 m at 5 m/s, and a second and a half more for the slowing at the top.
    CHECK(r.up == doctest::Approx(13.8f).epsilon(0.03));
    CHECK(r.held == doctest::Approx(5).epsilon(0.02));
    // A free fall of 51 m to the base, all of the car on it: 31.6 m/s.
    CHECK(r.fastest_down == doctest::Approx(31.6f).epsilon(0.02));
    CHECK(r.at_foot == doctest::Approx(1.6f));
    CHECK(r.falls == 1);
}

TEST_CASE("a drop tower's car that turns about its tower is held until it has turned back")
{
    Coaster c = tower();
    c.turning = { 20 };
    const Run r = run(&c);
    CHECK(r.up + r.held == doctest::Approx(20).epsilon(0.02));
}

TEST_CASE("the air slows a drop tower's fast car on its way up only to where the pull outdoes it")
{
    Coaster c = tower();
    c.launch_speed = 20;
    c.mass = { 700 };
    c.drag = 13;
    f32 last = 0;
    for (i32 i = 0; i < 400 && c.at < 60; ++i)
    {
        drive(&c, 0.025f);
        last = c.speed;
    }
    CHECK(last < 18);
    CHECK(last > 14.4f);
}

TEST_CASE("a drop tower's car falls once for each of its circuits, thrown back up by its base between")
{
    Coaster c = tower();
    c.passes = 3;
    const Run r = run(&c);
    CHECK(r.falls == 3);
    CHECK_FALSE(c.running);
    CHECK(c.at == 3);
    // Held only the first time, and thrown up as fast as it came down: 32 m/s, far past its launch speed.
    CHECK(r.held == doctest::Approx(5).epsilon(0.02));
    CHECK(r.fastest_up == doctest::Approx(r.fastest_down).epsilon(0.03));
}
