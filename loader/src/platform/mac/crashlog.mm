#include <crashlog.hpp>

using namespace geode::prelude;
using namespace crashy;

void crashlog::configurePlatformHandler(CrashHandler& h) {}

void crashlog::setupHandlerPostLoad() {}

asp::fs::Path crashlog::getCrashLogDirectory() {
    return dirs::getGeodeDir() / "crashlogs";
}
