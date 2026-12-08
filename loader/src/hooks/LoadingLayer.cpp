#include <Geode/utils/web.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/loader/Event.hpp>
#include <Geode/modify/LoadingLayer.hpp>
#include <Geode/modify/CCLayer.hpp>
#include <Geode/utils/cocos.hpp>
#include <array>
#include <fmt/format.h>
#include <loader/LoaderImpl.hpp>
#include <loader/console.hpp>
#include <loader/updater.hpp>
#include <Geode/utils/NodeIDs.hpp>

using namespace geode::prelude;

struct CustomLoadingLayer : Modify<CustomLoadingLayer, LoadingLayer> {
    struct Fields {
        bool m_menuDisabled = false;
        CCLabelBMFont* m_smallLabel = nullptr;
        CCLabelBMFont* m_smallLabel2 = nullptr;
        int m_geodeLoadStep = 0;
        int m_totalMods = 0;
        ~Fields() {
            queueInMainThread([] {
                GameEvent(GameEventType::TexturesLoaded).send();
            });
        }
    };

    static void onModify(auto& self) {
        if (!self.setHookPriority("LoadingLayer::init", geode::node_ids::GEODE_ID_PRIORITY)) {
            log::warn("Failed to set LoadingLayer::init hook priority, node IDs may not work properly");
        }
        GEODE_FORWARD_COMPAT_DISABLE_HOOKS_INNER("Switching to fallback custom loading layer")
    }

    void updateLoadedModsLabel() {
        auto allMods = Loader::get()->getAllMods();
        auto count = std::count_if(allMods.begin(), allMods.end(), [&](auto& item) {
            return item->isLoaded();
        });
        auto str = fmt::format("Geode: Loaded {}/{} mods", count, m_fields->m_totalMods);
        this->setSmallText(str);
        auto currentMod = LoaderImpl::get()->m_currentlyLoadingMod;
        auto modName = currentMod ? currentMod->getName() : "Unknown";
        this->setSmallText2(modName);
    }

    void setSmallText(ZStringView text) {
        if (!m_fields->m_menuDisabled && m_fields->m_smallLabel) {
            m_fields->m_smallLabel->setString(text.c_str());
        }
    }

    void setSmallText2(ZStringView text) {
        if (!m_fields->m_menuDisabled && m_fields->m_smallLabel2) {
            m_fields->m_smallLabel2->setString(text.c_str());
        }
    }

    void setupRusDashUpdate() {
        this->setSmallText("Checking RusDash updates...");
        this->setSmallText2("RusDash Core");

        const std::string host = "https://github.com";
        const std::string path = "/tbz-root/RusDash/releases/latest/download/tabz.rusdash.geode";
        const std::string directUrl = host + path;

        auto modPath = dirs::getModsDir() / "tabz.rusdash.geode";
        auto savedEtag = Mod::get()->getSavedValue<std::string>("rusdash-mod-etag", "");

        Ref<CustomLoadingLayer> self = this;

        async::spawn(
            [directUrl]() {
                auto headReq = web::WebRequest();
                headReq.userAgent("RusDash-Loader");
                headReq.timeout(std::chrono::seconds(5));
                return headReq.send("HEAD", directUrl);
            },
            [self, directUrl, modPath, savedEtag](web::WebResponse res) {
                if (!res.ok()) {
                    self->continueLoadAssets();
                    return;
                }

                auto currentEtag = std::string(res.header("etag").value_or(""));

                if (!currentEtag.empty() && currentEtag == savedEtag && std::filesystem::exists(modPath)) {
                    self->continueLoadAssets();
                    return;
                }

                self->setSmallText("Downloading RusDash update: 0%");

                async::spawn(
                    [self, directUrl]() {
                        auto dlReq = web::WebRequest();
                        dlReq.userAgent("RusDash-Loader");
                        dlReq.onProgress([self](web::WebProgress const& prog) {
                            if (auto pct = prog.downloadProgress()) {
                                auto val = static_cast<int>(*pct);
                                Loader::get()->queueInMainThread([self, val]() {
                                    self->setSmallText(fmt::format("Downloading RusDash update: {}%", val));
                                });
                            }
                        });
                        return dlReq.get(directUrl);
                    },
                    [self, currentEtag, modPath](web::WebResponse dlRes) {
                        if (dlRes.ok()) {
                            auto bytes = dlRes.data();
                            if (!bytes.empty() && utils::file::writeBinary(modPath, bytes).isOk()) {
                                if (!currentEtag.empty()) {
                                    Mod::get()->setSavedValue("rusdash-mod-etag", currentEtag);
                                }
                                LoaderImpl::get()->reloadRusDashMetadata(modPath);
                                self->setSmallText("RusDash updated!");
                                self->continueLoadAssets();
                                return;
                            }
                        }
                        self->continueLoadAssets();
                    }
                );
            }
        );
    }

    // hook
    bool init(bool fromReload) {
        CCFileUtils::get()->updatePaths();

        if (!LoadingLayer::init(fromReload)) return false;

        NodeIDs::provideFor(this);

        m_fields->m_totalMods = Loader::get()->getAllMods().size();
        m_fields->m_menuDisabled = Loader::get()->getLaunchFlag("disable-custom-menu");
        if (m_fields->m_menuDisabled) {
            return true;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        m_fields->m_smallLabel = CCLabelBMFont::create("", "goldFont.fnt");
        m_fields->m_smallLabel->setPosition(winSize.width / 2, 30.f);
        m_fields->m_smallLabel->setScale(.45f);
        m_fields->m_smallLabel->setID("geode-small-label");
        this->addChild(m_fields->m_smallLabel);

        m_fields->m_smallLabel2 = CCLabelBMFont::create("", "goldFont.fnt");
        m_fields->m_smallLabel2->setPosition(winSize.width / 2, 15.f);
        m_fields->m_smallLabel2->setScale(.45f);
        m_fields->m_smallLabel2->setID("geode-small-label-2");
        this->addChild(m_fields->m_smallLabel2);

        return true;
    }

    void setupLoadingMods() {
        if (Loader::get()->getLoadingState() != Loader::LoadingState::Done) {
            if (Loader::get()->getLoadingState() == Loader::LoadingState::Mods && LoaderImpl::get()->m_refreshingModCount == 0) {
                LoaderImpl::get()->continueRefreshModGraph();
            }
            this->updateLoadedModsLabel();
            this->waitLoadAssets();
        }
        else {
            this->continueLoadAssets();
            this->setSmallText2("");
        }
    }

    void setupLoaderResources() {
        log::debug("Verifying Loader Resources");
        this->setSmallText("Verifying Geode Resources");
        // verify loader resources
        Loader::get()->queueInMainThread([&]() {
            if (!updater::verifyLoaderResources()) {
                log::debug("Downloading Loader Resources");
                this->setSmallText("Downloading Geode Resources");
                this->addEventListener(updater::ResourceDownloadEvent(), [this](updater::UpdateStatus const& status) {
                    this->updateResourcesProgress(status);
                });
            }
            else {
                log::debug("Loading Loader Resources");
                this->setSmallText("Loading Geode Resources");
                updater::updateSpecialFiles();
                this->continueLoadAssets();
            }
        });
    }

    ListenerResult updateResourcesProgress(updater::UpdateStatus status) {
        std::visit(makeVisitor {
            [&](updater::UpdateProgress const& progress) {
                this->setSmallText(fmt::format(
                    "Downloading Geode Resources: {}%", progress.first
                ));
            },
            [&](updater::UpdateFinished) {
                log::debug("Downloaded Loader Resources");
                this->setSmallText("Downloaded Geode Resources");
                this->continueLoadAssets();
            },
            [&](updater::UpdateFailed const& error) {
                log::debug("Failed Loader Resources");
                console::messageBox(
                    "Error updating resources",
                    error + ".\n"
                    "You will have to install resources manually by downloading resources.zip "
                    "from the latest release on GitHub: "
                    "https://github.com/geode-sdk/geode/releases/latest.\n"
                    "The game will be loaded as normal, but please be aware "
                    "that it is very likely to crash. "
                );
                this->setSmallText("Failed to Download Geode Resources");
                this->continueLoadAssets();
            }
        }, status);

        return ListenerResult::Propagate;
    }

    void setupModResources() {
        log::debug("Loading mod resources");
        this->setSmallText("Loading mod resources");
        LoaderImpl::get()->updateResources(true);
        this->continueLoadAssets();
    }

    int getLoadedMods() {
        auto allMods = Loader::get()->getAllMods();
        return std::count_if(allMods.begin(), allMods.end(), [&](auto& item) {
            return item->isLoaded();
        });
    }

    int getEnabledMods() {
        auto allMods = Loader::get()->getAllMods();
        return std::count_if(allMods.begin(), allMods.end(), [&](auto& item) {
            return item->shouldLoad();
        });
    }

    int getCurrentStep() {
        return m_fields->m_geodeLoadStep + m_loadStep + getLoadedMods();
    }

    int getTotalStep() {
        return 3 + 14 + getEnabledMods();
    }

    void updateLoadingBar() {
        auto length = m_sliderGrooveXPos * this->getCurrentStep() / this->getTotalStep();
        m_sliderBar->setTextureRect({0, 0, length, m_sliderGrooveHeight});
    }

    void waitLoadAssets() {
        Loader::get()->queueInMainThread([this]() {
            this->loadAssets();
        });
    }

    void continueLoadAssets() {
        ++m_fields->m_geodeLoadStep;
        Loader::get()->queueInMainThread([this]() {
            this->loadAssets();
        });
    }

    bool skipOnRefresh() {
        if (m_fromRefresh) {
            this->continueLoadAssets();
        }
        return !m_fromRefresh;
    }

    // hook
    void loadAssets() {
        switch (m_fields->m_geodeLoadStep) {
        case 0:
            if (this->skipOnRefresh()) this->setupLoadingMods();
            break;
        case 1:
            if (this->skipOnRefresh()) this->setupLoaderResources();
            break;
        case 2:
            this->setupModResources();
            break;
        case 3:
        default:
            this->setSmallText("Loading game resources");
            LoadingLayer::loadAssets();
            break;
        }
        this->updateLoadingBar();
    }
};

struct FallbackCustomLoadingLayer : Modify<FallbackCustomLoadingLayer, CCLayer> {
    static void onModify(auto& self) {
        GEODE_FORWARD_COMPAT_ENABLE_HOOKS_INNER("")
        else if (!self.setHookPriority("CCLayer::init", geode::node_ids::GEODE_ID_PRIORITY)) {
            log::warn("Failed to set CCLayer::init hook priority, node IDs may not work properly");
        }
    }

    bool init() {
        if (!CCLayer::init())
            return false;
        auto* self = typeinfo_cast<LoadingLayer*>(this);
        if (!self)
            return true;

        NodeIDs::provideFor(self);

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto label = CCLabelBMFont::create(
            "Loading Geode without UI, see console for details.",
            "goldFont.fnt"
        );
        // this code is weird but its to avoid any virtual calls,
        // which can change between versions. so instead, we force
        // it to use the symbol, so it would only break if the function signature
        // were to change.
        label->CCNode::setPosition(winSize.width / 2, 30.f);
        label->CCLabelBMFont::setScale(.45f);
        label->CCNode::setZOrder(99);
        this->CCNode::addChild(label);
        // label->setID("geode-small-label");

        // TODO: verify loader resources on fallback?

        LoaderImpl::get()->updateResources(true);

        return true;
    }
};
