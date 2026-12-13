#include "redact.hpp"

#include <Geode/platform/cplatform.h>
#include <algorithm>
#include <atomic>
#include <cstdlib>

#if defined(GEODE_IS_WINDOWS)
    #include <Geode/utils/string.hpp>
    #include <Windows.h>
#elif defined(GEODE_IS_MACOS)
    #include <pwd.h>
    #include <unistd.h>
#endif

static std::atomic<bool> s_enabled = true;

static bool isSeparator(char c) {
    return c == '/' || c == '\\';
}

static char normalizeChar(char c) {
    if (c == '\\') return '/';
    if (c >= 'A' && c <= 'Z') return static_cast<char>(c - 'A' + 'a');
    return c;
}

static bool continuesComponent(char c) {
    auto uc = static_cast<unsigned char>(c);
    return (uc >= 'a' && uc <= 'z') || (uc >= 'A' && uc <= 'Z') ||
        (uc >= '0' && uc <= '9') || uc == '_' || uc == '-' || uc >= 0x80;
}

std::optional<std::string> redact::detail::normalizeHomePath(
    std::string_view path
) {
    for (std::string_view prefix : {"\\??\\", "\\\\?\\", "//?/"}) {
        if (path.starts_with(prefix)) {
            path.remove_prefix(prefix.size());
            break;
        }
    }

    if (path.size() >= 2 && path[1] == ':' &&
        ((path[0] >= 'A' && path[0] <= 'Z') ||
         (path[0] >= 'a' && path[0] <= 'z'))) {
        path.remove_prefix(2);
    }

    while (!path.empty() && isSeparator(path.back())) {
        path.remove_suffix(1);
    }

    if (path.empty() || !isSeparator(path.front())) {
        return std::nullopt;
    }

    std::string out;
    out.reserve(path.size());
    for (char c : path) {
        if (isSeparator(c) && !out.empty() && out.back() == '/') continue;
        out.push_back(normalizeChar(c));
    }

    auto lastSep = out.rfind('/');
    if (lastSep == 0 || lastSep == std::string::npos ||
        lastSep + 1 >= out.size()) {
        return std::nullopt;
    }

    return out;
}

static bool matchesAt(
    std::string_view text, size_t pos, std::string_view home
) {
    if (text.size() - pos < home.size()) {
        return false;
    }
    for (size_t i = 0; i < home.size(); i++) {
        if (normalizeChar(text[pos + i]) != home[i]) {
            return false;
        }
    }
    auto end = pos + home.size();
    return end == text.size() || !continuesComponent(text[end]);
}

std::optional<std::string> redact::detail::redactPaths(
    std::string_view text, std::span<std::string const> homes
) {
    if (homes.empty() || text.find_first_of("/\\") == std::string_view::npos) {
        return std::nullopt;
    }

    std::string out;
    size_t copied = 0;

    for (size_t i = 0; i < text.size(); i++) {
        if (!isSeparator(text[i])) continue;

        for (auto const& home : homes) {
            if (!matchesAt(text, i, home)) continue;

            auto nameStart = i + home.rfind('/') + 1;
            if (out.empty()) {
                out.reserve(text.size());
            }
            out.append(text.substr(copied, nameStart - copied));
            out.append(REPLACEMENT);
            copied = i + home.size();
            i = copied - 1;
            break;
        }
    }

    if (copied == 0) {
        return std::nullopt;
    }
    out.append(text.substr(copied));
    return out;
}

#ifdef GEODE_IS_WINDOWS
static std::string getEnvironmentVariableUtf8(wchar_t const* name) {
    DWORD size = GetEnvironmentVariableW(name, nullptr, 0);
    if (size == 0) {
        return {};
    }
    std::wstring value(size, L'\0');
    DWORD len = GetEnvironmentVariableW(name, value.data(), size);
    if (len == 0 || len >= size) {
        return {};
    }
    value.resize(len);
    return geode::utils::string::wideToUtf8(value);
}

static std::string getShortPath(std::string const& path) {
    auto wide = geode::utils::string::utf8ToWide(path);
    DWORD size = GetShortPathNameW(wide.c_str(), nullptr, 0);
    if (size == 0) {
        return {};
    }
    std::wstring shortPath(size, L'\0');
    DWORD len = GetShortPathNameW(wide.c_str(), shortPath.data(), size);
    if (len == 0 || len >= size) {
        return {};
    }
    shortPath.resize(len);
    return geode::utils::string::wideToUtf8(shortPath);
}
#endif

static std::vector<std::string> findHomeDirectories() {
    std::vector<std::string> found;

#if defined(GEODE_IS_WINDOWS)
    auto profile = getEnvironmentVariableUtf8(L"USERPROFILE");
    if (!profile.empty()) {
        found.push_back(getShortPath(profile));
        found.push_back(std::move(profile));
    }

    found.push_back(getEnvironmentVariableUtf8(L"WINE_HOST_HOME"));
    found.push_back(getEnvironmentVariableUtf8(L"WINEHOMEDIR"));
    found.push_back(getEnvironmentVariableUtf8(L"HOME"));
#elif defined(GEODE_IS_MACOS)
    if (auto home = std::getenv("HOME")) {
        found.push_back(home);
    }

    passwd pwd;
    passwd* result = nullptr;
    char buffer[4096];
    if (getpwuid_r(getuid(), &pwd, buffer, sizeof(buffer), &result) == 0 &&
        result && result->pw_dir) {
        found.push_back(result->pw_dir);
    }
#endif

    std::vector<std::string> homes;
    for (auto const& path : found) {
        if (auto normalized = redact::detail::normalizeHomePath(path)) {
            homes.push_back(std::move(*normalized));
        }
    }

    std::sort(homes.begin(), homes.end(), [](auto const& a, auto const& b) {
        if (a.size() != b.size()) return a.size() > b.size();
        return a < b;
    });
    homes.erase(std::unique(homes.begin(), homes.end()), homes.end());
    return homes;
}

static std::vector<std::string> const& getHomeDirectories() {
    static std::vector<std::string> s_homes = findHomeDirectories();
    return s_homes;
}

void redact::init() {
    (void)getHomeDirectories();
}

void redact::setEnabled(bool enabled) {
    s_enabled.store(enabled, std::memory_order::relaxed);
}

std::optional<std::string> redact::redactUserPaths(std::string_view text) {
    if (!s_enabled.load(std::memory_order::relaxed)) {
        return std::nullopt;
    }
    return detail::redactPaths(text, getHomeDirectories());
}
