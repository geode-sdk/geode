#include <Geode/modify/ChannelControl.hpp>
#include <Geode/modify/System.hpp>

using namespace geode::prelude;

// Workaround for a bug where FMOD::ChannelControl::setVolume is called with
//   uninitialized (invalid) channel pointers from FMODAudioEngine.
// This creates a very annoying crash during load in some cases.

auto g_systemInitialized = false;

struct FMODSystemFix : Modify<FMODSystemFix, FMOD::System> {
    FMOD_RESULT init(int maxChannels, FMOD_INITFLAGS flags, void* extraData) {
        g_systemInitialized = true;
        return FMOD::System::init(maxChannels, flags, extraData);
    }
};

struct FMODChannelControlFix : Modify<FMODChannelControlFix, FMOD::ChannelControl> {
    FMOD_RESULT setVolume(float volume) {
        if (!g_systemInitialized) {
            return FMOD_ERR_UNINITIALIZED;
        }

        return FMOD::ChannelControl::setVolume(volume);
    }
};
