#pragma once

#include <Geode/cocos/textures/CCTexture2D.h>
#include <Geode/utils/async.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/utils/function.hpp>
#include <Geode/utils/web.hpp>

#include <chrono>
#include <deque>
#include <list>
#include <string>
#include <unordered_map>

namespace geode {
    /// Downloads and keeps images used by markdown.
    /// Not thread-safe (main thread only).
    class RemoteImageCache final {
    public:
        using Callback = Function<void(bool)>;

        static RemoteImageCache& get();

        cocos2d::CCTexture2D* find(std::string const& url);

        bool hasFailed(std::string const& url);

        void load(std::string const& url, cocos2d::CCNode* owner, Callback callback);

    private:
        enum class State {
            Queued,
            Fetching,
            Decoding,
            Ready,
            Failed,
        };

        struct Waiter {
            WeakRef<cocos2d::CCNode> owner;
            Callback callback;
        };

        struct Entry {
            State state = State::Queued;
            std::vector<Waiter> waiters;
            async::TaskHolder<Result<ByteVector>> task;
            Ref<cocos2d::CCTexture2D> texture;
            size_t bytes = 0;
            std::list<std::string>::iterator lru;
            std::chrono::steady_clock::time_point failedAt;
        };

        std::unordered_map<std::string, Entry> m_entries;
        std::deque<std::string> m_queue;
        std::list<std::string> m_lru;
        size_t m_usedBytes = 0;
        size_t m_activeFetches = 0;

        RemoteImageCache() = default;

        static arc::Future<Result<ByteVector>> fetch(std::string url);

        void pump();
        void start(std::string const& url);
        void onProgress(std::string const& url, utils::web::WebProgress const& progress);
        void onFetched(std::string const& url, Result<ByteVector> result);
        void succeed(std::string const& url, Ref<cocos2d::CCTexture2D> texture);
        void fail(std::string const& url, std::string reason);
        void notify(Entry& entry, bool ok);
        void evict();
    };
}
