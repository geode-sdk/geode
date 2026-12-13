#include <Geode/Geode.hpp>
#include <Geode/modify/LocalLevelManager.hpp>

using namespace geode::prelude;

class $modify(MLE_LocalLevelManager, LocalLevelManager) {
    std::string getMainLevelString(int id) {

        bool isNeoLevel = id >= 6001 && id <= 6012;
        bool isWorldLevel = id >= 7001 && id <= 7099;

        if (isNeoLevel || isWorldLevel) {
            auto levelDir = Mod::get()->getConfigDir() / "levels";

            if (isWorldLevel)
                levelDir /= "world";

            auto levelPath = levelDir /
                (utils::numToString(id) + ".txt");

            auto read = file::readString(levelPath);

            if (read) {
                auto levelData = read.unwrap();

                if (!levelData.empty())
                    return levelData;
            }

            log::warn(
                "Neo Level: Could not load level {}",
                id
            );
        }

        return LocalLevelManager::getMainLevelString(id);
    }
};
