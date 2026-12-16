#include <Geode/modify/PlayLayer.hpp>
#include <Geode/Bindings.hpp>
#include <Geode/Geode.hpp>

// Core
#include "MusicVisualizerLayer.hpp"

using namespace geode::prelude;

namespace {
    constexpr int VISUALIZER_TAG = 0x4E454F;
}

class $modify(NeoPlayLayerMusicVisualizer, PlayLayer) {

    void update(float dt) {
        PlayLayer::update(dt);

        auto engine = FMODAudioEngine::sharedEngine();

        if (!engine)
            return;

        // Create visualizer only once.
        if (!this->getChildByTag(VISUALIZER_TAG)) {

            // Enable audio metering.
            engine->enableMetering();

            auto visualizer = MusicVisualizerLayer::create();

            if (!visualizer)
                return;

            visualizer->setTag(VISUALIZER_TAG);

            this->addChild(visualizer, 1000);
        }
    }
};
