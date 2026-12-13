#include <Geode/Geode.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>

#include "NeoWorldLayer.hpp"

using namespace geode::prelude;

class $modify(NeoWorldButton, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) {
            return false;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // Botón WORLD.
        auto sprite = CCSprite::create("GJ_button_01.png");

        if (!sprite) {
            log::warn("Neo World: Could not create button sprite");
            return true;
        }

        auto label = CCLabelBMFont::create(
            "WORLD",
            "goldFont.fnt"
        );

        label->setPosition(
            sprite->getContentSize() / 2
        );

        label->setScale(0.45f);
        sprite->addChild(label);

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(NeoWorldButton::onOpenWorld)
        );

        button->setScale(0.75f);

        auto menu = CCMenu::create();
        menu->addChild(button);
        menu->setPosition(CCPointZero);

        button->setPosition(ccp(
            winSize.width - 42,
            winSize.height - 38
        ));

        this->addChild(menu, 1000);

        return true;
    }

    void onOpenWorld(CCObject* sender) {
        auto scene = CCDirector::sharedDirector()->getRunningScene();

        if (!scene) return;

        auto worldLayer = NeoWorldLayer::create();

        if (worldLayer) {
            scene->addChild(worldLayer, 10000);
        }
    }
};
