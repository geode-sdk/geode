#include <Geode/Geode.hpp>
#include <Geode/modify/LevelTools.hpp>

#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/LocalLevelManager.hpp>
#include "NeoLevelResources.hpp"
#include "world/NeoWorldLevels.hpp"

using namespace geode::prelude;

class $modify(NeoLevelTools, LevelTools) {
    static GJGameLevel* getLevel(int pLevelID, bool pLoaded) {
if ((pLevelID >= 23 && pLevelID <= 6012) ||
    NeoWorldLevels::find(pLevelID)) {
    NeoLevelResources::sync();
}
        struct LevelInfo {
            int id;
            const char* name;
            int song;
            int stars;
            GJDifficulty difficulty;
        };

        static const LevelInfo breezeLevels[] = {
            {6001, "Over The Clouds", 1096146, 3, GJDifficulty::Normal},
            {6002, "into the zone",   1100206, 5, GJDifficulty::Hard},
            {6003, "Ghost Ship",      1097395, 6, GJDifficulty::Harder},
            {6004, "Bitsplosion",     1029200, 9, GJDifficulty::Insane},
            {6005, "Skittles",         408406, 6, GJDifficulty::Harder},
            {6006, "Hydra",            725417, 8, GJDifficulty::Insane},
            {6007, "Cloud Buster",    1154664, 7, GJDifficulty::Harder},
            {6008, "Level Up",        1213514, 7, GJDifficulty::Harder},
            {6009, "Prism",            894861, 8, GJDifficulty::Insane},
            {6010, "Peer Gynt",        724710, 9, GJDifficulty::Insane},
            {6011, "Ghost Retention",  750153, 6, GJDifficulty::Harder},
            {6012, "Anaconda",        10009134, 5, GJDifficulty::Hard}
            {23, "Explorers", 23, 10, GJDifficulty::Insane},
            {4001, "Press Start", 4001, 3, GJDifficulty::Normal},
            {4002, "Nock Em", 4002, 4, GJDifficulty::Hard},
            {4003, "Power Trip", 4003, 3, GJDifficulty::Normal},
            {1001, "The Seven Seas", 1001, 2, GJDifficulty::Easy},
            {1002, "Airbone Robots", 1002, 3, GJDifficulty::Normal},
            {1003, "Viking Arena", 1003, 4, GJDifficulty::Hard},
        };

        for (auto const& info : breezeLevels) {
            if (info.id != pLevelID)
                continue;

            auto level = GJGameLevel::create();

            if (!level)
                return nullptr;

            level->m_levelID = info.id;
            level->m_levelName = info.name;
            level->m_songID = info.song;
            level->m_audioTrack = -1;
            level->m_stars = info.stars;
            level->m_difficulty = info.difficulty;
            level->m_coins = 3;
            level->m_levelType = GJLevelType::Main;

            // Load the level data from the packaged TXT.
            level->m_levelString =
                LocalLevelManager::get()->getMainLevelString(info.id);

            return level;
        }

// Neo World levels.
if (auto info = NeoWorldLevels::find(pLevelID)) {
    auto level = GJGameLevel::create();

    if (!level)
        return nullptr;

    level->m_levelID = info->id;
    level->m_levelName = info->name;
    level->m_songID = info->song;
    level->m_audioTrack = -1;
    level->m_stars = info->stars;
    level->m_difficulty = info->difficulty;
    level->m_coins = 3;
    level->m_levelType = GJLevelType::Main;

    level->m_levelString =
        LocalLevelManager::get()->getMainLevelString(info->id);

    return level;
}

        // All official levels retain their original behavior.
        return LevelTools::getLevel(pLevelID, pLoaded);
    }
};
