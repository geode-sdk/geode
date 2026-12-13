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

        // Accept:
        // levels/<numeric-id>.txt
        // world/<numeric-id>.txt
        bool isWorld = false;
        std::string name;

        constexpr char levelsPrefix[] = "levels/";
        constexpr char worldPrefix[] = "world/";

        if (entryName.rfind(levelsPrefix, 0) == 0) {
            name = entryName.substr(
                sizeof(levelsPrefix) - 1
            );
        }
        else if (entryName.rfind(worldPrefix, 0) == 0) {
            name = entryName.substr(
                sizeof(worldPrefix) - 1
            );
            isWorld = true;
        }
        else {
            continue;
        }

        // Reject nested paths
        if (name.empty() ||
            name.find('/') != std::string::npos) {
            continue;
        }

        // Only TXT files
        if (name.size() <= 4 ||
            name.substr(name.size() - 4) != ".txt") {
            continue;
        }

        // Validate numeric ID
        auto id = name.substr(0, name.size() - 4);

        if (id.empty()) {
            continue;
        }

        if (!std::all_of(
            id.begin(),
            id.end(),
            [](unsigned char c) {
                return std::isdigit(c) != 0;
            }
        )) {
            continue;
        }

        // Extract this ZIP entry into memory
        auto extracted = archive.extract(entry);

        if (!extracted) {
            log::warn("NeoLevels: Cannot extract {}", entryName);
            continue;
        }

        auto bytes = std::move(extracted).unwrap();

        // IMPORTANT: Keep the extracted data alive as a string.
        std::string packaged(
            bytes.begin(),
            bytes.end()
        );

        // Select destination directories
        auto destinationDir = targetDir;
        auto baselineDir = managedDir;

        if (isWorld) {
            destinationDir /= "world";
            baselineDir /= "world";

            if (auto err = file::createDirectoryAll(
                destinationDir
            ).err()) {
                log::error("NeoLevels world directory: {}", err);
                continue;
            }

            if (auto err = file::createDirectoryAll(
                baselineDir
            ).err()) {
                log::error("NeoLevels world baseline: {}", err);
                continue;
            }
        }

        auto destination = destinationDir / name;
        auto baseline = baselineDir / name;

        auto current = file::readString(destination);
        auto previous = file::readString(baseline);

        // New file: install it.
        if (!current) {
            if (auto err = file::writeStringSafe(
                destination,
                packaged
            ).err()) {
                log::error("NeoLevels install: {}", err);
                continue;
            }

            if (auto err = file::writeStringSafe(
                baseline,
                packaged
            ).err()) {
                log::error("NeoLevels baseline: {}", err);
                continue;
            }

            log::info(
                "NeoLevels: Installed {}",
                entryName
            );

            continue;
        }

        // Existing file without baseline:
        // It belongs to the user, so preserve it.
        if (!previous) {
            log::debug(
                "NeoLevels: Preserving manual {}",
                entryName
            );

            continue;
        }

        // Read existing contents.
        auto currentData = current.unwrap();
        auto previousData = previous.unwrap();

        // Local modifications detected.
        if (currentData != previousData) {
            log::debug(
                "NeoLevels: Preserving edited {}",
                entryName
            );

            continue;
        }

        // Update an unchanged managed file.
        if (currentData != packaged) {
            if (auto err = file::writeStringSafe(
                destination,
                packaged
            ).err()) {
                log::error("NeoLevels update: {}", err);
                continue;
            }

            if (auto err = file::writeStringSafe(
                baseline,
                packaged
            ).err()) {
                log::error("NeoLevels baseline update: {}", err);
                continue;
            }

            log::info(
                "NeoLevels: Updated {}",
                entryName
            );
        }
    }

    completed = true;

    log::info("NeoLevels: Synchronization completed");

    return true;
}

}
