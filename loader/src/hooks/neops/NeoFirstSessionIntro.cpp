#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/binding/DialogLayer.hpp>
#include <Geode/binding/DialogObject.hpp>

using namespace geode::prelude;

class $modify(NeoFirstSessionIntro, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        // Comprobar si ya se mostró la presentación.
        if (Mod::get()->getSavedValue<bool>(
            "neo-first-session-intro", false
        )) {
            return true;
        }

        // Crear los diálogos del NPC.
        auto dialogLines = CCArray::create();

        dialogLines->addObject(DialogObject::create(
            "The Neo PS Bot",
            "Welcome to <cy>Neo PS</c>!\n"
            "I'm your guide. Let me introduce you "
            "to this Experimental GDPS",
            37,
            1.0f,
            false,
            ccWHITE
        ));

        dialogLines->addObject(DialogObject::create(
            "The Neo PS Bot",
            "I am Omar's assistant"
            "He made changes to the game for you, so you can have a better experience.",
            37,
            1.0f,
            false,
            ccWHITE
        ));
  dialogLines->addObject(DialogObject::create(
            "The Neo PS Bot",
            "He hopes you enjoy Neo PS"
            "and enjoy your adventure! :easy:",
            37,
            1.0f,
            false,
            ccWHITE
        ));

        // Crear la presentación.
        auto dialog = DialogLayer::createWithObjects(
            dialogLines,
            5
        );

        if (dialog) {
            // Guardar que ya se mostró.
            Mod::get()->setSavedValue<bool>(
                "neo-first-session-intro", true
            );

            dialog->updateChatPlacement(
                DialogChatPlacement::Center
            );

            dialog->animateInRandomSide();
            dialog->addToMainScene();
        }

        return true;
    }
};
