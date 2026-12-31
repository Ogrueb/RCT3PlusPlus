// SPDX-License-Identifier: GPL-3.0-or-later
#include "simulation/ride_scenery.hpp"

#include "park/build_catalogue.hpp"
#include "save/model/rides.hpp"
#include "save/model/world.hpp"

#include <array>
#include <doctest/doctest.h>
#include <vector>

using namespace rct3::simulation;
using rct3::park::BuildItem;
using rct3::park::BuildKind;

TEST_CASE("scenery of one theme fills a ride's share, less the other themes', by the ride's own theme")
{
    const std::array<RideScenery, 1> plain { { { .theme = 0, .fills = 0.3f } } };
    CHECK(scenery_filled(plain, 0).value == doctest::Approx(0.3));
    CHECK(scenery_filled(plain, 2).value == doctest::Approx(0.3)); // Things of no theme count the same on every ride

    const std::array<RideScenery, 3> mixed { { { .theme = 1, .fills = 0.3f }, { .theme = 2, .fills = 0.1f }, { .theme = 0, .fills = 0.25f } } };
    CHECK(scenery_filled(mixed, 0).value == doctest::Approx(0.2));
    CHECK(scenery_filled(mixed, 1).value == doctest::Approx(0.4));
    CHECK(scenery_filled(mixed, 2).value == doctest::Approx(0.1));

    // No theme has more than the things of none: they count instead, in full.
    const std::array<RideScenery, 3> even { { { .theme = 1, .fills = 0.2f }, { .theme = 2, .fills = 0.1f }, { .theme = 0, .fills = 0.2f } } };
    CHECK(scenery_filled(even, 1).value == doctest::Approx(0.2));

    const std::array<RideScenery, 1> lots { { { .theme = 1, .fills = 3 } } };
    CHECK(scenery_filled(lots, 1).value == doctest::Approx(1));
    CHECK(scenery_filled({ }, 1).value == doctest::Approx(0));
}

TEST_CASE("scenery within five tiles of the entrance counts, plants by a fixed amount and other things by their price")
{
    const auto scenery = [](const char* symbol, u32 category, i64 price, u32 width) {
        BuildItem item;
        item.kind = BuildKind::Scenery;
        item.symbol = symbol;
        item.overlay = "Style/Plain";
        item.type = category;
        item.price = { price };
        item.width = width;
        item.length = 1;
        return item;
    };
    // A tree, a statue at $20, an expensive one two tiles wide, and a stall, which is no scenery.
    const std::vector<BuildItem> catalogue { scenery("Oak", 0, 9000, 1), scenery("Statue", 7, 2000, 1), scenery("Ship", 8, 90000, 2), scenery("Kiosk", 27, 90000, 1) };
    const RideSceneryKinds kinds = ride_scenery_kinds(catalogue);

    rct3::save::model::Ride ride;
    ride.stations.emplace_back().entrance_spot = rct3::save::model::PlacementSpot { .col = 10, .row = 10 };
    const auto at = [](const char* symbol, i32 col) { return rct3::save::model::PlacedObject { .symbol = symbol, .overlay = "style\\plain", .col = col, .row = 10 }; };
    const auto filled = [&](const rct3::save::model::PlacedObject& object) { return scenery_filled(&ride, std::array { object }, &kinds).value; };
    CHECK(filled(at("Oak:sid", 15)) == doctest::Approx(0.01));
    CHECK(filled(at("Oak:sid", 16)) == doctest::Approx(0));
    CHECK(filled(at("Statue:sid", 5)) == doctest::Approx(0.008));
    CHECK(filled(at("Ship:sid", 9)) == doctest::Approx(0.04));
    CHECK(filled(at("Kiosk:sid", 10)) == doctest::Approx(0));
    ride.stations.clear();
    CHECK(filled(at("Oak:sid", 10)) == doctest::Approx(0));
}
