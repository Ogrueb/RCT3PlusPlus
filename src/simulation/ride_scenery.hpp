// SPDX-License-Identifier: GPL-3.0-or-later
//
// How much the scenery around a flat ride's entrance adds to its excitement. Every kind of ride has a most it can
// add (FlatRideRatings::scenery); what stands within a few tiles of the entrance fills a share of it. Plants fill a
// fixed amount, anything else an amount by its price. Themes work against each other: only the one with the most
// counts, less all the others, more on a ride of its own theme and less on a ride of another. Measured from parks
// the game saved, with scenery planted for it.
#pragma once

#include "core/types.hpp"
#include "park/build_catalogue.hpp"
#include "save/model/rides.hpp"
#include "save/model/world.hpp"
#include "units/units.hpp"

#include <map>
#include <span>
#include <string>

namespace rct3::simulation
{

    /// A piece of scenery as it counts for the rides near it.
    struct RideScenery
    {
        i32 theme = 0; ///< Its theme's number; 0 for none
        f32 fills = 0; ///< Share of the most a ride's scenery can add
    };

    /// The kinds of scenery and flat ride, by overlay and symbol.
    struct RideSceneryKinds
    {
        std::map<std::string, RideScenery, std::less<>> scenery;
        std::map<std::string, i32, std::less<>> ride_themes; ///< Of flat rides of a theme
    };
    [[nodiscard]] RideSceneryKinds ride_scenery_kinds(std::span<const rct3::park::BuildItem> catalogue);

    /// What `near`, the scenery near a ride of theme `own` (0 for none), fills of the most it can add.
    [[nodiscard]] units::Share scenery_filled(std::span<const RideScenery> near, i32 own);

    /// What the scenery among `objects` around the entrance of `ride` fills of the most it can add; none without an entrance.
    [[nodiscard]] units::Share scenery_filled(const save::model::Ride* ride, std::span<const save::model::PlacedObject> objects, const RideSceneryKinds* kinds);

} // namespace rct3::simulation
