#include <Geode/Geode.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>

#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/BoomScrollLayer.hpp>
#include <Geode/binding/GJGameLevel.hpp>

using namespace geode::prelude;

class $modify(NeoLevelSelectLayer, LevelSelectLayer) {
    bool init(int pPage) {

        if (!LevelSelectLayer::init(pPage))
            return false;

        if (!m_scrollLayer ||
            !m_scrollLayer->m_dynamicObjects ||
            !m_scrollLayer->m_pages ||
            !m_scrollLayer->m_dots) {
            return true;
        }

        auto levels = m_scrollLayer->m_dynamicObjects;

        // Keep all original Geometry Dash levels.
        int officialCount = levels->count();

        // Insert Neo levels immediately after Dash.

       constexpr unsigned int DASH_INDEX = 22;
       unsigned int insertIndex = std::min(
         DASH_INDEX + 1,
         static_cast<unsigned int>(levels->count())
         );

          int addedCount = 0;
    
          for (int id = 6001; id <= 6012; ++id) {
        auto level = GameLevelManager::get()->getMainLevel(
        id, true
       );
              
          if (!level) {
           log::warn("Neo Levels: Could not create level {}", id);
          continue;
           }
              
        levels->insertObject(level, insertIndex++);
       ++addedCount;
      }

        // Rebuild the page dots.
        auto oldDots = CCArrayExt<CCSprite*>(
            m_scrollLayer->m_dots
        );

        for (auto dot : oldDots) {
            dot->removeFromParent();
        }

        m_scrollLayer->m_dots->removeAllObjects();

        auto batchNode = CCSpriteBatchNode::create(
            "smallDot.png",
            levels->count()
        );

        if (!batchNode)
            return true;

        m_scrollLayer->addChild(batchNode, 5);

        for (unsigned int i = 0; i < levels->count(); ++i) {
            auto sprite = CCSprite::create("smallDot.png");

            if (!sprite)
                continue;

            batchNode->addChild(sprite);
            m_scrollLayer->m_dots->addObject(sprite);
        }

        // Recalculate pages and dots.
        m_scrollLayer->updateDots(0.f);
        m_scrollLayer->updatePages();

        // Keep the selected page inside the available range.
        int count = levels->count();

        if (count > 0) {
            int page = ((pPage % count) + count) % count;

            m_scrollLayer->m_page = page;

            this->updatePageWithObject(
                m_scrollLayer->m_pages->objectAtIndex(page % 3),
                levels->objectAtIndex(page)
            );
        }

        m_scrollLayer->repositionPagesLooped();

        log::info(
            "Neo Levels: {} official + {} additional = {} total",
            officialCount,
            levels->count() - officialCount,
            levels->count()
        );

        return true;
    }
};
