// SPDX-License-Identifier: GPL-3.0-or-later
#include "simulation/ride_fit.hpp"

#include "core/types.hpp"
#include "park/track/rules.hpp"
#include "simulation/coaster.hpp"

namespace rct3::simulation
{

    void fit_ride(Coaster* train, const rct3::park::track::TrackRules* rules)
    {
        train->stalls_by_design = rules->trains_stall_by_design();
        if (rules->station_speed)
            train->station_speed = rules->station_speed->value;
        train->water_pace = rules->water_pace;
        train->water_hold = rules->water_hold;
        train->gravity = rules->gravity;
        train->top_wait = rules->top_wait;
        train->top_short = rules->top_short;
        if (rules->launch_station_force > 0 && train->mass.value > 0)
            train->home_brake = rules->launch_station_force * static_cast<f32>(train->cars) / train->mass.value;
        if (rules->flow)
            train->flow = Coaster::Flow { .speed = rules->flow->speed.value, .force = rules->flow->force, .hold = rules->flow->hold, .alone = rules->flow->alone };
    }

} // namespace rct3::simulation
