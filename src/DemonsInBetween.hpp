#include <cocos2d.h>
#include <vector>
#include <DemonsInBetweenAPI.hpp>
#include <Geode/Enums.hpp>
#include <Geode/GeneratedPredeclare.hpp>
#include <matjson.hpp>

struct DemonBreakdown {
    std::vector<int> classic = {};
    std::vector<int> platformer = {};
    int weekly = 0;
    int event = 0;
    int gauntlet = 0;
};

template <>
struct matjson::Serialize<DemonBreakdown> {
    static geode::Result<DemonBreakdown> fromJson(const matjson::Value& value);
    static matjson::Value toJson(const DemonBreakdown& breakdown);
};

namespace DemonsInBetween {
    extern std::map<int, LadderDemon> gddl;
    extern std::map<int, std::vector<std::string>> gddlDifficulties;

    LadderDemon* demonForLevel(int levelID);
    cocos2d::CCPoint offsetForDifficulty(int difficulty, GJDifficultyName name);
    cocos2d::CCSprite* spriteForDifficulty(const cocos2d::CCPoint& position, int difficulty, GJDifficultyName name, GJFeatureState state, int face = -1);
    GJFeatureState stateForLevel(GJGameLevel* level);
    cocos2d::CCScene* browseScene(int difficulty);
    DemonBreakdown createBreakdown();
}
