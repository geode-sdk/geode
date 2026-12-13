#include <crashlog.hpp>

using namespace geode::prelude;
using namespace crashy;

struct UnwindHook : public AndroidUnwindHook {
    bool unwind(AndroidUnwinderContext& ctx) override {
        // check if it's a tulip function
        auto tinfo = tulip::hook::getFunctionInformation((void*)ctx.getPC());
        if (!tinfo) {
            return false;
        }

        auto sp = ctx.getSP();

#ifdef GEODE_IS_ANDROID64
        // Compute CFA
        uint64_t cfa = sp + 0xc0;

        // Read saved registers from stack

        // X29
        auto new_fp = ctx.readPtr(cfa - 16);
        // X30
        auto new_pc = ctx.readPtr(cfa - 8);

        if (!new_fp || !new_pc) return false;

        // Apply unwind
        ctx.setSP(cfa);
        ctx.setPC(*new_pc);
        ctx.setReg(29, *new_fp);
#else
        uint32_t cfa = sp + 0x80;

        auto new_fp = ctx.readPtr(cfa - 8);
        auto new_pc = ctx.readPtr(cfa - 4);
        if (!new_fp || !new_pc) return false;

        // Apply unwind
        ctx.setSP(cfa);
        ctx.setPC(*new_pc);
        ctx.setReg(11, *new_fp);
#endif

        return true;
    }
};

void crashlog::configurePlatformHandler(CrashHandler& h) {
    h.addUnwindHook(new UnwindHook());
}

void crashlog::setupHandlerPostLoad() {}

asp::fs::Path crashlog::getCrashLogDirectory() {
    return dirs::getGeodeDir() / "crashlogs";
}
