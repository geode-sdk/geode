#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>

#include <server/Server.hpp>
#include <ui/mods/sources/ModSource.hpp>
#include <ui/mods/popups/ModPopup.hpp>

using namespace geode::prelude;

namespace NeoNodeIDs {

    constexpr char MOD_ID[] = "geode.node-ids";

    void installMod() {
        // Mantener la tarea activa mientras se consulta el servidor.
        static async::TaskHolder<
            server::ServerResult<server::ServerModMetadata>
        > task;

        task.spawn(
            server::getMod(MOD_ID),
            [](server::ServerResult<server::ServerModMetadata> result) {

                if (!result.isOk()) {
                    auto error = std::move(result).unwrapErr();

                    FLAlertLayer::create(
                        "Node IDs",
                        fmt::format(
                            "The mod information could not be obtained.\n\n{}",
                            error.details
                        ),
                        "OK"
                    )->show();

                    return;
                }

                auto metadata = std::move(result).unwrap();

                if (metadata.id != MOD_ID || metadata.versions.empty()) {
                    FLAlertLayer::create(
                        "Node IDs",
                        "No valid version of the mod was found.",
                        "OK"
                    )->show();

                    return;
                }

                // Comprobar GD, Geode y plataforma.
                auto const& version = metadata.latestVersion();

                auto compatibility = version.checkTargetVersions();

                if (!compatibility) {
                    FLAlertLayer::create(
                        "Node IDs - No Compatible",
                        compatibility.unwrapErr(),
                        "OK"
                    )->show();

                    return;
                }

                // Comprobar nuevamente si ya está instalado.
                if (Loader::get()->getInstalledMod(MOD_ID)) {
                    FLAlertLayer::create(
                        "Node IDs",
                        "The Mod is Already installed",
                        "OK"
                    )->show();

                    return;
                }

                // Utilizar el instalador oficial de Geode.
                ModSource source(std::move(metadata));
                source.startInstall();
            }
        );
    }

    void showPrompt() {
        static bool alreadyShown = false;

        if (alreadyShown)
            return;

        if (Loader::get()->getInstalledMod(MOD_ID))
            return;

        alreadyShown = true;

        geode::createQuickPopup(
            "Neo PS - Node IDs",
            "Do you want to allow Geode to download and install"
            "<cy>Node IDs</c> using geode??\n\n"
            "The installation will use the official system of "
            "Geode downloads and dependencies.",
            "Cancel",
            "Allow",
            [](auto, bool allow) {
                if (!allow)
                    return;

                installMod();
            }
        );
    }
}

// Mostrar el aviso al entrar al menú principal.
class $modify(NeoNodeIDsMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init())
            return false;

        NeoNodeIDs::showPrompt();

        return true;
    }
};
