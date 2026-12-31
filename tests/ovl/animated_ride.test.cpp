// SPDX-License-Identifier: GPL-3.0-or-later
#include "ovl/animated_ride.hpp"

#include "core/types.hpp"
#include "record_file.hpp"

#include <array>
#include <bit>
#include <doctest/doctest.h>
#include <vector>

using namespace rct3::test;
using rct3::ovl::read_animated_rides;

TEST_CASE("version 5 animated rides, with the type id offset removed")
{
    Pool pool;
    pool.add("Carousel:anr");
    pool.add("CarouselName:txt");
    pool.add("CarouselDescription:txt");
    pool.add("CarouselIcon:gsi");
    pool.add("Carousel:sid");
    pool.add("Path:spl");
    std::vector<u32> w(0xC4 / 4 + 2, 0);
    w[0x70 / 4] = 768 + 4;
    w[0x80 / 4] = 626;
    w[0x84 / 4] = static_cast<u32>(-566);
    w[0x90 / 4] = 4960;
    w[0x2C / 4] = 0xFFFFFFFF; // The guests: the default, which follows
    w[0x48 / 4] = 55;
    w[0x30 / 4] = 11; // How riders sit
    std::vector<std::byte> bytes;
    for (auto v : w)
        append_u32(&bytes, v);
    const auto overlay = make_record_overlay(5, &pool, "Carousel:anr", bytes, { { 0x18, "Carousel:sid" }, { 0x74, "CarouselName:txt" }, { 0x78, "CarouselDescription:txt" }, { 0x7C, "CarouselIcon:gsi" }, { 0x94, "Path:spl" }, { 0xB4, "Path:spl" }, { 0xC0, "Path:spl" } });
    const auto items = read_animated_rides(&overlay, &overlay.common());
    REQUIRE(items.size() == 1);
    REQUIRE(items[0].ride.has_value());
    const auto& r = *items[0].ride;
    CHECK(r.info.type_id == 4);
    CHECK(r.info.name_text == "CarouselName");
    CHECK(r.info.description_text == "CarouselDescription");
    CHECK(r.info.icon == "CarouselIcon");
    CHECK(r.info.style == "Carousel");
    CHECK(r.info.spline == "Path");
    CHECK(r.info.value_a == 626);
    CHECK(r.info.value_b == -566);
    CHECK(r.info.value_c == 4960);
    CHECK(r.splines[0] == "Path");
    CHECK(r.splines[3] == "Path");
    CHECK(r.guests == 55u);
    CHECK(r.seating == 11);
}

TEST_CASE("version 1 animated rides keep their guests in whichever of two places is marked")
{
    for (const u32 at : { 0x30u, 0x38u })
    {
        CAPTURE(at);
        Pool pool;
        pool.add("Carousel:anr");
        std::vector<u32> w(0x60 / 4, 0);
        w[at / 4] = 30;
        w[(at + 0x0C) / 4] = 1;
        w[(at + 0x10) / 4] = 0xFFFFFFFF;
        w[(at + 4) / 4] = 22;
        std::vector<std::byte> bytes;
        for (auto v : w)
            append_u32(&bytes, v);
        const auto overlay = make_record_overlay(1, &pool, "Carousel:anr", bytes);
        const auto items = read_animated_rides(&overlay, &overlay.common());
        REQUIRE(items[0].ride.has_value());
        CHECK(items[0].ride->guests == 30u);
        CHECK(items[0].ride->seating == 22);
    }
}

TEST_CASE("a version 5 animated ride without its last spline slot is still read")
{
    Pool pool;
    pool.add("Carousel:anr");
    std::vector<std::byte> bytes(0xC0, std::byte { 0 }); // ends where the fourth slot would start
    const auto overlay = make_record_overlay(5, &pool, "Carousel:anr", bytes);
    const auto items = read_animated_rides(&overlay, &overlay.common());
    REQUIRE(items.size() == 1);
    REQUIRE(items[0].ride.has_value());
    CHECK(items[0].ride->splines[3].empty());
}

TEST_CASE("an animated ride too short for its fields is unreadable")
{
    Pool pool;
    pool.add("Carousel:anr");
    std::vector<std::byte> bytes(0x40, std::byte { 0 });
    const auto overlay = make_record_overlay(5, &pool, "Carousel:anr", bytes);
    const auto items = read_animated_rides(&overlay, &overlay.common());
    REQUIRE(items.size() == 1);
    CHECK_FALSE(items[0].ride.has_value());
}

TEST_CASE("an animated ride whose seating word is out of range has no seating")
{
    Pool pool;
    pool.add("Carousel:anr");
    std::vector<u32> w(0xC4 / 4 + 2, 0);
    w[0x2C / 4] = 40;
    w[0x30 / 4] = 300;
    std::vector<std::byte> bytes;
    for (auto v : w)
        append_u32(&bytes, v);
    const auto overlay = make_record_overlay(5, &pool, "Carousel:anr", bytes);
    const auto items = read_animated_rides(&overlay, &overlay.common());
    REQUIRE(items[0].ride.has_value());
    CHECK(items[0].ride->guests == 40u);
    CHECK_FALSE(items[0].ride->seating.has_value());
}

namespace
{
    /// An animated ride whose block lists `lines`, each its 32-bit fields.
    rct3::ovl::Overlay ride_with_lines(const std::vector<std::vector<u32>>& lines)
    {
        constexpr usize kRecord = 0xC4 / 4;
        Pool pool;
        pool.add("Carousel:anr");
        const auto address = [&](usize word) { return pool.base() + static_cast<u32>(word * 4); };
        std::vector<u32> w(kRecord + lines.size() + 1, 0);
        w[0x34 / 4] = address(kRecord);
        for (usize i = 0; i < lines.size(); ++i)
        {
            w[kRecord + i] = address(w.size());
            w.insert(w.end(), lines[i].begin(), lines[i].end());
        }
        std::vector<std::byte> bytes;
        for (const u32 v : w)
            append_u32(&bytes, v);
        return make_record_overlay(5, &pool, "Carousel:anr", bytes);
    }

    /// A line adding `amounts` times the number `of` times `scale`.
    std::vector<u32> adds(std::array<f32, 3> amounts, u32 of, f32 scale)
    {
        const auto bits = [](f32 v) { return std::bit_cast<u32>(v); };
        return { 8, bits(amounts[0]), bits(amounts[1]), bits(amounts[2]), 0x0100'0000 | of, bits(scale) };
    }
} // namespace

TEST_CASE("an animated ride is rated from the amounts its lines add, except those under a condition")
{
    const auto overlay = ride_with_lines({ { 12, 0, 0, 0 }, { 7, 3, 0 }, adds({ 9, 9, 9 }, 0, 1), { 0 }, adds({ 1, 2, 3 }, 0, 1), adds({ 1, 0, 0 }, 0, 0.5f), adds({ 4, 6, 8 }, 2, 0.5f), adds({ 1, 1, 0 }, 4, 0.25f), adds({ 1, 0, 0 }, 5, 1), { 11 } });
    const auto items = read_animated_rides(&overlay, &overlay.common());
    REQUIRE(items[0].ride.has_value());
    const auto& rating = items[0].ride->rating;
    REQUIRE(rating.has_value());
    CHECK(rating->fixed == std::array<f32, 3> { 1.5f, 2, 3 });
    CHECK(rating->circuit == std::array<f32, 3> { 2, 3, 4 });
    CHECK(rating->second == std::array<f32, 3> { 0.25f, 0.25f, 0 });
    CHECK(rating->scenery == std::array<f32, 3> { 1, 0, 0 });
}

TEST_CASE("an animated ride rated by something not known here, or without lines, has no rating")
{
    const auto show = ride_with_lines({ adds({ 1, 2, 3 }, 0, 1), adds({ 1, 1, 1 }, 21, 1) });
    CHECK_FALSE(read_animated_rides(&show, &show.common())[0].ride->rating.has_value());
    const auto none = ride_with_lines({ });
    CHECK_FALSE(read_animated_rides(&none, &none.common())[0].ride->rating.has_value());
}
