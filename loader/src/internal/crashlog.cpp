#include "crashlog.hpp"
#include "about.hpp"
#include <Geode/Utils.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/terminate.hpp>
#include <asp/time/SystemTime.hpp>
#include <crashy/Report.hpp>
#include <crashy/builtin/FunctionStartHelper.hpp>
#include <crashy/builtin/FileSinkExt.hpp>

using namespace geode::prelude;
using namespace crashy;

static FileSinkExt* g_fileSink = nullptr;

void crashlog::updateFunctionBindings() {
    constexpr uint64_t UPDATE_INTERVAL = 24 * 60 * 60; // one day
    if (Mod::get()->getSavedValue<uint64_t>("bindings-update-time") + UPDATE_INTERVAL > std::time(nullptr)) {
        return;
    }

    async::spawn(
        web::WebRequest().get(
            "https://prevter.github.io/bindings-meta/CodegenData-"
            GEODE_GD_VERSION_STRING "-"
            GEODE_WINDOWS("Win64") GEODE_INTEL_MAC("Intel") GEODE_ARM_MAC("Arm") GEODE_IOS("iOS")
            ".json"
        ),
        [](web::WebResponse res) {
            if (!res.ok()) return;

            (void) res.into(dirs::getGeodeSaveDir() / "bindings.json");
            Mod::get()->setSavedValue<uint64_t>("bindings-update-time", std::time(nullptr));
        }
    );
}

static std::vector<crashlog::FunctionBinding> const& getBindings() {
    static auto bindings = file::readFromJson<std::vector<crashlog::FunctionBinding>>(
        dirs::getGeodeSaveDir() / "bindings.json"
    ).unwrapOrDefault();
    return bindings;
}

std::string_view crashlog::lookupClosestFunction(uintptr_t& address) {
    auto& bindings = getBindings();
    if (bindings.empty()) { return {}; }

    auto it = std::lower_bound(
        bindings.begin(), bindings.end(), address,
        [](FunctionBinding const& a, uintptr_t b) { return a.offset < b; }
    );

    if (it == bindings.end() || it->offset > address) {
        if (it == bindings.begin()) return {};
        --it;
    }

    address -= it->offset;
    return it->name;
}

std::string_view crashlog::lookupFunctionByOffset(uintptr_t address) {
    auto& bindings = getBindings();
    if (bindings.empty()) { return {}; }

    auto it = std::lower_bound(
        bindings.begin(), bindings.end(), address,
        [](FunctionBinding const& a, uintptr_t b) { return a.offset < b; }
    );

    if (it != bindings.end() && it->offset == address) {
        return it->name;
    }

    return {};
}

struct TulipSymbolizer : crashy::Symbolizer {
    bool symbolize(crashy::CrashContext& ctx, crashy::StackFrame& frame) override {
        auto tinfo = tulip::hook::getFunctionInformation(frame.address.ptr());
        if (!tinfo) return false;

        std::string_view description;
        using enum tulip::hook::FunctionInformationReturn::Type;
        switch (tinfo->type) {
            case Handler: description = "hook handler"; break;
            case Relocated: description = "relocated function"; break;
            case Trampoline: description = "trampoline"; break;
            case Intervener: description = "intervener"; break;
            default: description = "unknown tulip function"; break;
        }

        frame.description = description;

        return true;
    }
};

struct GeodeInfoProvider : crashy::InfoProvider {
    void provide(crashy::CrashContext& ctx, crashy::ReportBuilder& report) override {
        StringBuffer<> prelude;
        prelude.appendLine("{}", ctx.crashTime.toString(true));
        prelude.appendLine("Whoopsies! An unhandled exception has occurred.");
        // TODO: It appears that the crash occurred while executing code from the "dankmeme.globed2" mod. Please submit this crash report to its developers (dankmeme) for assistance.
        report.setPrelude(prelude.str());

        // build the Geode information section
        auto mods = Loader::get()->getAllMods();
        StringBuffer<> body;
        body.appendLine("Loader Version: {}", Loader::get()->getVersion().toVString());
        body.appendLine("Geometry Dash Version: {}", Loader::get()->getGameVersion());
        body.appendLine("Platform: {}", platform::getString());
        body.appendLine("Loader Commit: {}", about::getLoaderCommitHash());
        body.appendLine("Bindings Commit: {}", about::getBindingsCommitHash());
        body.appendLine("Installed mods: {}", mods.size());
        body.appendLine("Failed to load: {}", Loader::get()->getLoadProblems().size());
        report.addSection(-100, "Geode Information", body.str());

        // installed mods section
        report.addSection(1000, "Installed Mods", getInstalledModsStr(mods));
    }

    std::string getInstalledModsStr(std::vector<Mod*>& mods) {
        StringBuffer<> stream;
        if (mods.empty()) {
            stream.append("<None>\n");
            return stream.str();
        }

        std::sort(mods.begin(), mods.end(), [](Mod* a, Mod* b) {
            auto const s1 = a->getID();
            auto const s2 = b->getID();
            return std::lexicographical_compare(s1.begin(), s1.end(), s2.begin(), s2.end(), [](auto a, auto b) {
                return std::tolower(a) < std::tolower(b);
            });
        });
        using namespace std::string_view_literals;
        for (auto& mod : mods) {
            stream.append("{} | [{}] {}\n",
                mod->isCurrentlyLoading() ? "o"sv :
                mod->isLoaded() ? "x"sv :
                mod->targetsOutdatedVersion() ? "*"sv : // thank you very much for this bug report
                mod->failedToLoad() ? "!"sv : // thank you for this bug report
                mod->shouldLoad() ? "~"sv :
                " "sv,
                mod->getVersion().toVString(), mod->getID()
            );
        }
        return stream.str();
    }
};

/// Symbolizer that searches for the start of the function and applies binding names if available
struct GDBindingsSymbolizer : crashy::FunctionStartHelper {
    bool symbolizeWithin(CrashContext& ctx, StackFrame& frame, FoundFunctionStart& start) override {
        if (!frame.symbol.empty()) {
            // already symbolized
            return false;
        }

        auto base = frame.image->base;
        auto startImageOffset = start.start.distance(base);
        bool isGD = base.value == geode::base::get();
        if (!isGD) return false;

        if (!start.symbol.empty()) {
            // rob symbol real?
            frame.symbol = start.symbol;
        } else {
            auto funcName = crashlog::lookupFunctionByOffset(frame.image->relative(start.start));
            if (funcName.empty()) {
                frame.symbol = fmt::format("sub_{:x}", startImageOffset);
            } else {
                frame.symbol = funcName;
            }
        }
        frame.offset = start.offset;
        return true;
    }
};

// Fallback symbolizer for when function start couldn't be found (some leaf funcs)
// TODO: test if this is any useful
struct GDClosestBindingsSymbolizer : crashy::Symbolizer {
    bool symbolize(CrashContext& ctx, StackFrame& frame) override {
        if (!frame.symbol.empty()) {
            // already symbolized
            return false;
        }

        auto base = frame.image->base;
        bool isGD = base.value == geode::base::get();
        if (!isGD) return false;

        uintptr_t offset = frame.imageOffset();
        auto funcName = crashlog::lookupClosestFunction(offset);
        if (funcName.empty()) {
            return false;
        }

        frame.symbol = funcName;
        frame.offset = offset;
        return true;
    }

    // less priority
    int priority() const noexcept {
        return crashy::Priority::Lowest;
    }
};

static std::string makeFaultyModString(Mod* mod) {
    if (!mod) return "Faulty Mod: <Unknown>";

    return fmt::format("Faulty Mod: {} {} ({})", mod->getName(), mod->getVersion().toVString(), mod->getID());
};

struct TerminateClassifier : crashy::ExceptionClassifier {
    bool classify(CrashContext& ctx, ExceptionInfo& info) override {
        if (info.kind != ExceptionKind::User || !isGeodeExceptionCode(info.nativeCode)) {
            return false;
        }

        Mod* mod = reinterpret_cast<Mod*>(info.userData);

        auto msg = fmt::format(
            "A mod has deliberately asked the game to crash.\n"
            "Reason: {}\n{}\n",
            ctx.exceptionDescription,
            makeFaultyModString(mod)
        );
        ctx.exceptionDescription = std::move(msg);

        return true;
    }
};

bool crashlog::setupHandler() {
    g_fileSink = new FileSinkExt(crashlog::getCrashLogDirectory());

    auto handler = CrashHandler::create();
    if (auto err = handler->install().err()) {
        log::error("Failed to install crash handler: {}", *err);
        return false;
    }

    handler->addSymbolizer(new TulipSymbolizer());
    handler->addInfoProvider(new GeodeInfoProvider());
    handler->addSymbolizer(new GDBindingsSymbolizer());
    handler->addSymbolizer(new GDClosestBindingsSymbolizer());
    handler->addExceptionClassifier(new TerminateClassifier());
    handler->addSink(g_fileSink);

    crashlog::configurePlatformHandler(*handler);

    // catch stack overflows on main thread
    if (auto err = handler->enableStackOverflowGuard().err()) {
        log::error("Failed to enable stack overflow guard: {}", *err);
    }

    return true;
}

bool crashlog::didLastLaunchCrash() {
    return g_fileSink->getLastCrashed();
}

asp::fs::Path crashlog::getSavedCrashLog() {
    return g_fileSink->savedReportPath();
}
