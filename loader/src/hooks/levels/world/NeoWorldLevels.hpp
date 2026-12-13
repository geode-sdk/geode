#pragma once

#include <Geode/Geode.hpp>
#include <Geode/binding/GJGameLevel.hpp>

namespace NeoWorldLevels {

    struct LevelInfo {
        int id;
        const char* name;
        int song;
        int stars;
        GJDifficulty difficulty;
    };

    // IDs reservados para Neo World.
    inline constexpr LevelInfo levels[] = {
        {4001, "Press Start", 4001, 3, GJDifficulty::Normal},
        {4002, "Nock Em", 4002, 4, GJDifficulty::Hard},
        {4003, "Power Trip", 4003, 3, GJDifficulty::Normal},
    };

    inline const LevelInfo* find(int id) {
        for (auto const& level : levels) {
            if (level.id == id)
                return &level;
        }

        return nullptr;
    }
}
