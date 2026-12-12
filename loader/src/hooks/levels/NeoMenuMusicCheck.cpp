#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "SongDownloadAlert.hpp"

using namespace geode::prelude;

namespace {
    bool s_bypassMusicCheck = false;

    void continueToGame(MenuLayer* layer) {
        s_bypassMusicCheck = true;
        layer->onPlay(nullptr);
    }
}

class $modify(NeoMenuMusicCheck, MenuLayer) {
    void onPlay(CCObject* sender) {
        // Permitir continuar sin volver a mostrar la ventana.
        if (s_bypassMusicCheck) {
            s_bypassMusicCheck = false;
            MenuLayer::onPlay(sender);
            return;
        }

        auto missing = SongDownloadAlert::getMissingSongs();

        // No faltan canciones: continuar normalmente.
        if (missing.empty()) {
            MenuLayer::onPlay(sender);
            return;
        }

        Ref<MenuLayer> self = this;

        createQuickPopup(
            "Neo PS - Required Songs",
            "Some songs required by Neo PS levels "
            "are missing.\n\n"
            "Missing songs: <cy>" +
            std::to_string(missing.size()) +
            "</c>\n\n"
            "Would you like to download them now?",

            "Later",
            "Download",

            [self, missing](auto, bool confirmed) {
                // Cancelar: continuar sin descargar.
                if (!confirmed) {
                    continueToGame(self);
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

                        // Continuar incluso si falla alguna descarga.
                        continueToGame(self);
                    }
                );
            }
        );
    }
};
