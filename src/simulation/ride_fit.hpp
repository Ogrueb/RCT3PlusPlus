// SPDX-License-Identifier: GPL-3.0-or-later
//
// What a ride's own file says of how its trains run, put on the train: its station's speed, the wait at a tower's
// top, how water carries it. The app and the headless tools fit their trains alike.
#pragma once

namespace rct3::park::track
{
    struct TrackRules;
} // namespace rct3::park::track

namespace rct3::simulation
{

    struct Coaster;

    /// Sets `train` up as the ride file read into `rules` has it. Its mass and cars are set before.
    void fit_ride(Coaster* train, const rct3::park::track::TrackRules* rules);

} // namespace rct3::simulation
