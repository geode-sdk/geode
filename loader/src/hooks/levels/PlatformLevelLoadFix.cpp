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
