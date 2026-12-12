#pragma once

#include <Geode/Geode.hpp>
#include <functional>

using namespace geode::prelude;

namespace SongDownloadAlert {
    using CompletionCallback =
        std::function<void(const std::vector<int>&)>;

    std::vector<int> getMissingSongs();

    void show(
        const std::vector<int>& songs,
        CompletionCallback callback = nullptr
    );
}
