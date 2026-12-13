#include <Geode/Geode.hpp>
#include <Geode/modify/OptionsLayer.hpp>
using namespace geode::prelude;

class $modify(AltOptionsLayer, OptionsLayer) {
    void customSetup() {
        OptionsLayer::customSetup();

        auto menu = this->m_mainLayer->getChildByID("options-menu");

        menu->getChildByID("options-button")->setPositionX(menu->getChildByID("account-button")->getPositionX());
        if (!menu->getChildByID("graphics-button")) {
            if (auto songsButton = menu->getChildByID("songs-button")) {
                songsButton->setVisible(false);
            }

            if (auto parentalButton = static_cast<CCMenuItemSpriteExtra*>(menu->getChildByID("parental-button"))) {
                auto sprite = static_cast<ButtonSprite*>(parentalButton->getNormalImage());
                sprite->m_width = 78;
                sprite->setString("Parent");
            }

            auto videoButton = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Graphics", 130, 0, 1.0, true, "goldFont.fnt", "GJ_button_01.png", 0.0),
                this,
                menu_selector(AltOptionsLayer::onAltVideo)
            );
            videoButton->setZOrder(0);
            videoButton->setID("graphics-button");
            menu->addChild(videoButton);

            if (auto accountButton = menu->getChildByID("account-button")) { accountButton->setZOrder(0); accountButton->setOrderOfArrival(0); }
            if (auto howToPlayButton = menu->getChildByID("how-to-play-button")) { howToPlayButton->setZOrder(0); howToPlayButton->setOrderOfArrival(1); }
            if (auto optionsButton = menu->getChildByID("options-button")) { optionsButton->setZOrder(0); optionsButton->setOrderOfArrival(2); }
            videoButton->setOrderOfArrival(3);
            if (auto rateButton = menu->getChildByID("rate-button")) { rateButton->setZOrder(0); rateButton->setOrderOfArrival(4); }
            if (auto parentalButton = menu->getChildByID("parental-button")) { parentalButton->setZOrder(0); parentalButton->setOrderOfArrival(5); }
            if (auto helpButton = menu->getChildByID("help-button")) { helpButton->setZOrder(0); helpButton->setOrderOfArrival(6); }

            menu->sortAllChildren();
            menu->updateLayout();
        }
    }

    void onAltVideo(CCObject* sender) {
        VideoOptionsLayer::create()->show();
    }
};
