#include "MusicVisualizerLayer.hpp"
#include <Geode/Bindings.hpp>

#include <algorithm>
#include <cmath>

MusicVisualizerLayer* MusicVisualizerLayer::create() {
    auto ret = new MusicVisualizerLayer();

    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool MusicVisualizerLayer::init() {
    if (!CCLayer::init())
        return false;

    this->setTouchEnabled(false);
    this->setMouseEnabled(false);

    if (!setupVisualizer())
        return false;

    this->scheduleUpdate();

    return true;
}

bool MusicVisualizerLayer::setupVisualizer() {
    auto winSize = CCDirector::sharedDirector()->getWinSize();

    m_totalWidth = std::min(320.f, winSize.width - 32.f);

    m_barWidth =
        (m_totalWidth - (BAR_COUNT - 1) * m_gap) / BAR_COUNT;

    if (m_barWidth <= 0.f)
        return false;

    for (int i = 0; i < BAR_COUNT; i++) {
        auto& bar = m_bars[i];

        float x = (winSize.width - m_totalWidth) / 2.f
            + i * (m_barWidth + m_gap);

        // Background track
        bar.background = CCLayerColor::create(
            { 50, 150, 220, 45 },
            m_barWidth,
            m_maxHeight
        );

        if (!bar.background)
            return false;

        bar.background->setAnchorPoint({ 0.f, 0.f });
        bar.background->setPosition({ x, 12.f });

        this->addChild(bar.background);

        // Main bar
        float gradient = static_cast<float>(i) / BAR_COUNT;

        GLubyte red = static_cast<GLubyte>(
            30.f + gradient * 20.f
        );

        GLubyte green = static_cast<GLubyte>(
            145.f + gradient * 85.f
        );

        GLubyte blue = 255;

        bar.foreground = CCLayerColor::create(
            { red, green, blue, 225 },
            m_barWidth,
            m_maxHeight
        );

        if (!bar.foreground)
            return false;

        bar.foreground->setAnchorPoint({ 0.f, 0.f });
        bar.foreground->setPosition({ x, 12.f });
        bar.foreground->setScaleY(0.06f);

        bar.phase = i * 0.47f;

        this->addChild(bar.foreground, 1);
    }

    return true;
}

void MusicVisualizerLayer::update(float dt) {
    if (dt <= 0.f)
        return;

    dt = std::min(dt, 0.05f);
    m_time += dt;

    auto engine = FMODAudioEngine::sharedEngine();

    if (!engine)
        return;

    // Enable metering only once.
    if (!m_meteringEnabled) {
        engine->enableMetering();
        m_meteringEnabled = true;
    }

    // Get current audio amplitude.
    float audio = engine->getMeteringValue();

    audio = std::clamp(audio, 0.f, 1.f);

    for (int i = 0; i < BAR_COUNT; i++) {
        auto& bar = m_bars[i];

        if (!bar.foreground)
            continue;

        // Simulated frequency distribution.
        float frequency = 0.35f +
            0.65f * (
                0.5f + 0.5f *
                std::sin(m_time * 3.2f + bar.phase)
            );

        float target = 2.f +
            audio * m_maxHeight * frequency;

        target = std::clamp(target, 2.f, m_maxHeight);

        // Smooth attack and release.
        float speed = target > bar.height ? 17.f : 7.f;

        float interpolation = 1.f - std::exp(-speed * dt);

        bar.height +=
            (target - bar.height) * interpolation;

        bar.foreground->setScaleY(
            bar.height / m_maxHeight
        );
    }
}
