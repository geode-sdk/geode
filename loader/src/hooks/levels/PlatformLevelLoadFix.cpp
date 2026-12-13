#include <Geode/Geode.hpp>
#include <Geode/modify/LocalLevelManager.hpp>

using namespace geode::prelude;

class $modify(MLE_LocalLevelManager, LocalLevelManager) {

    std::string getMainLevelString(int id) {

        // Solo procesar los niveles personalizados para Neo PS.
        if (id >= 6001 && id <= 6012) {

            // Ruta persistente:
            // Geode/config/omarstudios.neo_launcher/levels/<id>.txt
            auto levelPath =
                Mod::get()->getConfigDir() /
                "levels" /
                (utils::numToString(id) + ".txt");

            // Leer directamente desde el sistema de archivos.
            auto read = file::readString(levelPath);

            if (read) {
                auto levelData = read.unwrap();

                if (!levelData.empty()) {
                    return levelData;
                }

                log::warn(
                    "PlatformLevelLoadFix: Level {} is empty",
                    id
                );
            }
            else {
                log::warn(
                    "PlatformLevelLoadFix: Could not read level {}: {}",
                    id,
                    read.unwrapErr()
                );
            }
        }

        // Mantener el comportamiento original del juego.
        return LocalLevelManager::getMainLevelString(id);
    }
};
// Worlds 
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
