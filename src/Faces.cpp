#include "Faces.hpp"
#include <Geode/loader/Mod.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <regex>
#include <sstream>
#include <vector>

using namespace geode::prelude;

namespace {
    struct FaceData {
        std::string name;
        double star = 0.0;
        std::string stem;
    };

    std::vector<FaceData> s_faces;
    bool s_loaded = false;

    // Formato: categoria,orden,nombre,archivo,estrellas,estimado
    void load() {
        if (s_loaded) return;
        s_loaded = true;

        auto content = file::readString(Mod::get()->getResourcesDir() / "data" / "difficulties.csv");
        if (content.isErr()) {
            log::warn("Could not read difficulties.csv");
            return;
        }

        static const std::regex variantPrefix("^[A-Z]+_");
        std::istringstream stream(content.unwrap());
        std::string line;
        bool header = true;
        while (std::getline(stream, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (header) { header = false; continue; }
            if (line.empty()) continue;

            std::vector<std::string> cols;
            std::istringstream row(line);
            std::string cell;
            while (std::getline(row, cell, ',')) cols.push_back(cell);
            if (cols.size() < 5) continue;

            try {
                FaceData face;
                face.name = cols[2];
                face.star = std::stod(cols[4]);
                auto file = cols[3].substr(cols[3].find_last_of('/') + 1);
                face.stem = std::regex_replace(file, variantPrefix, "", std::regex_constants::format_first_only);
                s_faces.push_back(face);
            }
            catch (...) {
                log::warn("Bad row in difficulties.csv: {}", line);
            }
        }

        std::sort(s_faces.begin(), s_faces.end(), [](auto const& a, auto const& b) {
            return a.star < b.star;
        });
    }
}

namespace DemonsExpansion {
    int faceCount() {
        load();
        return static_cast<int>(s_faces.size());
    }

    int faceForStar(double star) {
        load();
        if (s_faces.empty()) return -1;
        auto it = std::lower_bound(s_faces.begin(), s_faces.end(), star,
            [](FaceData const& f, double s) { return f.star < s; });
        if (it == s_faces.end()) return static_cast<int>(s_faces.size()) - 1;
        if (it == s_faces.begin()) return 0;
        auto prev = it - 1;
        bool usePrev = (star - prev->star) <= (it->star - star);
        return static_cast<int>(usePrev ? (prev - s_faces.begin()) : (it - s_faces.begin()));
    }

    int faceByName(std::string const& name) {
        load();
        for (size_t i = 0; i < s_faces.size(); i++) {
            if (s_faces[i].name == name) return static_cast<int>(i);
        }
        return -1;
    }

    std::string faceName(int face) {
        load();
        if (face < 0 || face >= static_cast<int>(s_faces.size())) return "";
        return s_faces[face].name;
    }

    std::string faceFrame(int face, GJDifficultyName name, GJFeatureState state) {
        load();
        if (face < 0 || face >= static_cast<int>(s_faces.size())) return "";
        bool isLong = name == GJDifficultyName::Long;
        const char* prefix = state == GJFeatureState::Mythic ? (isLong ? "ML_" : "MS_")
            : state == GJFeatureState::Legendary ? (isLong ? "LL_" : "LS_")
            : (isLong ? "L_" : "S_");
        return fmt::format("{}/{}{}", Mod::get()->getID(), prefix, s_faces[face].stem);
    }
}
