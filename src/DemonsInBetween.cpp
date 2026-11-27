#include "DemonsInBetween.hpp"
#include "Lists.hpp"
#include "Faces.hpp"
#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/GameStatsManager.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/ui/Notification.hpp>
#include <jasmine/mod.hpp>
#include <jasmine/search.hpp>
#include <jasmine/setting.hpp>
#include <jasmine/string.hpp>
#include <jasmine/web.hpp>
#include <matjson/std.hpp>

using namespace geode::prelude;
using namespace jasmine::mod;

std::map<int, LadderDemon> DemonsInBetween::gddl;
std::map<int, std::vector<std::string>> DemonsInBetween::gddlDifficulties = {};

// Yes, this is hardcoded, but surely I'll update this when a new top 1 is rated, right? Right? ...Right?
constexpr int hardestDemon = 149992717;

$on_game(Loaded) {
    spawn(
        web::WebRequest().get("https://docs.google.com/spreadsheets/d/1qKlWKpDkOpU1ZF6V6xGfutDY2NvcA8MNPnsv6GBkKPQ/gviz/tq?tqx=out:csv&sheet=GDDL"),
        [](web::WebResponse res) {
            if (!res.ok()) {
                auto errorString = fmt::format("Failed to fetch GDDL data: HTTP {}", res.code());
                log::error("{}", errorString);
                Notification::create(errorString, NotificationIcon::Error)->show();
                return;
            }

            constexpr std::array difficulties = {
                0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 11, 12, 13, 14, 14, 15, 15, 16, 17, 18, 19, 20,
                21, 21, 22, 22, 23, 24, 24, 25, 25, 26, 26, 27, 27, 28, 28, 29
            };
            constexpr std::array mainLevels = { 0, 14, 18, 20 };

            auto str = jasmine::web::getString(res);
            auto index = str.find('\n');
            if (index == std::string::npos) index = str.size();
            auto keys = string::splitView(std::string_view(str.data() + 1, index - 2), "\",\"");
            for (auto line : jasmine::string::SplitIterator(std::string_view(str.data() + index + 1, str.size() - index - 1), "\n")) {
                auto values = string::splitView(line.substr(1, line.size() - 2), "\",\"");
                LadderDemon demon;
                for (size_t j = 0; j < keys.size() && j < values.size(); j++) {
                    auto key = keys[j];
                    auto value = values[j];
                    if (key == "ID") {
                        if (auto num = numFromString<int>(value)) demon.id = num.unwrap();
                        if (demon.id == hardestDemon) demon.difficulty = 30;
                        if (demon.id < mainLevels.size()) demon.id = mainLevels[demon.id];
                        if (demon.id < 1) break;
                    }
                    else if (key == "Tier") {
                        if (auto num = numFromString<double>(value)) demon.tier = num.unwrap();
                        if (demon.id != hardestDemon) {
                            int roundedTier = round(demon.tier);
                            demon.difficulty = roundedTier < difficulties.size() ? difficulties[roundedTier] : 29;
                        }
                        else break;
                    }
                    else if (key == "Enjoyment") {
                        if (auto num = numFromString<double>(value)) demon.enjoyment = num.unwrap();
                    }
                }
                if (demon.id > 0 && demon.difficulty > 0) {
                    demon.face = demon.id == hardestDemon ? DemonsExpansion::faceCount() - 1 : DemonsExpansion::faceForStar(demon.tier);
                    if (demon.face < 0) continue;
                    demon.name = DemonsExpansion::faceName(demon.face);
                    demon.difficulty = demon.face + 1;
                    DemonsInBetween::gddl.emplace(demon.id, demon);
                }
            }

            DemonsInBetweenLoadedEvent().send(DemonsInBetween::gddl);

            auto successString = fmt::format("Loaded GDDL data with {} demons", DemonsInBetween::gddl.size());
            log::info("{}", successString);
            Notification::create(successString, NotificationIcon::Success)->show();
        }
    );
}

LadderDemon* DemonsInBetween::demonForLevel(int levelID) {
    if (auto listDemon = DemonsExpansion::listDemonForLevel(levelID)) return listDemon;
    auto demon = gddl.find(levelID);
    return demon != gddl.end() ? &demon->second : nullptr;
}

CCPoint DemonsInBetween::offsetForDifficulty(int difficulty, GJDifficultyName name) {
    return CCPoint { 0.0f, 0.0f };
}

CCSprite* DemonsInBetween::spriteForDifficulty(const CCPoint& position, int difficulty, GJDifficultyName name, GJFeatureState state, int face) {
    auto frame = DemonsExpansion::faceFrame(face, name, state);
    auto sprite = CCSprite::createWithSpriteFrameName(frame.c_str());
    sprite->setPosition(position);
    sprite->setID("between-difficulty-sprite"_spr);
    return sprite;
}

GJFeatureState DemonsInBetween::stateForLevel(GJGameLevel* level) {
    auto state = level->m_featured != 0 ? (GJFeatureState)(level->m_isEpic + 1) : GJFeatureState::None;
    if (state == GJFeatureState::Legendary && !jasmine::setting::getValue<bool>("enable-legendary")) state = GJFeatureState::None;
    else if (state == GJFeatureState::Mythic && !jasmine::setting::getValue<bool>("enable-mythic")) state = GJFeatureState::None;
    return state;
}

namespace {
    int bucketKey(int tier) {
        auto face = DemonsExpansion::faceForStar(static_cast<double>(tier));
        return face >= 0 ? face + 1 : 0;
    }
}

DemonBreakdown DemonsInBetween::createBreakdown() {
    DemonBreakdown breakdown;
    auto size = static_cast<size_t>(DemonsExpansion::faceCount()) + 1;
    breakdown.classic.assign(size, 0);
    breakdown.platformer.assign(size, 0);

    auto glm = GameLevelManager::get();
    auto gsm = GameStatsManager::get();

    constexpr std::array mainDemons = { 14, 18, 20 };
    for (auto levelID : mainDemons) {
        if (!gsm->hasCompletedMainLevel(levelID)) continue;
        breakdown.classic[0]++;
        auto demon = DemonsInBetween::demonForLevel(levelID);
        breakdown.classic[demon && demon->difficulty > 0 ? demon->difficulty : bucketKey(4)]++;
    }

    for (auto [_, level] : CCDictionaryExt<const char*, GJGameLevel*>(glm->m_onlineLevels)) {
        if (level->m_stars.value() < 10 || level->m_normalPercent.value() < 100 || !gsm->hasCompletedLevel(level)) continue;

        auto& completionCount = level->isPlatformer() ? breakdown.platformer : breakdown.classic;
        completionCount[0]++;

        if (auto demon = DemonsInBetween::demonForLevel(level->m_levelID.value())) {
            if (demon->difficulty > 0) completionCount[demon->difficulty]++;
        }
        else {
            switch (level->m_demonDifficulty) {
                case 3: completionCount[bucketKey(4)]++; break;
                case 4: completionCount[bucketKey(7)]++; break;
                case 0: completionCount[bucketKey(11)]++; break;
                case 5: completionCount[bucketKey(15)]++; break;
                case 6: completionCount[bucketKey(23)]++; break;
            }
        }
    }

    breakdown.weekly = glm->getCompletedWeeklyLevels();
    breakdown.event = glm->getCompletedEventLevels(10, 10);
    breakdown.gauntlet = glm->getCompletedGauntletDemons();

    return breakdown;
}

template <class T, class Key>
Result<std::vector<T>> getVector(const matjson::Value& value, Key&& key) {
    return value.get(std::forward<Key>(key)).andThen([](const matjson::Value& value) -> Result<std::vector<T>> {
        if (!value.isArray()) return Err("not an array");
        std::vector<T> arr;
        for (size_t i = 0; i < value.size(); i++) {
            T item {};
            GEODE_UNWRAP_INTO(item, value[i].as<T>());
            arr.push_back(item);
        }
        return Ok(arr);
    });
}

Result<DemonBreakdown> matjson::Serialize<DemonBreakdown>::fromJson(const matjson::Value& value) {
    if (!value.isObject()) return Err("Expected object");
    DemonBreakdown breakdown;
    if (auto classic = getVector<int>(value, "classic")) breakdown.classic = classic.unwrap();
    if (auto platformer = getVector<int>(value, "platformer")) breakdown.platformer = platformer.unwrap();
    if (auto weekly = value.get<int>("weekly")) breakdown.weekly = weekly.unwrap();
    if (auto event = value.get<int>("event")) breakdown.event = event.unwrap();
    if (auto gauntlet = value.get<int>("gauntlet")) breakdown.gauntlet = gauntlet.unwrap();
    return Ok(breakdown);
}

matjson::Value matjson::Serialize<DemonBreakdown>::toJson(const DemonBreakdown& breakdown) {
    return matjson::makeObject({
        { "classic", breakdown.classic },
        { "platformer", breakdown.platformer },
        { "weekly", breakdown.weekly },
        { "event", breakdown.event },
        { "gauntlet", breakdown.gauntlet }
    });
}
