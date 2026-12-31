// SPDX-License-Identifier: GPL-3.0-or-later
#include "simulation/ratings.hpp"

#include <algorithm>
#include <doctest/doctest.h>

using namespace rct3::simulation;

namespace
{
    // An invented model: speed thrills, sideways force shakes and sickens; capped at 30 m/s.
    constexpr std::string_view kModel = R"({
        "features": { "max_speed": 30, "side_force": 10 },
        "intensity_penalty": { "bounds": [5, 6], "keep": 0.5 },
        "families": {
            "fast": { "types": ["Zoom:trr"], "excitement": { "one": 1, "max_speed": 0.2 }, "intensity": { "side_force": 2 }, "nausea": { "side_force": 1 } },
            "default": { "excitement": { "one": 2 } }
        }
    })";

    RatingModel model()
    {
        auto parsed = parse_rating_model(kModel);
        REQUIRE(parsed);
        return *parsed;
    }
} // namespace

TEST_CASE("a ride's ratings are its family's weights over its test run, each feature capped")
{
    const RatingModel m = model();
    rct3::save::model::TestResults t;
    t.max_speed = 20;
    t.max_lateral = 2 * 9.81f;
    const Ratings r = rate(&m, "zoom:TRR", &t);
    CHECK(r.excitement == doctest::Approx(5));
    CHECK(r.intensity == doctest::Approx(4));
    CHECK(r.nausea == doctest::Approx(2));
    t.max_speed = 50; // Past the cap
    CHECK(rate(&m, "Zoom:trr", &t).excitement == doctest::Approx(7));

    SUBCASE("a type in no family is rated by the default one")
    {
        CHECK(rate(&m, "Other:trr", &t).excitement == doctest::Approx(2));
    }
}

TEST_CASE("very intense rides lose excitement at each bound passed")
{
    const RatingModel m = model();
    rct3::save::model::TestResults t;
    t.max_speed = 20;
    t.max_lateral = 2.5f * 9.81f; // Intensity 5: one bound
    CHECK(rate(&m, "Zoom:trr", &t).excitement == doctest::Approx(2.5));
    t.max_lateral = 4 * 9.81f; // Intensity 8: both
    CHECK(rate(&m, "Zoom:trr", &t).excitement == doctest::Approx(1.25));
}

TEST_CASE("a model with an unknown feature or no families is refused")
{
    CHECK_FALSE(parse_rating_model("[]"));
    CHECK_FALSE(parse_rating_model(R"({ "features": {} })"));
    CHECK_FALSE(parse_rating_model(R"({ "features": { "wings": 1 }, "families": {} })"));
    CHECK_FALSE(parse_rating_model(R"({ "features": {}, "families": { "a": { "nausea": { "wings": 1 } } } })"));
}

TEST_CASE("the built-in model has a default family")
{
    const RatingModel& m = builtin_rating_model();
    CHECK(std::ranges::any_of(m.families, [](const RatingModel::Family& f) { return f.name == "default"; }));
}

TEST_CASE("a flat ride is rated from its kind's amounts, its circuits and its round")
{
    const rct3::ovl::FlatRating kind { .fixed = { 1, 2, 3 }, .circuit = { 0.5f, 0.25f, 0.125f }, .second = { 0.1f, 0, 0 } };
    const Ratings sum = flat_rating_sum(&kind, 4, { 20 });
    CHECK(sum.excitement == doctest::Approx(5));
    CHECK(sum.intensity == doctest::Approx(3));
    CHECK(sum.nausea == doctest::Approx(3.5));
}

TEST_CASE("a flat ride shows half its excitement at each bound, and ten times its nausea while broken down")
{
    RatingModel model;
    model.penalty_bounds = { 10, 11 };
    const Ratings sum { .excitement = 4, .intensity = 11, .nausea = 2 };
    const Ratings shown = flat_ratings_shown(&model, sum, true);
    CHECK(shown.excitement == doctest::Approx(1));
    CHECK(shown.intensity == doctest::Approx(11));
    CHECK(shown.nausea == doctest::Approx(20));
    CHECK(flat_ratings_shown(&model, sum, false).nausea == doctest::Approx(2));
    const Ratings behind = flat_sum_behind(&model, shown, true);
    CHECK(behind.excitement == doctest::Approx(sum.excitement));
    CHECK(behind.nausea == doctest::Approx(sum.nausea));
}
