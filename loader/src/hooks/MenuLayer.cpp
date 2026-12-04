#include "../ui/mods/ModsLayer.hpp"
#include <Geode/loader/GameEvent.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/IDManager.hpp>
#include <Geode/utils/NodeIDs.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/PopupManager.hpp>
#include <Geode/ui/MDPopup.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/utils/web.hpp>
#include <loader/ModImpl.hpp>
#include <loader/LoaderImpl.hpp>
#include <loader/updater.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/utils/ColorProvider.hpp>

using namespace geode::prelude;

#pragma warning(disable : 4217)

std::string geode::modifier::ModifyError::toString() const {
    switch (m_value) {
        case Unknown:
            return "Unknown error";
        case HookNotFound:
            return "Hook not found";
        case ModNotFound:
            return "Mod not found";
    }
}

static size_t FOUND_MOD_UPDATES = 0;
static size_t FOUND_MOD_DEPRECATIONS = 0;
static size_t FOUND_MOD_ERRORS = 0;

class CustomMenuLayer;

struct CustomMenuLayer : Modify<CustomMenuLayer, MenuLayer> {
    static void onModify(auto& self) {
        if (!self.setHookPriority("MenuLayer::init", geode::node_ids::GEODE_ID_PRIORITY)) {
            log::warn("Failed to set MenuLayer::init hook priority, node IDs may not work properly");
        }
        GEODE_FORWARD_COMPAT_DISABLE_HOOKS_INNER("MenuLayer stuff disabled")
    }

    struct Fields {
        bool m_menuDisabled = false;
        Ref<CCNode> m_geodeButton = nullptr;
        async::TaskHolder<Result<InstalledModsUpdateCheck, server::ServerError>> m_updateCheckTask;
    };

    bool init() {
        if (!MenuLayer::init()) return false;

        // make sure to add the string IDs for nodes (Geode has no manual
        // hook order support yet so gotta do this to ensure)
        NodeIDs::provideFor(this);

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        m_fields->m_menuDisabled = Loader::get()->getLaunchFlag("disable-custom-menu");

        // add geode button
        if (!m_fields->m_menuDisabled) {
            auto listener = NodeProvidingEvent("geode-button-sprite"_spr).listen([this](cocos2d::CCNode*& nodeOut, std::string_view theme) -> void {
                if (nodeOut) return; // someone overrode it already
                CCSprite* geodeButton;
                if (theme == "sapphire") {
                    geodeButton = CircleButtonSprite::createWithSpriteFrameName(
                        "sapphire-logo-outline-gold.png"_spr,
                        .95f,
                        CircleBaseColor::Green,
                        CircleBaseSize::MediumAlt
                    );
                }
                else {
                    geodeButton = CircleButtonSprite::createWithSpriteFrameName(
                        "geode-logo-outline-gold.png"_spr,
                        .95f,
                        CircleBaseColor::Green,
                        CircleBaseSize::MediumAlt
                    );
                }

                if (!geodeButton || geodeButton->isUsingFallback()) {
                    nodeOut = nullptr;
                }
                else {
                    nodeOut = geodeButton;
                }
            }, Priority::Last);

            cocos2d::CCNode* geodeBtn = nullptr;
            NodeProvidingEvent("geode-button-sprite"_spr).send(geodeBtn);

            auto geodeBtnSelector = &CustomMenuLayer::onGeode;
            if (geodeBtn) {
                m_fields->m_geodeButton = static_cast<CCSprite*>(geodeBtn);
            }
            else {
                log::warn("No node provided for geode-button-sprite, using fallback instead");
                m_fields->m_geodeButton = ButtonSprite::create("!!");
                geodeBtnSelector = &CustomMenuLayer::onMissingTextures;
            }

            auto bottomMenu = static_cast<CCMenu*>(this->getChildByID("bottom-menu"));

            auto btn = CCMenuItemSpriteExtra::create(
                m_fields->m_geodeButton, this,
                static_cast<SEL_MenuHandler>(geodeBtnSelector)
            );
            btn->setID("geode-button"_spr);
            bottomMenu->addChild(btn);
            bottomMenu->setContentSize({ winSize.width / 2, bottomMenu->getScaledContentSize().height });

            bottomMenu->updateLayout();

            this->fixSocialMenu();

            //this code doesnt run have fun figuring out why idc enough
            if (auto node = this->getChildByID("settings-gamepad-icon")) {
                node->setPositionX(
                    bottomMenu->getChildByID("settings-button")->getPositionX() + winSize.width / 2
                );
            }
        }

        // show "download mods here" tip if the geode menu hasnt ever been opened and there arent mods already installed
        if (!Mod::get()->getSavedValue<bool>("has-used-geode-before") && Loader::get()->getAllMods().size() == 1) {
			if (auto bottomMenu = this->getChildByID("bottom-menu")) {
				auto geodeBtn = bottomMenu->getChildByID("geode-button"_spr);

				if (auto downloadModsHereSpr = CCSprite::createWithSpriteFrameName("download-mods-here.png"_spr)) {
					downloadModsHereSpr->setID("download-mods-here"_spr);
					downloadModsHereSpr->setPosition(this->convertToNodeSpace(geodeBtn->convertToWorldSpace(CCPointZero) + CCPoint(75.f, 55.f)));
					downloadModsHereSpr->setScale(0.8f);
					this->addChild(downloadModsHereSpr);
				}
			}
		}

        // show if some mods failed to load
        static bool checkedLoadProblems = false;
        if (!checkedLoadProblems) {
            checkedLoadProblems = true;
            if ((FOUND_MOD_ERRORS = Loader::get()->getLoadProblems().size())) {
                Notification::create("There were errors - see Geode page!", NotificationIcon::Error)->show();
            }
        }

        // show in safe mode
        auto isSafeMode = LoaderImpl::get()->isSafeMode();
        if (isSafeMode) {
            auto popup = PopupManager::get().quickPopup(
                "Safe Mode",
                "Geode is running in <cy>Safe Mode</c>.\n"
                "Mods are <cr>not loaded</c> in this mode.\n"
                "\n"
                "You can use this to <co>disable</c> or <co>update</c> mods "
                "causing issues but all mod features\n"
                "<cy>are not available</c>.",
                "OK",
                nullptr,
                [](auto, bool btn2) {},
                350.f
            );

            popup->m_noElasticity = true;
            popup.showQueue();
        }

        // show if the user tried to be naughty and load arbitrary DLLs
        static bool shownTriedToLoadDlls = false;
        if (!isSafeMode && !shownTriedToLoadDlls) {
            shownTriedToLoadDlls = true;
            if (LoaderImpl::get()->userTriedToLoadDLLs()) {
                auto popup = PopupManager::get().quickPopup(
                    "Hold up!",
                    "It appears that you have tried to <cr>load DLLs</c> with Geode. "
                    "Please note that <cy>Geode is incompatible with ALL DLLs</c>, "
                    "as they can cause Geode mods to <cr>error</c>, or even "
                    "<cr>crash</c>.\n\n"
                    "Remove the DLLs / other mod loaders you have, or <cr>proceed at "
                    "your own risk.</c>",
                    "OK"
                );

                popup->m_noElasticity = true;
                popup.showQueue();
            }
        }

        // show auto update message
        static bool shownUpdateInfo = false;
        if (updater::isNewUpdateDownloaded() && !shownUpdateInfo) {
            shownUpdateInfo = true;

            auto popup = PopupManager::get().quickPopup(
                "Update downloaded",
                "A new <cy>update</c> for Geode has been installed! "
                "Please <cy>restart the game</c> to apply.",
                "OK"
            );

            popup->m_noElasticity = true;
            popup.showQueue();
        }

        // show crash info
        static bool shownLastCrash = false;
        if (
            crashlog::didLastLaunchCrash() &&
            !shownLastCrash &&
            !Mod::get()->getSettingValue<bool>("disable-last-crashed-popup")
        ) {
            shownLastCrash = true;

            auto popup = PopupManager::get().quickPopup(
                "Crashed",
                "It appears that the last session crashed. Would you like to "
                "open the <cy>crashlog folder</c>?",
                "No",
                "Yes",
                [](auto, bool btn2) {
                    if (btn2) {
                        file::openFolder(dirs::getCrashlogsDir());
                    }
                }
            );

            popup->m_noElasticity = true;
            popup.showQueue();
        }

        // show unsupported warning
        // this is dedicated to everyone forcing this to run on GD versions 
        // that don't have Geode support at all (e.g. 2.2090)
        static bool shownUnsupportedWarning = false;
        if (
            !shownUnsupportedWarning &&
            Loader::get()->getGameVersion() != GEODE_STR(GEODE_GD_VERSION)
        ) {
            shownUnsupportedWarning = true;

            auto popup = PopupManager::get().quickPopup(
                "Update GD",
                fmt::format("Geode needs Geometry Dash <cg>{}</c>,\n"
                "but you have GD <cr>{}</c>.\n\nPlease update <cy>Geometry Dash</c>\n"
                "to avoid crashes.", GEODE_STR(GEODE_GD_VERSION), LoaderImpl::get()->getGameVersion()),
                "OK",
                nullptr,
                [](auto, bool btn2) {},
                330.f
            );

            popup->m_noElasticity = true;
            popup.showQueue();
        }

        // Check for mod updates
        static bool checkedModUpdates = false;
        if (!checkedModUpdates) {
            // only run it once
            checkedModUpdates = true;

            m_fields->m_updateCheckTask.spawn(ModsLayer::checkInstalledModsForUpdates(), [this](auto result) {
                if (result.isOk()) {
                    auto& updatesFound = result.unwrap();
                    if (updatesFound.modsWithUpdates.size() || updatesFound.modsWithDeprecations.size()) {
                        if (updatesFound.modsWithUpdates.size()) {
                            log::info(
                                "Found updates for mods: {}!",
                                ranges::map<std::vector<std::string>>(
                                    updatesFound.modsWithUpdates,
                                    +[](Mod* mod) { return mod->getID(); }
                                )
                            );
                            FOUND_MOD_UPDATES = updatesFound.modsWithUpdates.size();
                        }
                        if (updatesFound.modsWithDeprecations.size()) {
                            log::info(
                                "Found deprecations for mods: {}!",
                                ranges::map<std::vector<std::string>>(
                                    updatesFound.modsWithDeprecations,
                                    +[](Mod* mod) { return mod->getID(); }
                                )
                            );
                            FOUND_MOD_DEPRECATIONS = updatesFound.modsWithDeprecations.size();
                        }
                        this->updateGeodeButtonMarkers();
                    }
                    else {
                        log::info("All mods up to date!");
                    }
                }
                else {
                    auto error = result.unwrapErr();
                    log::error("Unable to check for mod updates ({}): {}", error.code, error.details);
                }
            });
        }

        // Update markers on Geode button (errors, updates, etc.)
        this->updateGeodeButtonMarkers();

        // Delay the event by a frame so that MenuLayer is already in the scene
        // and popups show up fine
        static bool gameEventPosted = false;
        if (!gameEventPosted) {
            gameEventPosted = true;
            Loader::get()->queueInMainThread([] {
                GameEvent(GameEventType::Loaded).send();
            });
        }

        return true;
    }

    void addMarkerToGeodeButton(ZStringView spr, ZStringView id, size_t count) {
        m_fields->m_geodeButton->removeChildByID(id);
        if (auto icon = CCSprite::createWithSpriteFrameName(spr.c_str())) {
            icon->setPosition(m_fields->m_geodeButton->getContentSize() - ccp(10, 10));
            icon->setID(id);
            icon->setZOrder(99);
            icon->setScale(.65f);

            if (count > 0) {
                auto countLabel = Label::create(std::to_string(count), "bigFont.fnt");
                countLabel->setScale(.5f);
                icon->addChildAtPosition(countLabel, Anchor::Center);
            }

            m_fields->m_geodeButton->addChild(icon);
        }
    }
    void updateGeodeButtonMarkers() {
        auto geodeButton = m_fields->m_geodeButton;
        if (!geodeButton) {
            return;
        }

        // clear all old markers first
        geodeButton->removeChildByID("multiple-notifications");
        geodeButton->removeChildByID("updates-deprecated");
        geodeButton->removeChildByID("updates-available");
        geodeButton->removeChildByID("errors-found");

        if (((FOUND_MOD_UPDATES > 0) + (FOUND_MOD_DEPRECATIONS > 0) + (FOUND_MOD_ERRORS > 0)) > 1) {
            this->addMarkerToGeodeButton(
                "updates-multiple.png"_spr,
                "multiple-notifications",
                FOUND_MOD_UPDATES + FOUND_MOD_DEPRECATIONS + FOUND_MOD_ERRORS
            );
        }
        else if (FOUND_MOD_DEPRECATIONS) {
            this->addMarkerToGeodeButton("updates-deprecated.png"_spr, "updates-deprecated", FOUND_MOD_DEPRECATIONS);
        }
        else if (FOUND_MOD_UPDATES) {
            this->addMarkerToGeodeButton("updates-available.png"_spr, "updates-available", FOUND_MOD_UPDATES);
        }
        else if (FOUND_MOD_ERRORS) {
            // Don't show a silly number on top of the error exclamation
            this->addMarkerToGeodeButton("exMark_001.png", "errors-found", 0);
        }
    }

    void fixSocialMenu() {
        // I did NOT have fun doing this
        auto socialMenu = static_cast<CCMenu*>(this->getChildByID("social-media-menu"));
        socialMenu->ignoreAnchorPointForPosition(false);
        socialMenu->setAnchorPoint({0.0f, 0.0f});
        socialMenu->setPosition({10.f, 13.75f});

        auto robtopButton = static_cast<CCMenuItemSpriteExtra*>(socialMenu->getChildByID("robtop-logo-button"));
        robtopButton->setPosition(robtopButton->getScaledContentSize() / 2);

        float horizontalGap = 3.6f;
        float verticalGap = 6.25f;
        auto facebookButton = static_cast<CCMenuItemSpriteExtra*>(socialMenu->getChildByID("facebook-button"));
        facebookButton->setPosition({
            (facebookButton->getScaledContentSize().width / 2) - 0.6f,
            robtopButton->getScaledContentSize().height + verticalGap + facebookButton->getScaledContentSize().height / 2
        });

        auto twitterButton = static_cast<CCMenuItemSpriteExtra*>(socialMenu->getChildByID("twitter-button"));
        twitterButton->setPosition({
            facebookButton->getPositionX() + facebookButton->getScaledContentSize().width / 2 + horizontalGap + twitterButton->getScaledContentSize().width / 2,
            robtopButton->getScaledContentSize().height + verticalGap + facebookButton->getScaledContentSize().height / 2
        });

        auto youtubeButton = static_cast<CCMenuItemSpriteExtra*>(socialMenu->getChildByID("youtube-button"));
        youtubeButton->setPosition({
            twitterButton->getPositionX() + twitterButton->getScaledContentSize().width / 2 + horizontalGap + youtubeButton->getScaledContentSize().width / 2,
            robtopButton->getScaledContentSize().height + verticalGap + facebookButton->getScaledContentSize().height / 2
        });

        auto twitchButton = static_cast<CCMenuItemSpriteExtra*>(socialMenu->getChildByID("twitch-button"));
        twitchButton->setPosition({
            youtubeButton->getPositionX() + youtubeButton->getScaledContentSize().width / 2 + horizontalGap + twitchButton->getScaledContentSize().width / 2,
            robtopButton->getScaledContentSize().height + verticalGap + facebookButton->getScaledContentSize().height / 2
        });

        auto discordButton = static_cast<CCMenuItemSpriteExtra*>(socialMenu->getChildByID("discord-button"));
        discordButton->setPosition({
            twitchButton->getPositionX(),
            discordButton->getScaledContentSize().height / 2
        });

        socialMenu->setContentSize({
            discordButton->getPositionX() + discordButton->getScaledContentSize().width / 2,
            facebookButton->getPositionY() + facebookButton->getScaledContentSize().height / 2
        });

        auto bottomMenu = static_cast<CCMenu*>(this->getChildByID("bottom-menu"));
        float spacing = 5.0f;
        float buttonMenuLeftMargin = bottomMenu->getPositionX() - bottomMenu->getScaledContentSize().width * bottomMenu->getAnchorPoint().x;
        float overlap = (socialMenu->getPositionX() + socialMenu->getScaledContentSize().width) - buttonMenuLeftMargin + spacing;
        if (overlap > 0) {
            float neededContentSize = buttonMenuLeftMargin - spacing - socialMenu->getPositionX();
            float neededSize = neededContentSize * socialMenu->getScale() / socialMenu->getScaledContentSize().width;
            socialMenu->setScale(neededSize);
        }
    }

    void onMissingTextures(CCObject*) {

    #ifdef GEODE_IS_DESKTOP

        (void) utils::file::createDirectoryAll(dirs::getGeodeDir() / "update" / "resources" / "geode.loader");

        createQuickPopup(
            "Missing Textures",
            "You appear to be missing textures, and the automatic texture fixer "
            "hasn't fixed the issue.\n"
            "Download <cy>resources.zip</c> from the latest release on GitHub, "
            "and <cy>unzip its contents</c> into <cb>geode/update/resources/geode.loader</c>.\n"
            "Afterwards, <cg>restart the game</c>.\n"
            "You may also continue without installing resources, but be aware that "
            "the Geode menu won't render properly.",
            "Continue Anyway", "Open Github",
            [this](auto, bool btn2) {
                if (btn2) {
                    web::openLinkInBrowser("https://github.com/geode-sdk/geode/releases/latest");
                    file::openFolder(dirs::getGeodeDir() / "update" / "resources");
                    FLAlertLayer::create(
                        "Info",
                        "Opened GitHub in your browser and the destination in "
                        "your file browser.\n"
                        "Download <cy>resources.zip</c>, "
                        "and <cy>unzip its contents</c> into the destination "
                        "folder.\n"
                        "<cb>Don't add any new folders to the destination!</c>",
                        "OK"
                    )->show();
                } else {
                    this->onGeode(nullptr);
                }
            },
            true,
            false
        );

    #else

        // dunno if we can auto-create target directory on mobile, nor if the
        // user has access to moving stuff there

        createQuickPopup(
            "Missing Textures",
            "You appear to be missing textures, and the automatic texture fixer "
            "hasn't fixed the issue.\n"
            "**<cy>Report this bug to the Geode developers</c>**. It is very likely "
            "that your game <cr>will crash</c> until the issue is resolved.",
            "OK",
            nullptr,
            [this](auto, bool btn2) {
                this->onGeode(nullptr);
            }
        );

    #endif
    }

    void onGeode(CCObject*) {
        ModsLayer::scene();
    }
};
