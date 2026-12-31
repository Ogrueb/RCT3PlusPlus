// SPDX-License-Identifier: GPL-3.0-or-later
//
// Animated rides: the kinds of ride that move by playing animations on a fixed model, such as a
// carousel or a ferris wheel.
#pragma once

#include "core/types.hpp"
#include "ovl/attraction.hpp"
#include "ovl/overlay.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace rct3::ovl
{

    /// What a ride without a lap to measure is rated from, on the scale parks keep ratings: excitement, intensity and
    /// nausea, in that order.
    ///
    /// The third word of the block that holds the guests points at a list of pointers, closed by a null one, each to a
    /// line of 32-bit fields. A line starts with a code: 8 adds three amounts, times the number the next word names
    /// (its low 24 bits: 0 for one, 2 for the circuits, 4 for the seconds a round lasts, 5 for the scenery around
    /// the ride, 0 to 1), times the float after it. Codes 1 to 7 set a condition on the lines after them, up to a line
    /// of code 0. Checked against 85 kinds of ride standing in parks the game saved: exact to its rounding, with no
    /// conditional line ever in force.
    struct FlatRating
    {
        std::array<f32, 3> fixed { };
        std::array<f32, 3> circuit { }; ///< For each circuit it is set to
        std::array<f32, 3> second { };  ///< For each second of a round
        std::array<f32, 3> scenery { }; ///< With all the scenery around it that counts; only excitement in files seen
    };

    struct AnimatedRide
    {
        AttractionInfo info;
        /// "spl" items, version 4 and 5 files only. Empty slots are normal. Version 1 files keep their
        /// splines in a part of the item that is not read.
        std::array<std::string_view, 4> splines;
        /// Guests the ride makes room for in the park while it is open and working.
        std::optional<u32> guests;
        std::optional<u8> seating;        ///< How its riders sit; nothing when the item does not say
        std::optional<FlatRating> rating; ///< Nothing when it goes by something else too, as an animal show by its tricks
    };

    struct AnimatedRideItem
    {
        std::string_view name;            ///< Symbol name without the tag
        std::optional<AnimatedRide> ride; ///< Nothing when the start of the record does not fit its block
    };

    /// Animated rides of one part of an overlay: pointer symbols tagged "anr". Only the start of each item,
    /// the guests it makes room for and what it is rated from are read. The rest holds a variable amount of data
    /// (animation sets, effects, texture references) that is not interpreted yet. Views in the result point into the
    /// overlay's bytes.
    [[nodiscard]] std::vector<AnimatedRideItem> read_animated_rides(const Overlay* overlay, const Part* part);

} // namespace rct3::ovl
