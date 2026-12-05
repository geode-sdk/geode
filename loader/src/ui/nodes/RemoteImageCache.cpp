#include "RemoteImageCache.hpp"
#include "TextureDecode.hpp"

#include <Geode/loader/Loader.hpp>
#include <Geode/loader/Log.hpp>
#include <cstring>
#include <span>

using namespace geode::prelude;

static constexpr size_t MAX_CONCURRENT_FETCHES = 4;
static constexpr size_t MAX_REDIRECTS = 3;
static constexpr size_t MAX_DOWNLOAD_SIZE = 5 * 1024 * 1024;
static constexpr uint32_t MAX_IMAGE_SIDE = 4096;
static constexpr size_t CACHE_BUDGET = 64 * 1024 * 1024;
static constexpr auto FAILURE_RETRY_DELAY = std::chrono::minutes(5);

RemoteImageCache& RemoteImageCache::get() {
    // intentional leak
    static auto instance = new RemoteImageCache();
    return *instance;
}

static std::string resolveRedirect(std::string_view from, std::string_view location) {
    if (location.starts_with("//")) {
        return fmt::format("https:{}", location);
    }
    if (location.starts_with("/")) {
        auto hostEnd = from.find('/', from.find("://") + 3);
        return fmt::format("{}{}", from.substr(0, hostEnd), location);
    }
    return std::string(location);
}

arc::Future<Result<ByteVector>> RemoteImageCache::fetch(std::string url) {
    ARC_FRAME();
    auto key = url;
    auto userAgent = fmt::format(
        "Geode/{} (+https://geode-sdk.org)", Loader::get()->getVersion().toNonVString()
    );

    for (size_t redirects = 0;; redirects++) {
        if (!url.starts_with("https://")) {
            co_return Err("only https images are allowed");
        }

        auto req = web::WebRequest();
        req.timeout(asp::Duration::fromSecs(15));
        req.followRedirects(false);
        req.userAgent(userAgent);
        req.onProgress([key](web::WebProgress const& progress) {
            RemoteImageCache::get().onProgress(key, progress);
        });

        auto response = co_await req.get(url);

        if (response.redirected()) {
            auto location = response.header("location");
            if (!location) location = response.header("Location");

            if (!location) {
                co_return Err(fmt::format("redirect ({}) without a location", response.code()));
            }
            if (redirects >= MAX_REDIRECTS) {
                co_return Err("too many redirects");
            }

            url = resolveRedirect(url, *location);
            continue;
        }

        if (!response.ok()) {
            auto message = response.errorMessage();
            if (message.empty()) {
                co_return Err(fmt::format("request failed with code {}", response.code()));
            }
            co_return Err(fmt::format("request failed with code {}: {}", response.code(), message));
        }

        co_return Ok(std::move(response).data());
    }
}

static Result<> checkImageSize(std::span<uint8_t const> data) {
    auto be16 = [&](size_t i) -> uint32_t { return data[i] << 8 | data[i + 1]; };
    auto be32 = [&](size_t i) -> uint32_t { return be16(i) << 16 | be16(i + 2); };

    std::optional<std::pair<uint32_t, uint32_t>> size;

    // this is horrific but probably not worth it to outsource it to another library
    if (data.size() >= 8 && std::memcmp(data.data(), "\x89PNG\r\n\x1a\n", 8) == 0) {
        if (data.size() >= 24 && std::memcmp(data.data() + 12, "IHDR", 4) == 0) {
            size = { be32(16), be32(20) };
        }
    } else if (data.size() >= 2 && data[0] == 0xFF && data[1] == 0xD8) {
        size_t i = 2;
        // we love magic numbers!!
        while (i + 9 < data.size() && data[i] == 0xFF) {
            uint8_t marker = data[i + 1];

            if (marker == 0xFF) {
                // fill byte
                i += 1;
            } else if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7)) {
                // markers without a length
                i += 2;
            } else if (marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC) {
                // start of frame
                size = { be16(i + 7), be16(i + 5) };
                break;
            } else {
                i += 2 + be16(i + 2);
            }
        }
    } else {
        return Ok();
    }

    if (!size) {
        return Err("invalid image header");
    }

    auto [width, height] = *size;
    if (width > MAX_IMAGE_SIDE || height > MAX_IMAGE_SIDE) {
        return Err(fmt::format("image is too large ({}x{})", width, height));
    }

    return Ok();
}

CCTexture2D* RemoteImageCache::find(std::string const& url) {
    auto it = m_entries.find(url);
    if (it == m_entries.end() || it->second.state != State::Ready) {
        return nullptr;
    }

    m_lru.splice(m_lru.begin(), m_lru, it->second.lru);
    return it->second.texture;
}

bool RemoteImageCache::hasFailed(std::string const& url) {
    auto it = m_entries.find(url);
    return it != m_entries.end()
        && it->second.state == State::Failed
        && std::chrono::steady_clock::now() - it->second.failedAt < FAILURE_RETRY_DELAY;
}

void RemoteImageCache::load(std::string const& url, CCNode* owner, Callback callback) {
    auto it = m_entries.find(url);
    if (it != m_entries.end()) {
        auto& entry = it->second;
        switch (entry.state) {
            case State::Ready: {
                m_lru.splice(m_lru.begin(), m_lru, entry.lru);
                return callback(true);
            }

            case State::Failed: {
                if (this->hasFailed(url)) {
                    return callback(false);
                }
                m_entries.erase(it);
                break;
            }

            default: {
                entry.waiters.push_back({ owner, std::move(callback) });
                return;
            }
        }
    }

    m_entries[url].waiters.push_back({ owner, std::move(callback) });
    m_queue.push_back(url);
    this->pump();
}

void RemoteImageCache::pump() {
    while (m_activeFetches < MAX_CONCURRENT_FETCHES && !m_queue.empty()) {
        auto url = std::move(m_queue.front());
        m_queue.pop_front();

        auto it = m_entries.find(url);
        if (it == m_entries.end() || it->second.state != State::Queued) {
            continue;
        }

        auto& waiters = it->second.waiters;
        std::erase_if(waiters, [](Waiter const& waiter) { return !waiter.owner.valid(); });
        if (waiters.empty()) {
            m_entries.erase(it);
            continue;
        }

        this->start(url);
    }
}

void RemoteImageCache::start(std::string const& url) {
    auto& entry = m_entries.at(url);
    entry.state = State::Fetching;
    m_activeFetches += 1;

    entry.task.spawn(
        "RemoteImageCache fetch",
        fetch(url),
        [this, url](Result<ByteVector> result) {
            this->onFetched(url, std::move(result));
        }
    );
}

void RemoteImageCache::onProgress(std::string const& url, web::WebProgress const& progress) {
    auto it = m_entries.find(url);
    if (it == m_entries.end() || it->second.state != State::Fetching) {
        return;
    }

    if (progress.downloadTotal() > MAX_DOWNLOAD_SIZE || progress.downloaded() > MAX_DOWNLOAD_SIZE) {
        this->fail(url, "image is larger than 5 MB");
    }
}

void RemoteImageCache::onFetched(std::string const& url, Result<ByteVector> result) {
    auto it = m_entries.find(url);
    if (it == m_entries.end() || it->second.state != State::Fetching) {
        return;
    }

    it->second.state = State::Decoding;
    m_activeFetches -= 1;
    this->pump();

    if (!result) {
        return this->fail(url, std::move(result).unwrapErr());
    }

    auto data = std::move(result).unwrap();
    if (data.size() > MAX_DOWNLOAD_SIZE) {
        return this->fail(url, "image is larger than 5 MB");
    }
    if (auto res = checkImageSize(data); !res) {
        return this->fail(url, std::move(res).unwrapErr());
    }

    decodeTextureAsync(std::move(data), CCImage::kFmtUnKnown, [url](Result<Ref<CCTexture2D>> result) {
        auto& cache = RemoteImageCache::get();
        if (!result) {
            cache.fail(url, std::move(result).unwrapErr());
        } else {
            cache.succeed(url, std::move(result).unwrap());
        }
    });
}

void RemoteImageCache::succeed(std::string const& url, Ref<CCTexture2D> texture) {
    auto it = m_entries.find(url);
    if (it == m_entries.end() || it->second.state != State::Decoding) {
        return;
    }

    auto& entry = it->second;
    entry.state = State::Ready;
    entry.texture = std::move(texture);
    entry.bytes = size_t(entry.texture->getPixelsWide()) * entry.texture->getPixelsHigh() * 4;
    m_lru.push_front(url);
    entry.lru = m_lru.begin();
    m_usedBytes += entry.bytes;

    this->notify(entry, true);
    this->evict();
}

void RemoteImageCache::fail(std::string const& url, std::string reason) {
    auto it = m_entries.find(url);
    if (it == m_entries.end()) {
        return;
    }

    auto& entry = it->second;
    if (entry.state == State::Ready || entry.state == State::Failed) {
        return;
    }
    if (entry.state == State::Fetching) {
        entry.task.cancel();
        m_activeFetches -= 1;
    }

    log::warn("Failed to load image {}: {}", url, reason);
    entry.state = State::Failed;
    entry.failedAt = std::chrono::steady_clock::now();

    this->notify(entry, false);
    this->pump();
}

void RemoteImageCache::notify(Entry& entry, bool ok) {
    auto waiters = std::move(entry.waiters);
    entry.waiters.clear();

    for (auto& waiter : waiters) {
        if (waiter.owner.valid()) {
            waiter.callback(ok);
        }
    }
}

void RemoteImageCache::evict() {
    while (m_usedBytes > CACHE_BUDGET && m_lru.size() > 1) {
        auto it = m_entries.find(m_lru.back());
        m_usedBytes -= it->second.bytes;
        m_lru.pop_back();
        m_entries.erase(it);
    }
}
