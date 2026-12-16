#pragma once

#include <Geode/Geode.hpp>
#include <Geode/binding/FMODAudioEngine.hpp>
#include <array>

using namespace geode::prelude;

class MusicVisualizerLayer : public CCLayer {
protected:
    static constexpr int BAR_COUNT = 32;

    struct VisualBar {
        CCLayerColor* background = nullptr;
        CCLayerColor* foreground = nullptr;
        float height = 2.f;
        float phase = 0.f;
    };

    std::array<VisualBar, BAR_COUNT> m_bars;

    float m_time = 0.f;
    float m_barWidth = 0.f;
    float m_totalWidth = 0.f;
    float m_maxHeight = 34.f;
    float m_gap = 2.f;

    bool setupVisualizer();

public:
    static MusicVisualizerLayer* create();
    bool m_meteringEnabled = false;
    bool init() override;
    void update(float dt) override;
};
