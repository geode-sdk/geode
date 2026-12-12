#include "SongDownloadAlert.hpp"
#include "RequiredSongs.hpp"
#include <sys/stat.h>

namespace {
    static constexpr int MAX_ATTEMPTS = 3;
    static constexpr float POPUP_WIDTH = 340.0f;

    bool fileExists(const std::string& pPath) {
        struct stat st;
        return stat(pPath.c_str(), &st) == 0;
    }

    bool isDownloaded(int pSongID) {
        return fileExists(MusicDownloadManager::sharedState()->pathForSong(pSongID));
    }

    class Downloader : public MusicDownloadDelegate {
    public:
        bool m_active = false;
        std::vector<int> m_songs;
        std::vector<int> m_queue;
        std::map<int, int> m_attempts;
        int m_total = 0;
        int m_done = 0;
        int m_current = 0;
        bool m_waitingForInfo = false;

        FLAlertLayer* m_alert = nullptr;
        CCLabelBMFont* m_progressLabel = nullptr;
        CustomSongWidget* m_songWidget = nullptr;
        CCPoint m_widgetPos;
SongDownloadAlert::CompletionCallback m_callback = nullptr;
        bool m_registered = false;

        static Downloader* get() {
            static Downloader* instance = new Downloader();
            return instance;
        }

void begin(
    const std::vector<int>& pSongs,
    SongDownloadAlert::CompletionCallback callback
) {
    if (m_active) return;

    discardPopup();
    m_callback = std::move(callback);

    m_songs = pSongs;
    m_queue = pSongs;
    m_attempts.clear();

    m_total = static_cast<int>(pSongs.size());
    m_done = 0;
    m_current = 0;

    m_waitingForInfo = false;
    m_active = true;

    if (!m_registered) {
        MusicDownloadManager::sharedState()
            ->addMusicDownloadDelegate(this);

        m_registered = true;
    }

    buildPopup();
    m_alert->show();

    downloadNext();
}

        void buildPopup() {
            m_alert = FLAlertLayer::create(
                nullptr,
                "Downloading Songs",
                "\n\n\n\n\n",
                "Cancel",
                nullptr,
                POPUP_WIDTH
            );
            m_alert->retain();

            auto mainLayer = m_alert->m_mainLayer;
            auto winSize = CCDirector::sharedDirector()->getWinSize();

            CCPoint center = ccp(winSize.width / 2.0f, winSize.height / 2.0f);
            float height = 180.0f;

            auto children = mainLayer->getChildren();
            if (children && children->count() > 0) {
                auto bgSpr = (CCNode*)children->objectAtIndex(0);
                auto size = bgSpr->getContentSize();

                if (size.width > 100.0f && size.height > 100.0f) {
                    center = bgSpr->getPosition();
                    height = size.height;
                }
            }

            m_widgetPos = ccp(center.x, center.y + 14.0f);

            m_progressLabel = CCLabelBMFont::create("", "bigFont.fnt");
            m_progressLabel->setScale(0.5f);
            m_progressLabel->setPosition(ccp(
                center.x,
                center.y - (height / 2.0f) + 45.0f
            ));
            mainLayer->addChild(m_progressLabel, 10);
        }

        void discardPopup() {
            if (m_alert)
                m_alert->release();

            m_alert = nullptr;
            m_progressLabel = nullptr;
            m_songWidget = nullptr;
        }

        bool alive() {
    if (!m_active) return false;

    if (!m_alert || !m_alert->getParent()) {
        m_progressLabel = nullptr;
        m_songWidget = nullptr;
    }

    return true;
}

        void showSongWidget(int pSongID) {
          if (!m_alert || !m_alert->getParent()) {
          m_songWidget = nullptr;
         return;
            }
            if (m_songWidget) {
                m_songWidget->removeFromParentAndCleanup(true);
                m_songWidget = nullptr;
            }

            auto songObject = SongInfoObject::create(pSongID);
            m_songWidget = CustomSongWidget::create(
                songObject, nullptr,
                false, false, true, false, false, false,
                0, false, false
            );
            m_songWidget->onDownload(nullptr);
            m_songWidget->setPosition(m_widgetPos);
            m_songWidget->updateSongInfo();
            m_songWidget->getSongInfoIfUnloaded();
            m_alert->m_mainLayer->addChild(m_songWidget, 10);
        }

        void downloadNext() {
            m_waitingForInfo = false;

            if (m_queue.empty()) {
                finish();
                return;
            }

            m_current = m_queue.front();

            int shown = m_done + 1;
            if (m_progressLabel) {
            auto sFrac =
           std::to_string(shown) + " / " +
           std::to_string(m_total);

           m_progressLabel->setString(sFrac.c_str());
           }
            showSongWidget(m_current);

            auto music = MusicDownloadManager::sharedState();
            if (!music->getSongInfoObject(m_current)) {
                m_waitingForInfo = true;
                music->getSongInfo(m_current, true);
                return;
            }

            music->downloadSong(m_current);
        }

        void songResolved(bool pOk) {
            m_queue.erase(m_queue.begin());

            if (pOk) {
                m_done++;
            } else {
                int tries = ++m_attempts[m_current];

                if (tries < MAX_ATTEMPTS)
                    m_queue.push_back(m_current);
                else
                    m_done++;
            }

            downloadNext();
        }

void finish() {
    m_active = false;

    std::vector<int> failed;

    for (int id : m_songs) {
        if (!isDownloaded(id)) {
            failed.push_back(id);
        }
    }

    if (failed.empty()) {
        log::info("Neo PS: All required songs downloaded.");
    } else {
        log::warn(
            "Neo PS: {} song(s) could not be downloaded.",
            failed.size()
        );

        for (int id : failed) {
            log::warn("Missing song: {}", id);
        }
    }

    if (m_alert && m_alert->getParent()) {
        m_alert->removeFromParentAndCleanup(true);
    }

    discardPopup();

    auto callback = std::move(m_callback);
    m_callback = nullptr;

    // Continuar incluso si existen canciones fallidas.
    if (callback) {
        callback(failed);
    }
}

        void loadSongInfoFinished(SongInfoObject* pObject) override {
            if (!alive() || !m_waitingForInfo || !pObject) return;
            if (pObject->m_songID != m_current) return;

            m_waitingForInfo = false;
            MusicDownloadManager::sharedState()->downloadSong(m_current);
        }

        void loadSongInfoFailed(int pID, GJSongError pError) override {
            if (!alive() || !m_waitingForInfo || pID != m_current) return;

            songResolved(false);
        }

        void downloadSongFinished(int pID) override {
            if (!alive() || pID != m_current) return;

            songResolved(true);
        }

        void downloadSongFailed(int pID, GJSongError pError) override {
            if (!alive() || pID != m_current) return;

            songResolved(false);
        }

        void downloadSongStarted(int pID) override { }
        void songStateChanged() override { }
        void downloadSFXFinished(int pID) override { }
        void downloadSFXFailed(int pID, GJSongError pError) override { }
        void musicActionFinished(GJMusicAction pAction) override { }
        void musicActionFailed(GJMusicAction pAction) override { }
        void newsImageDownloaded(std::string pKey) override { }
        void newsImageFailed(std::string pKey) override { }
    };
}

std::vector<int> SongDownloadAlert::getMissingSongs() {
    std::vector<int> missing;

    for (int id : REQUIRED_SONGS) {
        if (id <= 0) continue;
        if (isDownloaded(id)) continue;

        if (std::find(missing.begin(), missing.end(), id) == missing.end())
            missing.push_back(id);
    }

    return missing;
}

void SongDownloadAlert::show(
    const std::vector<int>& pSongs,
    CompletionCallback callback
) {
    if (pSongs.empty()) {
        if (callback) callback({});
        return;
    }

    Downloader::get()->begin(pSongs, std::move(callback));
}
