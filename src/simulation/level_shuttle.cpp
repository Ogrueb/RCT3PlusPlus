// SPDX-License-Identifier: GPL-3.0-or-later
#include "simulation/level_shuttle.hpp"

#include "core/types.hpp"
#include "simulation/coaster.hpp"
#include "units/units.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

namespace rct3::simulation
{

    namespace
    {
        constexpr units::Seconds kStep { 0.05f }; ///< A part step
        /// It speeds up by. Measured: a tram, a monorail and a miniature railway in the original game reach their
        /// speeds of 6, 8 and 4 m/s in 1.2, 1.5 and 0.9 s.
        constexpr units::Acceleration kSpeedUp { 5 };
        /// Coming in, over this far it slows in step with the way left, down to kCreepShare of the ride's speed, which
        /// it keeps until it stops. Measured on the same three.
        constexpr units::Distance kRamp { 4 };
        constexpr f32 kCreepShare = 0.2f;

        /// How long the station is whose far end is `end` along the track.
        f32 station_length(const Coaster* c, f32 end)
        {
            f32 from = end;
            for (usize i = c->kinds.size(); i-- > 0;)
                if (c->distance[i] < from - kArrived)
                {
                    if (c->kinds[i] != Stretch::Station)
                        break;
                    from = c->distance[i];
                }
            return end - from;
        }
    } // namespace

    bool drive_level_shuttle(Coaster* c, f32 seconds)
    {
        const f32 full = c->fixed_speed.value_or(c->lift_speed);
        // Its stations, first to last: the first, where it starts, then each of its stops.
        const auto station = [c](usize k) { return k == 0 ? c->start : c->start + c->stops[k - 1]; };
        const usize last = c->stops.size();
        c->next_stop = std::min(c->next_stop, last);
        // With nowhere to go it stands at its one station.
        if (last == 0)
        {
            c->speed = 0;
            c->running = false;
            return false;
        }
        for (f32 done = 0; c->running && seconds - done > 1e-6f;)
        {
            const f32 dt = std::min(seconds - done, kStep.value);
            done += dt;

            // 1. The station it comes to, passing those too short for it: none past the last, where the track ends.
            const bool back = c->passed >= c->passes;
            std::optional<usize> to;
            if (back)
                for (usize k = c->next_stop; !to && k-- > 0;)
                    to = k == 0 || station_length(c, station(k)) >= c->train_length - kArrived ? std::optional(k) : std::nullopt;
            else
                for (usize k = c->next_stop + 1; !to && k <= last; ++k)
                    to = station_length(c, station(k)) >= c->train_length - kArrived ? std::optional(k) : std::nullopt;

            // 2. Sped up to the ride's speed, slowed as it comes in.
            const f32 left = to ? std::abs(station(*to) - c->at) : c->length() - c->at;
            const f32 most = to ? full * std::clamp(left / kRamp.value, kCreepShare, 1.0f) : full;
            const f32 pace = std::min(std::abs(c->speed) + kSpeedUp.value * dt, most);
            const f32 moved = std::min(pace * dt, left);
            c->speed = back ? -pace : pace;
            c->at += back ? -moved : moved;
            c->travelled = c->at - c->start;
            if (moved < left - kArrived)
                continue;

            // 3. Off its track's end with no station to hold it, or in.
            c->running = false;
            if (!to)
            {
                c->crashed = true;
                return false;
            }
            c->at = station(*to);
            c->travelled = c->at - c->start;
            c->speed = 0;
            c->next_stop = *to;
            if (*to == last)
                c->passed = c->passes; // Back the way it came from here
            else if (*to == 0)
                c->passed = 0;
            return *to == 0;
        }
        return false;
    }

} // namespace rct3::simulation
