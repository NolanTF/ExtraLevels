#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include "ExtraLevelsPopup.hpp"

using namespace geode::prelude;

// Adds the "Extra lvls" button to any layer, on the left edge.
static void addExtraButton(CCLayer* layer, CCObject* target, SEL_MenuHandler handler) {
    auto winSize = CCDirector::get()->getWinSize();
    auto spr = ButtonSprite::create("Extra lvls", "goldFont.fnt", "GJ_button_01.png", 0.8f);
    spr->setScale(0.75f);
    auto btn = CCMenuItemSpriteExtra::create(spr, target, handler);
    btn->setID("extra-levels-button"_spr);

    auto menu = CCMenu::create();
    menu->setID("extra-levels-menu"_spr);
    menu->addChild(btn);
    menu->setPosition({70.f, winSize.height / 2});
    layer->addChild(menu, 10);
}

class $modify(ExtraMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        addExtraButton(this, this, menu_selector(ExtraMenuLayer::onExtraLevels));
        return true;
    }

    void onExtraLevels(CCObject*) {
        ExtraLevelsPopup::create()->show();
    }
};

class $modify(ExtraLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        addExtraButton(this, this, menu_selector(ExtraLevelSelectLayer::onExtraLevels));
        return true;
    }

    void onExtraLevels(CCObject*) {
        ExtraLevelsPopup::create()->show();
    }
};
