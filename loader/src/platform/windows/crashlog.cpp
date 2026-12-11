#define WIN32_LEAN_AND_MEAN

#include <Geode/DefaultInclude.hpp>

#include <crashlog.hpp>
#include <asp/fs/fs.hpp>
#include <crashy/Report.hpp>
#include <Windows.h>

using namespace geode::prelude;
using namespace crashy;

PVOID GeodeFunctionTableAccess64(HANDLE hProcess, DWORD64 AddrBase);

// defined in crashlogWindow.cpp
extern bool showCustomCrashlogWindow(std::string_view text, asp::fs::PathView crashlogPath);

struct WindowSink : crashy::Sink {
    void process(crashy::CrashReport& report) override {
        auto text = report.toString();

        if (!showCustomCrashlogWindow(text, crashlog::getSavedCrashLog())) {
            // if the window fails to show, we show a message box instead
            MessageBoxW(nullptr, utils::string::utf8ToWide(text).c_str(), L"Geometry Dash Crashed", MB_ICONERROR);
        }
    }

    int priority() const noexcept override {
        // we want the window shown as the very last thing
        return crashy::Priority::Lowest;
    }
};

struct UnwindHook : crashy::WindowsUnwindHook {
    void* entry(crashy::Address address) {
        auto process = GetCurrentProcess();
        return GeodeFunctionTableAccess64(process, address);
    }

    crashy::Address imageBase(crashy::Address address) {
        return address.value & ~0xffffull;
    }
};

void crashlog::configurePlatformHandler(CrashHandler& h) {
    h.addSink(new WindowSink());
    h.addUnwindHook(new UnwindHook());
}

void crashlog::setupHandlerPostLoad() {
    auto h = crashy::CrashHandler::get();

    for (auto& mod : Loader::get()->getAllMods()) {
        h->addSymbolSearchPath(mod->getTempDir());
    }
}

asp::fs::Path crashlog::getCrashLogDirectory() {
    return dirs::getGeodeDir() / "crashlogs";
}
