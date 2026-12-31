// SPDX-License-Identifier: GPL-3.0-or-later
//
// The train of a ride that shuttles along level track, as a tram's, a monorail's or a miniature railway's in the
// shuttle mode: from its first station it runs to the next one along, stops there for its riders, and so on to the
// last, then back again the same way, stopping at each. It always stands with its front where a train going out
// stops, so both ways it covers the same track between two stations.
#pragma once

#include "core/types.hpp"
#include "simulation/coaster.hpp"

namespace rct3::simulation
{

    /// Moves the running train of `coaster`, a level shuttle (Shuttle::Level), on by `seconds`. Whether it is back at
    /// its first station, where it stops. At its other stations (Coaster::stops) it stops too, no longer running, but
    /// this gives false. A station shorter than the train does not hold it: it runs on through, and off the end of its
    /// track past the last, left crashed.
    bool drive_level_shuttle(Coaster* coaster, f32 seconds);

} // namespace rct3::simulation
