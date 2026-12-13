#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace redact {
    constexpr std::string_view REPLACEMENT = "<user>";

    void init();

    void setEnabled(bool enabled);

    std::optional<std::string> redactUserPaths(std::string_view text);

    namespace detail {
        std::optional<std::string> normalizeHomePath(std::string_view path);

        std::optional<std::string> redactPaths(
            std::string_view text, std::span<std::string const> homes
        );
    }
}
