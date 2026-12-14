#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/FLAlertLayer.hpp>

using namespace geode::prelude;
class $modify(NeoMenuLayer, MenuLayer) {

    bool init() {
        if (!MenuLayer::init())
            return false;

        // Obtener el menú de noticias.
        auto newsMenu = typeinfo_cast<CCMenu*>(
            this->getChildByID("news-menu")
        );

        if (!newsMenu)
            return true;

        // Obtener el botón News original.
        auto newsButton = typeinfo_cast<CCMenuItemSpriteExtra*>(
            newsMenu->getChildByID("news-button")
        );

        if (!newsButton)
            return true;

        // Evitar duplicados.
        if (newsMenu->getChildByID("neo-credits-button"))
            return true;

        // Cargar credits.png desde los recursos de Geode.
        auto creditsPath =
            Mod::get()->getResourcesDir() / "geode.loader/credits.png";

        auto pathString = creditsPath.string();

        auto creditsSprite = CCSprite::create(
            pathString.c_str()
        );

        if (!creditsSprite) {
            log::warn("NeoCredits: Cannot load credits.png");
            return true;
        }

        // Ajustar el tamaño del botón.
        creditsSprite->setScale(0.10f);

        // Crear botón.
        auto creditsButton = CCMenuItemSpriteExtra::create(
            creditsSprite,
            this,
            menu_selector(NeoMenuLayer::onNeoCredits)
        );

        if (!creditsButton)
            return true;

        creditsButton->setID("neo-credits-button");

        // Colocar a la izquierda del botón News.
        creditsButton->setPosition(
            newsButton->getPosition() + ccp(-45.f, 0.f)
        );

        // Añadir al mismo menú de noticias.
        newsMenu->addChild(creditsButton, 10);

        return true;
    }

    // Acción del botón Credits.
    void onNeoCredits(CCObject* sender) {

        auto alert = FLAlertLayer::create(
            nullptr,
            "NEO PS - CREDITS",
            "<cy>Neo PS</c>"
            "\n<co>Game Owner: RobTop Games</c>"
            "\n<cg>Neo PS Developer: Omar</c>"
            "\n<cl>Special Thanks: Geode SDK, GDPSFH, Jolaf, germannoob</c>"
            "\n\n<cy>And everyone Thanks for all :heart:!</c>",
            "Close",
            nullptr,
            320.f
        );

        if (!alert)
            return;

        auto layer = alert->m_mainLayer;

        if (layer) {

            auto background = typeinfo_cast<CCScale9Sprite*>(
                layer->getChildByID("background")
            );

            if (background) {

                background->setVisible(false);

                auto box = CCScale9Sprite::create(
                    "GJ_square01.png",
                    CCRect(0.f, 0.f, 80.f, 80.f)
                );

                if (box) {
                    box->setContentSize(
                        background->getContentSize()
                    );

                    box->setPosition(
                        background->getPosition()
                    );

                    box->setID("neo-credits-background");

                    layer->addChild(box, -2);
                }
            }
        }

        alert->show();
    }
};
