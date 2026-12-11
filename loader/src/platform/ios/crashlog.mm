#include <crashlog.hpp>
#include <mach-o/loader.h>

using namespace geode::prelude;
using namespace crashy;

struct JitlessCaveSymbolizer : crashy::Symbolizer {
    bool symbolize(CrashContext& ctx, StackFrame& frame) override {
        if (!frame.image) return false;

        auto base = frame.image->base;
        bool isGD = base.value == geode::base::get();
        if (!isGD) return false;

        RVA offset = frame.imageOffset();
        this->initialize();

        for (auto& range : m_caveRanges) {
            if (range.contains(offset)) {
                frame.description = "jitless code cave";
                return true;
            }
        }

        return false;
    }

    int priority() const noexcept override {
        // this must run before the gd bindings symbolizer, otherwise it'll grab last function in the binary as the target symbol
        return crashy::Priority::Override;
    }

private:
    std::vector<RVARange> m_caveRanges;
    bool m_initialized = false;

    void initialize() {
        if (m_initialized) return;

        Address addr = geode::base::get();
        auto header = addr.ptr<const mach_header_64>();

        uintptr_t textVMAddr = 0;
        std::vector<AddressRange> sections;

        auto cmd = reinterpret_cast<const load_command*>(header + 1);
        for (uint32_t i = 0; i < header->ncmds; i++) {
            if (cmd->cmd == LC_SEGMENT_64) {
                auto seg = reinterpret_cast<const segment_command_64*>(cmd);
                if (strcmp(seg->segname, SEG_TEXT) == 0) {
                    textVMAddr = seg->vmaddr;
                }

                auto sects = reinterpret_cast<const section_64*>(seg + 1);
                for (uint32_t j = 0; j < seg->nsects; j++) {
                    auto& sect = sects[j];
                    std::string_view sname{sect.sectname, strnlen(sect.sectname, sizeof(sect.sectname))};
                    if (sname == "__custom") {
                        sections.push_back(AddressRange(sect.addr, sect.size));
                    }
                }
            }

            cmd = reinterpret_cast<const load_command*>(reinterpret_cast<const char*>(cmd) + cmd->cmdsize);
        }

        for (auto& range : sections) {
            m_caveRanges.push_back(RVARange{
                RVA(range.low.value - textVMAddr),
                RVA(range.high.value - textVMAddr),
            });
        }

        m_initialized = true;
    }
};

void crashlog::configurePlatformHandler(CrashHandler& h) {
    h.addSymbolizer(new JitlessCaveSymbolizer());
}

void crashlog::setupHandlerPostLoad() {}

asp::fs::Path crashlog::getCrashLogDirectory() {
    return dirs::getGeodeDir() / "crashlogs";
}
