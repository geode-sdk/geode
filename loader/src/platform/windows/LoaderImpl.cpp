#include <Geode/loader/IPC.hpp>
#include <Geode/loader/Log.hpp>
#include <loader/ModImpl.hpp>
#include <loader/LoaderImpl.hpp>
#include <Geode/utils/string.hpp>
#include <Windows.h>
#include <processenv.h>

using namespace geode::prelude;

#include "gdTimestampMap.hpp"
std::string Loader::Impl::getGameVersion() {
    if (m_gdVersion.empty()) {
        auto dosHeader = reinterpret_cast<IMAGE_DOS_HEADER*>(geode::base::get());
        auto ntHeader = reinterpret_cast<PIMAGE_NT_HEADERS>(geode::base::get() + dosHeader->e_lfanew);
        auto timestamp = ntHeader->FileHeader.TimeDateStamp;
        m_gdVersion = timestampToVersion(timestamp);
    }
    return m_gdVersion;
}

bool Loader::Impl::supportsLaunchArguments() const {
    return true;
}

std::string Loader::Impl::getLaunchCommand() const {
    return utils::string::wideToUtf8(GetCommandLineW());
}

bool Loader::Impl::isModVersionSupported(VersionInfo const& target) {
    return semverCompare(this->getVersion(), target);
}

bool Loader::Impl::isForwardCompatMode() {
    if (!m_forwardCompatMode.has_value()) {
        m_forwardCompatMode = !this->getGameVersion().empty() &&
            this->getGameVersion() != GEODE_STR(GEODE_GD_VERSION);
    }
    return m_forwardCompatMode.value();
}