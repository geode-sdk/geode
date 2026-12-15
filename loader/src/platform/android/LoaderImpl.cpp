#include <Geode/loader/IPC.hpp>
#include <loader/LoaderImpl.hpp>
#include <Geode/cocos/platform/android/jni/JniHelper.h>
#include <asp/fs/fs.hpp>
#include <jni.h>

#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>

using namespace geode::prelude;

// Crear directorios recursivamente
bool createDirectories(const std::string& path) {
    std::string current;

    for (size_t i = 0; i < path.size(); ++i) {
        current += path[i];

        if (path[i] == '/' && current.size() > 1) {
            if (mkdir(current.c_str(), 0777) != 0 &&
                errno != EEXIST) {
                return false;
            }
        }
    }

    if (mkdir(path.c_str(), 0777) != 0 &&
        errno != EEXIST) {
        return false;
    }

    return access(path.c_str(), W_OK) == 0;
}

asp::fs::Path getExternalDir() {
    std::string path =
        "/storage/emulated/0/Android/media/"
        "omarstudios.neo_launcher/";

    if (createDirectories(path)) {
        log::info("Using external storage: {}", path);
        return asp::fs::Path(path);
    }

    log::error(
        "External storage unavailable: {}",
        path
    );

    return asp::fs::Path("");
}

std::string Loader::Impl::getGameVersion() {
    constexpr std::string_view TARGET_GD_VERSION = "2.2091";

    if (m_gdVersion.empty()) {
        auto versionFile = getExternalDir() / "game_version.txt";

        auto writeResult = asp::fs::write(
            versionFile,
            std::string("43")
        );

        if (!writeResult) {
            log::warn(
                "Unable to write game_version.txt: {}",
                writeResult.unwrapErr()
            );
        }

        m_gdVersion = std::string(TARGET_GD_VERSION);
    }

    return m_gdVersion;
}

bool Loader::Impl::userTriedToLoadDLLs() const {
    return false;
}

bool Loader::Impl::supportsLaunchArguments() const {
    return true;
}

std::string Loader::Impl::getLaunchCommand() const {
    std::string launchArgs;

    JniMethodInfo t;

    if (JniHelper::getStaticMethodInfo(
        t,
        "com/geode/launcher/utils/GeodeUtils",
        "getLaunchArguments",
        "()Ljava/lang/String;"
    )) {
        jstring str = reinterpret_cast<jstring>(
            t.env->CallStaticObjectMethod(t.classID, t.methodID)
        );

        if (!t.env->ExceptionCheck() && str != nullptr) {
            launchArgs = JniHelper::jstring2string(str);
            t.env->DeleteLocalRef(str);
        } else {
            t.env->ExceptionClear();
        }

        t.env->DeleteLocalRef(t.classID);
    } else {
        auto vm = JniHelper::getJavaVM();
        JNIEnv* env = nullptr;

        if (vm->GetEnv(
            reinterpret_cast<void**>(&env),
            JNI_VERSION_1_6
        ) == JNI_OK) {
            env->ExceptionClear();
        }
    }

    return launchArgs;
}

bool Loader::Impl::isModVersionSupported(VersionInfo const& target) {
    return semverCompare(this->getVersion(), target);
}

bool Loader::Impl::isForwardCompatMode() {
    return false;
}
