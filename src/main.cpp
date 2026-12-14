#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/LevelPage.hpp>
#include <Geode/modify/BoomScrollLayer.hpp>
#include "ExtraLevelsPopup.hpp"

using namespace geode::prelude;

// Main levels: pages 1-22 are levels 1-22 ("The Dash" is #22). We slot one extra
// page in right after it, so it sits between The Dash and The Tower.
constexpr int EXTRA_PAGE_MARKER = 987654; // fake level ID used to mark our page
constexpr int DASH_INDEX = 21;            // index of level 22 in the page list

static bool isExtraMarker(CCObject* obj) {
    auto lvl = typeinfo_cast<GJGameLevel*>(obj);
    return lvl && lvl->m_levelID.value() == EXTRA_PAGE_MARKER;
}

// ---------------------------------------------------------------------------
// 1) Add one more "page" to the main levels carousel, after level 22.
// ---------------------------------------------------------------------------
class $modify(ExtraScrollLayer, BoomScrollLayer) {
    bool init(CCArray* pages, int offset, bool looped, CCArray* dynamicObjects, DynamicScrollDelegate* delegate) {
        if (dynamicObjects && dynamic_cast<LevelSelectLayer*>(delegate)
            && dynamicObjects->count() > DASH_INDEX + 1) {

            bool alreadyThere = false;
            for (auto obj : CCArrayExt<CCObject*>(dynamicObjects)) {
                if (isExtraMarker(obj)) { alreadyThere = true; break; }
            }
            auto dash = typeinfo_cast<GJGameLevel*>(dynamicObjects->objectAtIndex(DASH_INDEX));
            if (!alreadyThere && dash && dash->m_levelID.value() == 22) {
                int at = DASH_INDEX + 1;

                // first the "Extra lvls" manage page...
                auto marker = GJGameLevel::create();
                marker->m_levelID = EXTRA_PAGE_MARKER;
                dynamicObjects->insertObject(marker, at++);

                // ...then one real level page per downloaded extra level
                auto glm = GameLevelManager::get();
                for (int id : Mod::get()->getSavedValue<std::vector<int>>("extra-level-ids", {})) {
                    auto lvl = glm->getSavedLevel(id);
                    if (lvl && !std::string(lvl->m_levelString).empty()) {
                        dynamicObjects->insertObject(lvl, at++);
                    }
                }
                int added = at - (DASH_INDEX + 1);
                if (offset > DASH_INDEX) offset += added; // keep opening on the same page
            }
        }
        return BoomScrollLayer::init(pages, offset, looped, dynamicObjects, delegate);
    }
};

// ---------------------------------------------------------------------------
// 2) The carousel reuses a few LevelPage nodes. When one is told to show our
//    marker, swap its contents for the "Extra lvls" button; restore it otherwise.
// ---------------------------------------------------------------------------
class $modify(ExtraLevelPage, LevelPage) {
    struct Fields {
        CCNode* extra = nullptr;
        std::vector<Ref<CCNode>> hidden;
    };

    void onExtraLevels(CCObject*) {
        ExtraLevelsPopup::create()->show();
    }

    void showExtra() {
        auto f = m_fields.self();
        if (f->extra && f->extra->isVisible()) return;

        for (auto child : CCArrayExt<CCNode*>(this->getChildren())) {
            if (child == f->extra) continue;
            if (child->isVisible()) {
                child->setVisible(false);
                f->hidden.push_back(child);
            }
        }

        if (!f->extra) {
            auto winSize = CCDirector::get()->getWinSize();
            auto node = CCNode::create();

            auto title = CCLabelBMFont::create("Extra lvls", "goldFont.fnt");
            title->setScale(1.1f);
            title->setPosition({winSize.width / 2, winSize.height / 2 + 70.f});
            node->addChild(title);

            auto sub = CCLabelBMFont::create("Add online levels by ID", "bigFont.fnt");
            sub->setScale(0.45f);
            sub->setPosition({winSize.width / 2, winSize.height / 2 + 35.f});
            node->addChild(sub);

            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Manage", "goldFont.fnt", "GJ_button_01.png", 1.f),
                this, menu_selector(ExtraLevelPage::onExtraLevels)
            );
            auto menu = CCMenu::create();
            menu->addChild(btn);
            menu->setPosition({winSize.width / 2, winSize.height / 2 - 10.f});
            node->addChild(menu);

            this->addChild(node, 50);
            f->extra = node;
        }
        f->extra->setVisible(true);
    }

    void hideExtra() {
        auto f = m_fields.self();
        if (!f->extra || !f->extra->isVisible()) return;
        f->extra->setVisible(false);
        for (auto& child : f->hidden) child->setVisible(true);
        f->hidden.clear();
    }
};

class $modify(ExtraLevelSelectLayer, LevelSelectLayer) {
    void updatePageWithObject(CCObject* layer, CCObject* object) {
        auto page = typeinfo_cast<LevelPage*>(layer);
        if (isExtraMarker(object)) {
            if (page) static_cast<ExtraLevelPage*>(page)->showExtra();
            return; // don't let the game treat our marker as a real level
        }
        if (page) static_cast<ExtraLevelPage*>(page)->hideExtra();
        LevelSelectLayer::updatePageWithObject(layer, object);
    }
};

// ---------------------------------------------------------------------------
// 3) Optional: also keep a button on the main menu (off by default).
// ---------------------------------------------------------------------------
class $modify(ExtraMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        // Once per launch: re-download any extra level that is not cached yet,
        // so its page can show up in the main levels.
        static bool prefetched = false;
        if (!prefetched) {
            prefetched = true;
            auto glm = GameLevelManager::get();
            for (int id : Mod::get()->getSavedValue<std::vector<int>>("extra-level-ids", {})) {
                auto lvl = glm->getSavedLevel(id);
                if (!lvl || std::string(lvl->m_levelString).empty()) {
                    glm->downloadLevel(id, false, 0);
                }
            }
        }

        if (!Mod::get()->getSettingValue<bool>("main-menu-button")) return true;

        auto winSize = CCDirector::get()->getWinSize();
        auto spr = ButtonSprite::create("Extra lvls", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        spr->setScale(0.75f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ExtraMenuLayer::onExtraLevels));
        auto menu = CCMenu::create();
        menu->addChild(btn);
        menu->setPosition({70.f, winSize.height / 2 - 40.f});
        this->addChild(menu, 10);
        return true;
    }

    void onExtraLevels(CCObject*) {
        ExtraLevelsPopup::create()->show();
    }
};
