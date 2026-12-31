// SPDX-License-Identifier: GPL-3.0-or-later
#include "simulation/drop_tower.hpp"

#include "core/types.hpp"
#include "simulation/coaster.hpp"
#include "units/units.hpp"

#include <algorithm>
#include <cmath>

namespace rct3::simulation
{

    namespace
    {
        using units::kGravity;

        constexpr units::Seconds kStep { 0.01f }; ///< A part step: a fall of 100 m ends at over 40 m/s, 0.4 m a step
        // Its way up. Measured: ten climbs of two kinds of tower in the original game, sent up at 2 to 30 m/s.
        /// The base pushes a standing car up this hard, and by kPushRise more for each square of the launch speed;
        /// nearing that speed it pushes less, by kPushFade of it at the speed itself.
        constexpr units::Acceleration kPush { 17 };
        constexpr f32 kPushRise = 0.05f;
        constexpr f32 kPushFade = 0.4f;
        /// Above its base the car is carried, its weight and this much more. So a car the air holds back less than
        /// that keeps its launch speed all the way up; a faster one slows until the air's hold is down to it.
        constexpr units::Acceleration kCarry { 3.9f };
        /// Over this far below where it stops, it slows in step with how far is left, to a crawl.
        constexpr units::Distance kTopEase { 2 };
        constexpr units::Pace kTopCrawl { 0.25f };
        // Its way down, once its base's brakes have it down to the station's speed: over this far it slows in step
        // with how far is left, to a crawl of this share of that speed.
        constexpr units::Distance kFootEase { 4 };
        constexpr f32 kFootCrawl = 0.2f;

        // Falling with falls left, the car is stopped and thrown back up evenly, so that it leaves as fast as it came:
        // from its front this far above the base's end, until its tail is halfway down the base. Measured: five falls
        // of two kinds of tower, at 17 to 42 m/s, take up 4.3 and 5.3 m.
        constexpr units::Distance kBounceFrom { 0.65f };
        constexpr f32 kBounceTo = 0.5f;               ///< Of the base's length
        constexpr units::Distance kBounceLeast { 1 }; ///< On a base too short for that, over this much at least

        /// Where the tower's base ends: the station piece its track starts with.
        f32 base_of(const Coaster* c)
        {
            usize i = 0;
            while (i + 1 < c->kinds.size() && c->kinds[i] == Stretch::Station)
                ++i;
            return i < c->distance.size() ? c->distance[i] : 0;
        }
    } // namespace

    bool drive_drop_tower(Coaster* c, f32 seconds)
    {
        const f32 full = c->launch_speed.value_or(c->station_speed);
        const f32 top = std::max(c->length() - c->top_short.value, c->start);
        const f32 base = base_of(c);
        const f32 air = c->mass.value > 0 ? c->drag / c->mass.value : 0;
        if (c->travelled == 0)
        {
            c->passed = 0;
            c->push = full;
            c->held = { };
            c->climbing = { };
            c->bouncing = { };
        }
        for (f32 done = 0; seconds - done > 1e-6f;)
        {
            const f32 dt = std::min(seconds - done, kStep.value);
            done += dt;

            // 1. On its way up, or held at the top until its wait is over and it faces as it did.
            if (c->push != 0)
            {
                c->climbing.value += dt;
                const f32 left = top - c->at;
                if (left <= kArrived)
                {
                    c->at = top;
                    c->speed = 0;
                    c->held.value += dt;
                    if (c->held >= c->top_wait && c->climbing >= c->turning)
                    {
                        c->push = 0;
                        c->held = { };
                    }
                    continue;
                }
                const f32 share = c->speed / full;
                const f32 push = c->at < base ? (kPush.value + kPushRise * full * full) * (1 - kPushFade * share * share) : kCarry.value;
                c->speed = std::min(c->speed + (push - air * c->speed * c->speed) * dt, full);
                c->speed = std::max(std::min(c->speed, full * left / kTopEase.value), kTopCrawl.value);
                const f32 moved = std::min(c->speed * dt, left);
                c->at += moved;
                c->travelled += moved;
                continue;
            }

            // 2. Falling with falls left: thrown back up by its base, to rise and fall again freely.
            const bool last = c->passed + 1 >= c->passes;
            const f32 bounce_from = base + kBounceFrom.value;
            if (c->speed < 0 && !last && c->at <= bounce_from && c->bouncing.value == 0)
                c->bouncing.value = c->speed * c->speed / (2 * std::max(bounce_from - kBounceTo * base - c->train_length, kBounceLeast.value));
            if (c->bouncing.value > 0 || c->speed > 0)
            {
                const f32 was = c->speed;
                c->speed += (c->bouncing.value > 0 ? c->bouncing.value : -kGravity.value * c->gravity - air * was * was) * dt;
                if (was < 0 && c->speed >= 0)
                    ++c->passed;
                const f32 to = std::clamp(c->at + c->speed * dt, c->start, top);
                c->travelled += std::abs(to - c->at);
                c->at = to;
                if (c->at >= top)
                    c->speed = std::min(c->speed, 0.0f);
                if (c->speed > 0 && c->at >= bounce_from)
                    c->bouncing = { };
                continue;
            }

            // 3. Falling: braked once all of it is on the base, then eased to where it set off.
            const f32 left = c->at - c->start;
            f32 pace = std::max(-c->speed, 0.0f);
            pace += (kGravity.value * c->gravity - air * pace * pace) * dt;
            if (last && c->at - c->train_length <= base && pace > c->station_speed)
                pace = std::max(pace - c->boost_pull * dt, c->station_speed);
            if (left < kFootEase.value)
                pace = std::min(pace, c->station_speed * std::max(left / kFootEase.value, kFootCrawl));
            const f32 moved = std::min(pace * dt, left);
            c->speed = -pace;
            c->at -= moved;
            c->travelled += moved;
            if (c->at > c->start + kArrived)
                continue;

            // 4. Back where it set off, its run is over.
            c->at = c->start;
            c->speed = 0;
            c->passed = c->passes;
            c->travelled = 0;
            c->running = false;
            return true;
        }
        return false;
    }

} // namespace rct3::simulation
