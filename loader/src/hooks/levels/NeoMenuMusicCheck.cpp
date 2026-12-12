#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "SongDownloadAlert.hpp"
using namespace geode::prelude;
class $modify(NeoMenuMusicCheck, MenuLayer) {
    void onPlay(CCObject* sender) {
        // Comprobar las canciones requeridas.
        auto missing = SongDownloadAlert::getMissingSongs();
        // Si están todas descargadas, continuar normalmente.
        if (missing.empty()) {
            MenuLayer::onPlay(sender);
            return;
        }
        // Mantener vivo MenuLayer mientras se realiza la descarga.
        Ref<MenuLayer> self = this;
        // Pedir confirmación antes de descargar.
        createQuickPopup(
            "Neo PS - Required Songs",

            "Some songs required by Neo PS levels "
            "are missing.\n\n"
            "Missing songs: <cy>" +
            std::to_string(missing.size()) +
            "</c>\n\n"
            "Would you like to download them now? But wait, If you have active mobile data now, don't do it.",

            "Later",
            "Download",

[self, missing](auto, bool confirmed) {
    // Cancelar: entrar al juego sin descargar canciones.
    if (!confirmed) {
        self->MenuLayer::onPlay(nullptr);
        return;
    }

    // Descargar las canciones faltantes.
    SongDownloadAlert::show(
        missing,
        [self](const std::vector<int>& failed) {
            if (!failed.empty()) {
                log::warn(
                    "Neo PS: Continuing with {} missing song(s).",
                    failed.size()
                );
            }

            // Continuar incluso si fallaron las descargas.
            self->MenuLayer::onPlay(nullptr);
        }
    );
}
            
        );
    }
};
