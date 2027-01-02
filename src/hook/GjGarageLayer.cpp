#include "RLConstants.hpp"
#include "utils/CachedSettings.hpp"
#include "utils/RLArgon.hpp"
#include "utils/RLData.hpp"

#include <Geode/Geode.hpp>
#include <Geode/utils/async.hpp>
#include <capeling.garage-stats-menu/stats_api.hpp>

using namespace geode::prelude;
using namespace rl;

$execute {
    if (CachedSettings::get()->disableGarageStats) {
        return;
    }

    // Sparks
    stats_api::registerStatItem(
        "rl-sparks"_spr,
        []() -> CCNode* {
            return CCSprite::createWithSpriteFrameName(
                "RL_starMed.png"_spr
            );
        },
        0,
        0.54f
    );

    // Planets
    stats_api::registerStatItem(
        "planets-collected"_spr,
        []() -> CCNode* {
            return CCSprite::createWithSpriteFrameName(
                "RL_planetMed.png"_spr
            );
        },
        0,
        0.54f
    );

    // Coins
    stats_api::registerStatItem(
        "coins-collected"_spr,
        []() -> CCNode* {
            return CCSprite::createWithSpriteFrameName(
                "RL_BlueCoinSmall.png"_spr
            );
        },
        0,
        0.54f
    );

    // Votes
    stats_api::registerStatItem(
        "votes-collected"_spr,
        []() -> CCNode* {
            return CCSprite::createWithSpriteFrameName(
                "RL_commVote01.png"_spr
            );
        },
        0,
        0.54f
    );

    // Blueprint points
    stats_api::registerStatItem(
        "points-collected"_spr,
        []() -> CCNode* {
            return CCSprite::createWithSpriteFrameName(
                "RL_blueprintPoint01.png"_spr
            );
        },
        0,
        0.54f
    );

    // Fetch RatedLayouts profile statistics
    static async::TaskHolder<Result<matjson::Value>> profileTask;

    profileTask.spawn(
        LocalEndpoint::getWithAuth("profile"),
        [](Result<matjson::Value> res) {
            if (res.isErr()) {
                log::warn("GarageLayer: {}", res.unwrapErr());
                return;
            }

            auto json = std::move(res).unwrap();
            auto statsOrErr = json.as<RLUserStats>();

            if (statsOrErr.isErr()) {
                log::warn(
                    "GarageLayer: Unable to parse stats: {}",
                    statsOrErr.unwrapErr()
                );
                return;
            }

            RLUserStats stats = statsOrErr.unwrap();

            CachedSettings::update()->userData.init(stats);

            log::info(
                "Profile data - points: {}, stars: {}",
                stats.points,
                stats.stars
            );

            stats_api::setDisplayedNumber(
                "rl-sparks"_spr,
                stats.stars
            );

            stats_api::setDisplayedNumber(
                "planets-collected"_spr,
                stats.planets
            );

            stats_api::setDisplayedNumber(
                "coins-collected"_spr,
                stats.coins
            );

            stats_api::setDisplayedNumber(
                "votes-collected"_spr,
                stats.votes
            );

            stats_api::setDisplayedNumber(
                "points-collected"_spr,
                stats.points
            );
        }
    );
}
