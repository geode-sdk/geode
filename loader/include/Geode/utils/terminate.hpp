#pragma once

#include "../DefaultInclude.hpp"
#include <Geode/utils/string.hpp>
#include <Geode/utils/ZStringView.hpp>
#include <crashy/CrashHandler.hpp>

namespace geode {
    class Mod;
    Mod* getMod();
}

namespace geode::utils {
    static constexpr size_t GEODE_TERMINATE_EXCEPTION_CODE = 0x4000;
    static constexpr size_t GEODE_UNREACHABLE_EXCEPTION_CODE = 0x4001;
    static constexpr size_t GEODE_ABORTED_EXCEPTION_CODE = 0x4002;

    static constexpr bool isGeodeExceptionCode(size_t code) {
        return GEODE_TERMINATE_EXCEPTION_CODE <= code && code <= GEODE_ABORTED_EXCEPTION_CODE;
    }

    namespace detail {
        // This needs to do stuff with `Mod*` which is not included in the file
        GEODE_DLL void logTerminationError(const char* reason, Mod* mod);

        // TODO (v7): unused
        #ifdef GEODE_IS_WINDOWS
        GEODE_DLL void handleDebuggerException(ZStringView reason, Mod* mod, size_t platformCode);
        #endif
    }

    template <class = void>
    [[noreturn]]
    void terminate(ZStringView reason, Mod* mod = getMod(), size_t platformCode = GEODE_TERMINATE_EXCEPTION_CODE) {
        detail::logTerminationError(reason.c_str(), mod);

        crashy::triggerCrash(crashy::UserException {
            .message = reason,
            .userData = mod,
            .code = (uint32_t)platformCode,
        });
    }

    template <class = void>
    [[noreturn]]
    void unreachable(ZStringView reason = "", Mod* mod = getMod()) {
        if (reason.empty()) {
            terminate("Unreachable code reached", mod, GEODE_UNREACHABLE_EXCEPTION_CODE);
        } else {
            terminate(reason, mod, GEODE_UNREACHABLE_EXCEPTION_CODE);
        }
    }
}
