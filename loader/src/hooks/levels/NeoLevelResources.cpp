#include <Geode/Geode.hpp>
#include <Geode/utils/file.hpp>

#include "NeoLevelResources.hpp"

#include <algorithm>
#include <cctype>
#include <string>

using namespace geode::prelude;

namespace NeoLevelResources {

bool sync() {
    static bool completed = false;

    if (completed)
        return true;

    auto mod = Mod::get();

    // ZIP packaged by Geode
    auto zipPath = mod->getResourcesDir() / "levels.zip";

    // Persistent Neo PS directory
    auto targetDir = mod->getConfigDir() / "levels";
    auto managedDir = targetDir / ".neo-managed";

    auto archiveResult = file::Unzip::create(zipPath);

    if (!archiveResult) {
        log::warn("NeoLevels: Cannot open levels.zip");
        return false;
    }

    auto archive = std::move(archiveResult).unwrap();

    if (auto err = file::createDirectoryAll(targetDir).err()) {
        log::error("NeoLevels: {}", err);
        return false;
    }

    if (auto err = file::createDirectoryAll(managedDir).err()) {
        log::error("NeoLevels: {}", err);
        return false;
    }

    auto entries = archive.getEntries();

    for (auto const& entry : entries) {
        std::string entryName = entry.string();

        // Normalize ZIP separators
        std::replace(
            entryName.begin(),
            entryName.end(),
            '\\',
            '/'
        );

// Extract this ZIP entry into memory
auto extracted = archive.extract(entry);

if (!extracted) {
    log::warn("NeoLevels: Cannot extract {}", name);
    continue;
}

auto bytes = std::move(extracted).unwrap();

std::string packaged(
    bytes.begin(),
    bytes.end()
);
        
// Accept levels/<id>.txt and world/<id>.txt
bool isWorld = false;
std::string name;

if (entryName.rfind("levels/", 0) == 0) {
    name = entryName.substr(7);
}
else if (entryName.rfind("world/", 0) == 0) {
    name = entryName.substr(6);
    isWorld = true;
}
else {
    continue;
}

// Reject nested paths.
if (name.find('/') != std::string::npos)
    continue;

// Only TXT files.
if (name.size() <= 4 ||
    name.substr(name.size() - 4) != ".txt")
    continue;

auto id = name.substr(0, name.size() - 4);

if (id.empty())
    continue;

if (!std::all_of(
    id.begin(),
    id.end(),
    [](unsigned char c) {
        return std::isdigit(c) != 0;
    }
)) {
    continue;
}

// Separate persistent directories.
auto destinationDir = targetDir;
auto baselineDir = managedDir;

if (isWorld) {
    destinationDir /= "world";
    baselineDir /= "world";

    if (auto err = file::createDirectoryAll(destinationDir).err()) {
        log::error("NeoWorld: {}", err);
        continue;
    }

    if (auto err = file::createDirectoryAll(baselineDir).err()) {
        log::error("NeoWorld baseline: {}", err);
        continue;
    }
}

auto destinationDir = targetDir;
auto baselineDir = managedDir;

if (isWorld) {
    destinationDir /= "world";
    baselineDir /= "world";

    if (auto err = file::createDirectoryAll(destinationDir).err()) {
        log::error("NeoLevels world directory: {}", err);
        continue;
    }

    if (auto err = file::createDirectoryAll(baselineDir).err()) {
        log::error("NeoLevels world baseline: {}", err);
        continue;
    }
}

auto destination = destinationDir / name;
auto baseline = baselineDir / name;

        // Existing file without baseline:
        // It belongs to the user, so preserve it.
        if (!previous) {
            log::debug("NeoLevels: Preserving manual {}", name);
            continue;
        }

        // Local modifications detected.
        if (current.unwrap() != previous.unwrap()) {
            log::debug("NeoLevels: Preserving edited {}", name);
            continue;
        }

        // Update an unchanged managed file.
        if (current.unwrap() != packaged) {
            if (auto err = file::writeStringSafe(
                destination, packaged
            ).err()) {
                log::error("NeoLevels update: {}", err);
                continue;
            }

            if (auto err = file::writeStringSafe(
                baseline, packaged
            ).err()) {
                log::error("NeoLevels baseline update: {}", err);
                continue;
            }

            log::info("NeoLevels: Updated {}", name);
        }
    }

    completed = true;

    log::info("NeoLevels: Synchronization completed");
    return true;
}

}
