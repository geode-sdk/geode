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
        {7001, "World Level 1", 0, 0, GJDifficulty::Normal},
        {7002, "World Level 2", 0, 0, GJDifficulty::Normal},
        {7003, "World Level 3", 0, 0, GJDifficulty::Normal},
    };

    inline const LevelInfo* find(int id) {
        for (auto const& level : levels) {
            if (level.id == id)
                return &level;
        }

        return nullptr;
    }
}
