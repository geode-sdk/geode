#include <Geode/modify/PlayLayer.hpp>
#include <Geode/Bindings.hpp>
#include <Geode/Geode.hpp>

// Core :
#include "MusicVisualizerLayer.hpp"

using namespace geode::prelude;

namespace {
    constexpr int VISUALIZER_TAG = 0x4E454F;
}
// Iniciarlo
class $modify(NeoPlayLayerMusicVisualizer, PlayLayer) {
    void update(float dt) {
        PlayLayer::update(dt);

        auto engine = FMODAudioEngine::sharedEngine();
// Comprobar si Es Compatible la medida
        if (engine) {
            engine->enableMetering();
        }
// después 
        if (!this->getChildByTag(VISUALIZER_TAG)) {
            auto visualizer = MusicVisualizerLayer::create();
// si no :
            if (!visualizer)
                return;
// Return with
            visualizer->setTag(VISUALIZER_TAG);
            this->addChild(visualizer, 1000);
        }
    }
};
