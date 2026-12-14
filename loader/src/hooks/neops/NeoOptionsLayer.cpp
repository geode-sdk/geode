#include <Geode/Geode.hpp>
#include <Geode/modify/OptionsLayer.hpp>

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/FLAlertLayer.hpp>

#include <Geode/utils/web.hpp>

using namespace geode::prelude;

class $modify(NeoOptionsLayer, OptionsLayer) {

    // Se ejecuta después de construir las opciones originales.
    void customSetup() {
        OptionsLayer::customSetup();

        auto winSize = CCDirector::get()->getWinSize();

        // Menú independiente para la flecha.
        auto arrowMenu = CCMenu::create();
        arrowMenu->setPosition(CCPointZero);
        arrowMenu->setID("neo-options-arrow-menu"_spr);

        auto arrowSprite =
            CCSprite::createWithSpriteFrameName(
                "GJ_arrow_01_001.png"
            );

        if (!arrowSprite)
            return;

        // Girar la flecha hacia la derecha.
        arrowSprite->setFlipX(true);
        arrowSprite->setScale(0.75f);

        auto arrowButton = CCMenuItemSpriteExtra::create(
            arrowSprite,
            this,
            menu_selector(NeoOptionsLayer::onNeoOptions)
        );

        arrowButton->setPosition(
            ccp(winSize.width - 25.f, winSize.height / 2.f)
        );

        arrowMenu->addChild(arrowButton);
        this->addChild(arrowMenu, 100);
    }

    // Flecha: abrir o cerrar la página Neo PS.
    void onNeoOptions(CCObject*) {

        // Si la página ya existe, volver a las opciones.
        if (auto page = this->getChildByID("neo-options-page"_spr)) {
            this->removeChild(page, true);
            return;
        }

        auto winSize = CCDirector::get()->getWinSize();

        // Fondo de la página.
        auto page = CCLayerColor::create(
            ccc4(20, 30, 55, 245)
        );

        if (!page)
            return;

        page->setContentSize(ccp(290.f, 190.f));
        page->setIgnoreAnchorPointForPosition(false);
        page->setAnchorPoint(ccp(0.5f, 0.5f));
        page->setPosition(
            ccp(winSize.width / 2.f, winSize.height / 2.f)
        );

        page->setID("neo-options-page"_spr);

        // Título.
        auto title = CCLabelBMFont::create(
            "Extras",
            "bigFont.fnt"
        );

        title->setScale(0.8f);
        title->setPosition(ccp(145.f, 160.f));
        page->addChild(title);

        // Descripción.
        auto description = CCLabelBMFont::create(
            "Additional Options",
            "goldFont.fnt"
        );

        description->setScale(0.55f);
        description->setPosition(ccp(145.f, 135.f));
        page->addChild(description);

        // Menú de botones.
        auto menu = CCMenu::create();
        menu->setPosition(CCPointZero);

        // Links.
        auto linksSprite = ButtonSprite::create("Links");

        auto linksButton = CCMenuItemSpriteExtra::create(
            linksSprite,
            this,
            menu_selector(NeoOptionsLayer::onNeoLinks)
        );

        linksButton->setPosition(ccp(145.f, 95.f));
        menu->addChild(linksButton);

        // Acerca de.
        auto aboutSprite = ButtonSprite::create("About");

        auto aboutButton = CCMenuItemSpriteExtra::create(
            aboutSprite,
            this,
            menu_selector(NeoOptionsLayer::onNeoAbout)
        );

        aboutButton->setPosition(ccp(145.f, 45.f));
        menu->addChild(aboutButton);

        page->addChild(menu);

        // Añadir la página encima de OptionsLayer.
        this->addChild(page, 101);
    }

    // Botón Links.
    void onNeoLinks(CCObject*) {

        FLAlertLayer::create(
            "Neo PS - Links",
            "Official Website:\n"
            "<cy>https://neops.x10.mx/</c>\n\n"
            "Neo PS Project",
            "Close"
        )->show();

    }

    // Botón About.
    void onNeoAbout(CCObject*) {

        FLAlertLayer::create(
            "About Neo PS",
            "<cy>Neo PS</c>\n\n"
            "A Geometry Dash private server project.\n\n"
            "Custom features, levels and modifications "
            "powered by Geode.\n\n"
            "Everyone is And Part of the Team",
            "Close"
        )->show();

    }
};
