#include <Geode/modify/PlayLayer.hpp>

#include "MusicVisualizerLayer.hpp"

using namespace geode::prelude;

namespace {
    constexpr int VISUALIZER_TAG = 0x4E454F;
}

class $modify(NeoPlayLayerMusicVisualizer, PlayLayer) {
    void update(float dt) {
        PlayLayer::update(dt);

        // Create only once per PlayLayer.
        if (!this->getChildByTag(VISUALIZER_TAG)) {
            auto visualizer = MusicVisualizerLayer::create();

            if (!visualizer)
                return;

            visualizer->setTag(VISUALIZER_TAG);

            this->addChild(visualizer, 1000);
        }
    }
};
