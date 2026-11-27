#include "Lists.hpp"
#include "Faces.hpp"
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/Mod.hpp>
#include <Geode/utils/file.hpp>
#include <map>
#include <sstream>
#include <vector>

using namespace geode::prelude;

namespace {
    // Orden de carga = prioridad: el primero que aparezca para un level_id gana.
    std::map<int, LadderDemon> s_listDemons;

    // Formato: level_id,nombre,posicion,dificultad_mod,sprite
    // sprite = índice de sprite DIB (1 a 30)
    void loadCSV(const std::string& fileName) {
        auto path = Mod::get()->getResourcesDir() / "data" / fileName;
        auto content = file::readString(path);
        if (content.isErr()) {
            log::warn("Could not read {}", fileName);
            return;
        }

        std::istringstream stream(content.unwrap());
        std::string line;
        bool isHeader = true;
        while (std::getline(stream, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (isHeader) { isHeader = false; continue; }
            if (line.empty()) continue;

            std::vector<std::string> cols;
            std::istringstream row(line);
            std::string cell;
            while (std::getline(row, cell, ',')) cols.push_back(cell);
            if (cols.size() < 5) continue;

            try {
                LadderDemon demon;
                demon.id = std::stoi(cols[0]);
                demon.name = cols[3];
                demon.face = DemonsExpansion::faceByName(demon.name);
                if (demon.face >= 0) demon.name = DemonsExpansion::faceName(demon.face);
                demon.difficulty = std::stoi(cols[4]);
                if (demon.face < 0) demon.face = DemonsExpansion::faceForStar(static_cast<double>(demon.difficulty));
                if (demon.face >= 0) {
                    demon.difficulty = demon.face + 1;
                    demon.name = DemonsExpansion::faceName(demon.face);
                }
                else demon.difficulty = 0;
                if (demon.id > 0 && demon.difficulty > 0) s_listDemons.emplace(demon.id, demon);
            }
            catch (...) {
                log::warn("Bad row in {}: {}", fileName, line);
            }
        }
    }
}

namespace DemonsExpansion {
    LadderDemon* listDemonForLevel(int levelID) {
        auto it = s_listDemons.find(levelID);
        return it != s_listDemons.end() ? &it->second : nullptr;
    }
}

$on_game(Loaded) {
    s_listDemons.clear();
    loadCSV("silent_list.csv");
    loadCSV("impossible_list.csv");
    loadCSV("demonlist.csv");
    loadCSV("aredl.csv");
    log::info("Loaded {} list demons", s_listDemons.size());
}
