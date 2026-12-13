#include "NeoWorldLayer.hpp"
#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/LevelInfoLayer.hpp>
#include "NeoWorldLevels.hpp"
NeoWorldLayer* NeoWorldLayer::create() {
    auto ret = new NeoWorldLayer();

    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool NeoWorldLayer::init() {
    if (!CCLayerColor::initWithColor(
        ccc4(0, 0, 0, 190)
    )) {
        return false;
    }

    auto winSize = CCDirector::sharedDirector()->getWinSize();

    // Panel principal.
    float panelWidth = winSize.width * 0.82f;
    float panelHeight = winSize.height * 0.76f;

    auto panel = CCLayerColor::create(
        ccc4(35, 85, 145, 255),
        panelWidth,
        panelHeight
    );

    if (!panel) return false;

    panel->setPosition(ccp(
        (winSize.width - panelWidth) / 2,
        (winSize.height - panelHeight) / 2
    ));

    this->addChild(panel, 1);

    // Título.
    auto title = CCLabelBMFont::create(
        "NEO WORLD",
        "goldFont.fnt"
    );

    title->setPosition(ccp(
        panelWidth / 2,
        panelHeight - 35
    ));

    title->setScale(0.8f);
    panel->addChild(title);

    // Mensaje provisional.
    auto description = CCLabelBMFont::create(
        "WORLD LEVEL SELECT",
        "bigFont.fnt"
    );

    description->setPosition(ccp(
        panelWidth / 2,
        panelHeight / 2 + 15
    ));

    description->setScale(0.65f);
    panel->addChild(description);

auto levelMenu = CCMenu::create();
levelMenu->setPosition(ccp(
    panelWidth / 2,
    panelHeight / 2
));

panel->addChild(levelMenu, 5);

int index = 0;

for (auto const& info : NeoWorldLevels::levels) {
    auto sprite = CCSprite::create("GJ_button_01.png");

    if (!sprite)
        continue;

    auto label = CCLabelBMFont::create(
        info.name,
        "bigFont.fnt"
    );

    label->setPosition(sprite->getContentSize() / 2);
    label->setScale(0.45f);
    sprite->addChild(label);

    auto button = CCMenuItemSpriteExtra::create(
        sprite,
        this,
        menu_selector(NeoWorldLayer::onSelectLevel)
    );

    button->setTag(info.id);

    button->setPosition(ccp(
        ((index % 3) - 1) * 145.f,
        45.f - (index / 3) * 85.f
    ));

    levelMenu->addChild(button);
    ++index;
}
    
    auto comingSoon = CCLabelBMFont::create(
        "World levels will be added here.",
        "goldFont.fnt"
    );

    comingSoon->setPosition(ccp(
        panelWidth / 2,
        panelHeight / 2 - 25
    ));

    comingSoon->setScale(0.45f);
    panel->addChild(comingSoon);

    // Botón de cerrar.
    auto closeSprite = CCSprite::create("GJ_button_01.png");

    if (closeSprite) {
        auto closeLabel = CCLabelBMFont::create(
            "X",
            "goldFont.fnt"
        );

        closeLabel->setPosition(
            closeSprite->getContentSize() / 2
        );

        closeSprite->addChild(closeLabel);

        auto closeButton = CCMenuItemSpriteExtra::create(
            closeSprite,
            this,
            menu_selector(NeoWorldLayer::onClose)
        );

        auto menu = CCMenu::create();
        menu->addChild(closeButton);
        menu->setPosition(CCPointZero);

        closeButton->setPosition(ccp(
            panelWidth - 25,
            panelHeight - 25
        ));

        panel->addChild(menu, 10);
    }

    this->setTouchEnabled(true);

    return true;
}

void NeoWorldLayer::onSelectLevel(CCObject* sender) {
    int id = sender->getTag();

    auto level = GameLevelManager::get()->getMainLevel(
        id, true
    );

    if (!level) {
        log::warn("Neo World: Could not load level {}", id);
        return;
    }

    auto infoLayer = LevelInfoLayer::create(level, false);

    if (infoLayer) {
        CCDirector::sharedDirector()
            ->getRunningScene()
            ->addChild(infoLayer, 100);
    }
}

void NeoWorldLayer::onClose(CCObject* sender) {
    this->removeFromParentAndCleanup(true);
}

bool NeoWorldLayer::ccTouchBegan(
    CCTouch* touch,
    CCEvent* event
) {
    // Bloquear los toques que lleguen al menú de abajo.
    return true;
}

void NeoWorldLayer::registerWithTouchDispatcher() {
    CCDirector::sharedDirector()
        ->getTouchDispatcher()
        ->addTargetedDelegate(this, 0, true);
}
