#include <crashlog.hpp>
#include <crashy/module/MachOModule.hpp>

using namespace geode::prelude;
using namespace crashy;

struct JitlessCaveSymbolizer : crashy::Symbolizer {
    bool symbolize(CrashContext& ctx, StackFrame& frame) override {
        if (!frame.image) return false;

        auto base = frame.image->base;
        bool isGD = base.value == geode::base::get();
        if (!isGD) return false;

        RVA offset = frame.imageOffset();
        if (!this->initialize()) {
            return false;
        }

        if (m_caveRange.contains(offset)) {
            frame.description = "jitless code cave";
            return true;
        }

        return false;
    }

    int priority() const noexcept override {
        // this must run before the gd bindings symbolizer, otherwise it'll grab last function in the binary as the target symbol
        return crashy::Priority::Override;
    }

private:
    RVARange m_caveRange;
    bool m_initialized = false;

    bool initialize() {
        if (m_initialized) return true;

        auto module = getMachOModule(geode::base::get());
        if (!module) return false;

        auto section = module->getSectionByName("__custom");
        if (!section) return false;

        m_caveRange = section->range;
        m_initialized = true;
        return true;
    }
};

void crashlog::configurePlatformHandler(CrashHandler& h) {
    h.addSymbolizer(new JitlessCaveSymbolizer());
}

void crashlog::setupHandlerPostLoad() {}

asp::fs::Path crashlog::getCrashLogDirectory() {
    return dirs::getGeodeDir() / "crashlogs";
}
