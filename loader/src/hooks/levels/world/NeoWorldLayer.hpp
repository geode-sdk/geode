#pragma once

#include <Geode/Geode.hpp>

using namespace geode::prelude;

class NeoWorldLayer : public CCLayerColor {
protected:
    bool init() override;

public:
    static NeoWorldLayer* create();

    void onClose(CCObject* sender);
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override;
    void registerWithTouchDispatcher() override;
    void onSelectLevel(CCObject* sender);
};
