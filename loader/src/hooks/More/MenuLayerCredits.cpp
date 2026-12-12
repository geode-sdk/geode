#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/FLAlertLayer.hpp>


using namespace geode::prelude;

class $modify(NeoMenuLayer, MenuLayer) {

    bool init() {
        if (!MenuLayer::init())
            return false;

        // Obtener el menú lateral derecho
        auto rightMenu = typeinfo_cast<CCMenu*>(
            this->getChildByID("right-side-menu")
        );

        if (!rightMenu)
            return true;

        // Obtener el botón Daily Chest
        auto dailyButton = typeinfo_cast<CCMenuItemSpriteExtra*>(
            rightMenu->getChildByID("daily-chest-button")
        );

        if (!dailyButton)
            return true;

        // Evitar duplicar el botón
        if (rightMenu->getChildByID("neo-credits-button"))
            return true;

        // Sprite original de Geometry Dash
        auto creditsSprite = CCSprite::createWithSpriteFrameName(
            "communityCreditsBtn_001.png"
        );

        if (!creditsSprite)
            return true;

        // Crear botón
        auto creditsButton = CCMenuItemSpriteExtra::create(
            creditsSprite,
            this,
            menu_selector(NeoMenuLayer::onNeoCredits)
        );

        if (!creditsButton)
            return true;

        creditsButton->setID("neo-credits-button");

        // Colocarlo encima de Daily Chest
        creditsButton->setPosition(
            dailyButton->getPosition() + ccp(0.f, 45.f)
        );

        // Añadir al menú lateral
        rightMenu->addChild(creditsButton);

        return true;
    }

    // Acción del botón
    void onNeoCredits(CCObject* sender) {

        auto alert = FLAlertLayer::create(
            nullptr,
            "NEO PS - CREDITS",
            "<cy>Neo PS</c>"
            "\n<co>Game Owner: RobTop Games</c>"
            "\n<cg>Neo PS Developer: Omar</c>"
            "\n<cl>Special Thanks: Geode SDK, GDPSFH, Jolaf, germannoob</c>"
            "\n\n<cy>And everyone help!</c>",
            "Close",
            nullptr,
            320.f
        );

        if (!alert)
            return;

        // Obtener elementos originales del popup
        auto layer = alert->m_mainLayer;

        if (layer) {

            auto background = typeinfo_cast<CCScale9Sprite*>(
                layer->getChildByID("background")
            );

            if (background) {

                // Ocultar fondo original
                background->setVisible(false);

                // Crear caja con recursos del juego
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

                    // Detrás del contenido del popup
                    layer->addChild(box, -2);
                }
            }
        }

        // Mostrar popup original
        alert->show();
    }
};
