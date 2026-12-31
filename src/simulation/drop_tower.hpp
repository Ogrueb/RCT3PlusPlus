// SPDX-License-Identifier: GPL-3.0-or-later
//
// The car of a tower it is dropped from: hauled up at the ride's launch speed rather than thrown, held standing just
// short of the top, then let fall. The tower's base brakes it as hard as a block brake does, and it is eased to a
// stop where it set off. A car that turns about its tower on the way up is held until it has turned round to face as
// it did, too. With falls left to do, its base throws it back up instead, about as high as it came from.
#pragma once

#include "core/types.hpp"
#include "simulation/coaster.hpp"

namespace rct3::simulation
{

    /// Moves the running car of `coaster`, a drop tower (Shuttle::Drop), on by `seconds`. Whether it is back where it
    /// set off after the last of its falls, where it stops.
    bool drive_drop_tower(Coaster* coaster, f32 seconds);

} // namespace rct3::simulation
