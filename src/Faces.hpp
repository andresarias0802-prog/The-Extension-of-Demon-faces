#pragma once
#include <Geode/Enums.hpp>
#include <Geode/GeneratedPredeclare.hpp>
#include <string>

namespace DemonsExpansion {
    int faceCount();
    int faceForStar(double star);
    int faceByName(std::string const& name);
    std::string faceName(int face);
    std::string faceFrame(int face, GJDifficultyName name, GJFeatureState state);
}
