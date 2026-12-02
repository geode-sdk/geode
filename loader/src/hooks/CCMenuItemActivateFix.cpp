#include <Geode/modify/CCMenuItem.hpp>
#include <Geode/modify/CCMenu.hpp>

using namespace geode::prelude;

class $modify(CCMenuItem) {
    void activate() {
        auto self = Ref(this);
        auto listener = Ref(m_pListener);
        CCMenuItem::activate();
    }
};

class $modify(CCMenu) {
    void ccTouchEnded(CCTouch* touch, CCEvent* event) {
        this->retain();
        CCMenu::ccTouchEnded(touch, event);
        this->release();
    }
};
