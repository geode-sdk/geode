#pragma once

#include <Geode/Loader.hpp>
#include <Geode/utils/StringBuffer.hpp>
#include <asp/fs/Path.hpp>
#include <string>
#include <crashy/CrashHandler.hpp>

/**
 * Platform-specific crashlog functions. Used by the loader
 */
namespace crashlog {
    using Buffer = geode::utils::StringBuffer<1>;

    /// Setup universal crash handler
    bool GEODE_DLL setupHandler();

    /// Configure crash handler with per-platform options
    void GEODE_DLL configurePlatformHandler(crashy::CrashHandler& handler);

    /// Setup post-launch things for the crash handler, called after all mods have been loaded already
    void GEODE_DLL setupHandlerPostLoad();

    /// Returns `true` if the previous launch of the game crashed
    bool GEODE_DLL didLastLaunchCrash();

    /// Returns the directory where crash logs are stored on this platform
    asp::fs::Path GEODE_DLL getCrashLogDirectory();

    /// Returns the path to the recently saved crashlog, or empty string if no crashlog was saved this session
    asp::fs::Path GEODE_DLL getSavedCrashLog();

    struct FunctionBinding {
        std::string name;
        uintptr_t offset;
    };

    void updateFunctionBindings();
    std::string_view GEODE_DLL lookupClosestFunction(uintptr_t& address);
    std::string_view GEODE_DLL lookupFunctionByOffset(uintptr_t address);
}

template <>
struct matjson::Serialize<crashlog::FunctionBinding> {
    static geode::Result<crashlog::FunctionBinding> fromJson(Value const& value) {
        return geode::Ok(crashlog::FunctionBinding{
            GEODE_UNWRAP(value[1].asString()),
            GEODE_UNWRAP(value[0].as<uintptr_t>())
        });
    }

    static Value toJson(crashlog::FunctionBinding const& binding) {
        auto arr = Value::array();
        arr.push(binding.offset);
        arr.push(binding.name);
        return arr;
    }
};