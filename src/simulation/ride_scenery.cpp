// SPDX-License-Identifier: GPL-3.0-or-later
#include "simulation/ride_scenery.hpp"

#include "park/item_category.hpp"
#include "strings/ascii.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string_view>
#include <vector>

namespace rct3::simulation
{

    namespace
    {
        // All measured from saves, to within 1%.
        constexpr i32 kReach = 5;                        ///< Tiles each way from the entrance whose scenery counts
        constexpr f32 kPlant = 0.01f;                    ///< What a tree or shrub fills, for each tile it covers
        constexpr units::Money kFillingPrice { 250000 }; ///< What other things cost that fill it all together
        constexpr f32 kMostEach = 0.02f;                 ///< The most one of them fills, for each tile it covers
        constexpr f32 kOwnTheme = 2;                     ///< How many times as much a ride's own theme fills
        constexpr f32 kOtherTheme = 0.5f;                ///< And another ride's theme

        /// An item's place in RideSceneryKinds: either slash, any case, no tag.
        std::string kind_key(std::string_view overlay, std::string_view symbol)
        {
            std::string out(overlay);
            out += '|';
            out += symbol.substr(0, symbol.find(':'));
            for (char& c : out)
                c = c == '\\' ? '/' : strings::ascii_lower(c);
            return out;
        }

        /// Whether items of `category` are scenery to a ride, as against supports, track, paths, huts, stalls and rides.
        bool counts(u32 category)
        {
            using enum rct3::park::ItemCategory;
            return category < static_cast<u32>(SupportColumn) || category > static_cast<u32>(Fireworks);
        }
    } // namespace

    RideSceneryKinds ride_scenery_kinds(std::span<const rct3::park::BuildItem> catalogue)
    {
        RideSceneryKinds kinds;
        for (const rct3::park::BuildItem& item : catalogue)
        {
            const i32 theme = std::max(item.style_index.value_or(0), 0);
            if (item.kind == rct3::park::BuildKind::FlatRide && theme != 0)
                kinds.ride_themes.try_emplace(kind_key(item.overlay, item.symbol), theme);
            if (item.kind != rct3::park::BuildKind::Scenery || !counts(item.type))
                continue;
            const bool plant = item.type == static_cast<u32>(rct3::park::ItemCategory::Tree) || item.type == static_cast<u32>(rct3::park::ItemCategory::Shrub);
            const f32 each = plant ? kPlant : std::min(static_cast<f32>(item.price.value) / static_cast<f32>(kFillingPrice.value), kMostEach);
            const auto tiles = static_cast<f32>(std::max(1u, item.width * item.length));
            kinds.scenery.try_emplace(kind_key(item.overlay, item.symbol), RideScenery { .theme = theme, .fills = each * tiles });
        }
        return kinds;
    }

    units::Share scenery_filled(std::span<const RideScenery> near, i32 own)
    {
        f32 plain = 0;
        f32 themed = 0;
        std::map<i32, f32> by_theme;
        for (const RideScenery& s : near)
        {
            if (s.theme == 0)
            {
                plain += s.fills;
                continue;
            }
            themed += s.fills;
            by_theme[s.theme] += s.fills;
        }
        const auto most = std::ranges::max_element(by_theme, { }, [](const auto& t) { return t.second; });
        if (most == by_theme.end() || plain >= most->second)
            return { std::min(plain, 1.0f) };
        f32 filled = std::max(most->second - (themed - most->second), 0.0f);
        if (own != 0)
            filled *= most->first == own ? kOwnTheme : kOtherTheme;
        return { std::min(filled, 1.0f) };
    }

    units::Share scenery_filled(const save::model::Ride* ride, std::span<const save::model::PlacedObject> objects, const RideSceneryKinds* kinds)
    {
        if (ride->stations.empty() || !ride->stations.front().entrance_spot)
            return { };
        const save::model::PlacementSpot& door = *ride->stations.front().entrance_spot;
        std::vector<RideScenery> near;
        for (const save::model::PlacedObject& o : objects)
        {
            if (o.hidden || o.fixture || std::abs(o.col - door.col) > kReach || std::abs(o.row - door.row) > kReach)
                continue;
            if (const auto kind = kinds->scenery.find(kind_key(o.overlay, o.symbol)); kind != kinds->scenery.end())
                near.push_back(kind->second);
        }
        const auto theme = kinds->ride_themes.find(kind_key(ride->base.overlay_path, ride->base.symbol));
        return scenery_filled(near, theme != kinds->ride_themes.end() ? theme->second : 0);
    }

} // namespace rct3::simulation
