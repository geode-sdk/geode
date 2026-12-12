#include <Geode/Geode.hpp>
#include <Geode/modify/EditLevelLayer.hpp>

#include <Geode/ui/MDPopup.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>

#include <fstream>
#include <string>
#include <functional>
#include <algorithm>
#include <cctype>

using namespace geode::prelude;

namespace NeoUploadRules {

    static constexpr const char* RULES_URL =
        "https://neops.x10.mx/api/loader/sdk/upload-rules.md";

    static auto getCachePath() {
        return dirs::getGeodeDir() / "neo-upload-rules.md";
    }

    static std::string readCache() {
        std::ifstream file(getCachePath().string(),
                           std::ios::binary);

        if (!file)
            return {};

        return std::string(
            std::istreambuf_iterator<char>(file),
            std::istreambuf_iterator<char>()
        );
    }

    static void saveCache(const std::string& content) {
        std::ofstream file(
            getCachePath().string(),
            std::ios::binary | std::ios::trunc
        );

        if (file)
            file.write(content.data(), content.size());
    }

    static void showRules(const std::string& markdown) {

        if (markdown.empty()) {
            FLAlertLayer::create(
                "Upload Rules",
                "No upload rules are available.",
                "OK"
            )->show();

            return;
        }

        auto popup = MDPopup::create(
            "Upload Rules",
            markdown,
            "Close"
        );

        if (popup)
            popup->show();
    }

    static void open(CCObject*) {

        auto cached = readCache();

        // Mostrar contenido local inmediatamente
        if (!cached.empty())
            showRules(cached);

        // Obtener Markdown remoto
        async::spawn(
            web::WebRequest().get(RULES_URL),

            [cached](web::WebResponse response) {

                if (!response.ok()) {

                    if (cached.empty()) {
                        FLAlertLayer::create(
                            "Upload Rules",
                            "Unable to obtain Upload Rules.\n"
                            "Check your internet connection.",
                            "OK"
                        )->show();
                    }

                    return;
                }

                auto result = response.string();

                if (!result)
                    return;

                auto markdown = result.unwrap();

                if (markdown.empty())
                    return;

                // Actualizar caché temporal
                saveCache(markdown);

                // Mostrar si no existía una copia anterior
                if (cached.empty())
                    showRules(markdown);

                log::info("Upload Rules downloaded successfully");
            }
        );
    }

    // Buscar etiquetas de versión e ID
    struct LabelPositions {
        CCLabelBMFont* version = nullptr;
        CCLabelBMFont* id = nullptr;
    };

    static std::string lower(std::string value) {
        std::transform(
            value.begin(),
            value.end(),
            value.begin(),
            [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            }
        );

        return value;
    }

static void findLabels(CCNode* root, LabelPositions& labels) {
    if (!root)
        return;
    // Geode 5/6: iterador moderno de Cocos
    for (CCNode* child : root->getChildrenExt()) {

        if (!child)
            continue;

        auto label = typeinfo_cast<CCLabelBMFont*>(child);
        if (label && label->getString()) {
            auto text = lower(label->getString());
            if (!labels.version &&
                text.find("version") != std::string::npos) {
                labels.version = label;
            }

            if (!labels.id &&
                (text.find("id:") != std::string::npos ||
                 text == "id")) {
                labels.id = label;
            }
        }

        // Buscar también dentro de los nodos hijos
        findLabels(child, labels);
    }
}

    static CCPoint getLabelPosition(
        CCNode* root,
        CCLabelBMFont* label
    ) {
        auto world = label->getParent()->convertToWorldSpace(
            label->getPosition()
        );

        return root->convertToNodeSpace(world);
    }

}

class $modify(NeoEditLevelLayer, EditLevelLayer) {

    void setupLevelInfo() {

        EditLevelLayer::setupLevelInfo();

        // Evitar duplicados
        if (this->getChildByID("neo-upload-rules-menu"))
            return;

        NeoUploadRules::LabelPositions labels;

        NeoUploadRules::findLabels(this, labels);

        if (!labels.version || !labels.id) {
            log::warn(
                "Upload Rules: Version/ID labels not found"
            );
            return;
        }

        // Sprite original de Geometry Dash
        auto sprite = CCSprite::createWithSpriteFrameName(
            "GJ_infoIcon_001.png"
        );

        if (!sprite)
            return;

        sprite->setScale(0.65f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(
                NeoEditLevelLayer::onUploadRules
            )
        );

        if (!button)
            return;

        button->setID("neo-upload-rules-button");

auto buttonMenu = this->m_buttonMenu;
if (!buttonMenu)
    return;

// No crear otro CCMenu.
// Utilizar el menú original del juego.

// Convertir las posiciones de las etiquetas
// al sistema de coordenadas del menú original.

auto versionPos = NeoUploadRules::getLabelPosition(
    this,
    labels.version
);
auto idPos = NeoUploadRules::getLabelPosition(
    this,
    labels.id
);
CCPoint middle(
    (versionPos.x + idPos.x) / 2.f,
    (versionPos.y + idPos.y) / 2.f
);
// Convertir a coordenadas locales del menú
auto localPosition = buttonMenu->convertToNodeSpace(
    this->convertToWorldSpace(middle)
);

// Añadir solamente el botón
button->setPosition(localPosition);
buttonMenu->addChild(button, 100);
    }

    void onUploadRules(CCObject*) {
        NeoUploadRules::open(nullptr);
    }
};
