#include "ExtraLevelsPopup.hpp"

using namespace geode::prelude;

std::vector<int> ExtraLevelsPopup::loadIds() {
    return Mod::get()->getSavedValue<std::vector<int>>("extra-level-ids", {});
}

void ExtraLevelsPopup::saveIds(std::vector<int> const& ids) {
    Mod::get()->setSavedValue("extra-level-ids", ids);
}

ExtraLevelsPopup* ExtraLevelsPopup::create() {
    auto ret = new ExtraLevelsPopup();
    if (ret->initPopup()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

ExtraLevelsPopup::~ExtraLevelsPopup() {
    auto glm = GameLevelManager::get();
    if (glm->m_levelDownloadDelegate == this) {
        glm->m_levelDownloadDelegate = nullptr;
    }
}

bool ExtraLevelsPopup::initPopup() {
    if (!Popup::init(360.f, 250.f)) return false;
    this->setTitle("Extra lvls");

    auto size = m_mainLayer->getContentSize();

    // ID input + Add button
    m_input = TextInput::create(160.f, "Level ID", "bigFont.fnt");
    m_input->setFilter("0123456789");
    m_input->setMaxCharCount(10);
    m_input->setPosition({size.width / 2 - 40.f, size.height - 50.f});
    m_mainLayer->addChild(m_input);

    auto addBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Add", "goldFont.fnt", "GJ_button_01.png", 0.7f),
        this, menu_selector(ExtraLevelsPopup::onAdd)
    );
    addBtn->setPosition({size.width / 2 + 90.f, size.height - 50.f});
    m_buttonMenu->addChild(addBtn);

    // list background
    auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
    bg->setColor({0, 0, 0});
    bg->setOpacity(90);
    bg->setContentSize({320.f, 150.f});
    bg->setPosition({size.width / 2, 80.f});
    m_mainLayer->addChild(bg);

    m_scroll = ScrollLayer::create({310.f, 140.f});
    m_scroll->setPosition({size.width / 2 - 155.f, 10.f + 5.f});
    m_mainLayer->addChild(m_scroll);

    this->refreshList();
    return true;
}

void ExtraLevelsPopup::refreshList() {
    auto content = m_scroll->m_contentLayer;
    content->removeAllChildren();

    auto ids = loadIds();
    float const rowH = 34.f;
    float const w = 310.f;
    float h = std::max(140.f, rowH * ids.size());
    content->setContentSize({w, h});

    if (ids.empty()) {
        auto lbl = CCLabelBMFont::create("No extra levels yet.\nAdd an ID above!", "bigFont.fnt");
        lbl->setScale(0.4f);
        lbl->setAlignment(kCCTextAlignmentCenter);
        lbl->setPosition({w / 2, h / 2});
        content->addChild(lbl);
    }

    for (size_t i = 0; i < ids.size(); ++i) {
        int id = ids[i];
        float y = h - rowH * (i + 0.5f);

        auto row = CCLayerColor::create({0, 0, 0, 60}, w - 6.f, rowH - 4.f);
        row->setPosition({3.f, y - (rowH - 4.f) / 2});
        content->addChild(row);

        // name if the level was downloaded before, else just the ID
        std::string name = fmt::format("ID {}", id);
        if (auto lvl = GameLevelManager::get()->getSavedLevel(id)) {
            name = fmt::format("{}  (#{})", std::string(lvl->m_levelName), id);
        }
        auto lbl = CCLabelBMFont::create(name.c_str(), "bigFont.fnt");
        lbl->limitLabelWidth(180.f, 0.5f, 0.2f);
        lbl->setAnchorPoint({0.f, 0.5f});
        lbl->setPosition({14.f, y});
        content->addChild(lbl);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->setContentSize({w, h});
        content->addChild(menu);

        auto play = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png"),
            this, menu_selector(ExtraLevelsPopup::onPlay)
        );
        play->setTag(id);
        play->getNormalImage()->setScale(0.45f);
        play->setContentSize({28.f, 28.f});
        play->getNormalImage()->setPosition(play->getContentSize() / 2);
        play->setPosition({w - 60.f, y});
        menu->addChild(play);

        auto del = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_trashBtn_001.png"),
            this, menu_selector(ExtraLevelsPopup::onRemove)
        );
        del->setTag(id);
        del->setPosition({w - 24.f, y});
        menu->addChild(del);
    }

    m_scroll->m_contentLayer->setPositionY(140.f - h);
}

void ExtraLevelsPopup::onAdd(CCObject*) {
    auto str = m_input->getString();
    if (str.empty()) {
        return FLAlertLayer::create("Extra lvls", "Type a level ID first.", "OK")->show();
    }
    int id = numFromString<int>(str).unwrapOr(0);
    if (id <= 0) {
        return FLAlertLayer::create("Extra lvls", "That is not a valid level ID.", "OK")->show();
    }
    auto ids = loadIds();
    if (std::find(ids.begin(), ids.end(), id) != ids.end()) {
        return FLAlertLayer::create("Extra lvls", "That level is already in your list.", "OK")->show();
    }
    // Download first; it is only added to the list once it downloads fine.
    m_pendingId = id;
    m_addWhenDone = true;
    m_openWhenDone = false;
    auto glm = GameLevelManager::get();
    glm->m_levelDownloadDelegate = this;
    glm->downloadLevel(id, false, 0);
    Notification::create("Downloading level...", NotificationIcon::Loading, 1.f)->show();
}

void ExtraLevelsPopup::onRemove(CCObject* sender) {
    int id = static_cast<CCNode*>(sender)->getTag();
    auto ids = loadIds();
    ids.erase(std::remove(ids.begin(), ids.end(), id), ids.end());
    saveIds(ids);
    this->refreshList();
}

void ExtraLevelsPopup::onPlay(CCObject* sender) {
    int id = static_cast<CCNode*>(sender)->getTag();
    auto glm = GameLevelManager::get();

    // Use the cached copy when we have it, otherwise download it first.
    if (auto lvl = glm->getSavedLevel(id); lvl && !std::string(lvl->m_levelString).empty()) {
        return this->openLevel(lvl);
    }
    m_pendingId = id;
    m_openWhenDone = true;
    glm->m_levelDownloadDelegate = this;
    glm->downloadLevel(id, false, 0);
    Notification::create("Downloading level...", NotificationIcon::Loading, 1.f)->show();
}

void ExtraLevelsPopup::levelDownloadFinished(GJGameLevel* level) {
    if (!level || level->m_levelID.value() != m_pendingId) return;

    if (m_addWhenDone) {
        m_addWhenDone = false;
        auto ids = loadIds();
        if (std::find(ids.begin(), ids.end(), m_pendingId) == ids.end()) {
            ids.push_back(m_pendingId);
            saveIds(ids);
        }
        m_input->setString("");
        this->refreshList();
        Notification::create(
            fmt::format("Added {}! Reopen the main levels to see it.", std::string(level->m_levelName)),
            NotificationIcon::Success
        )->show();
    }
    if (m_openWhenDone) {
        m_openWhenDone = false;
        this->refreshList();
        this->openLevel(level);
    }
}

void ExtraLevelsPopup::levelDownloadFailed(int) {
    m_openWhenDone = false;
    m_addWhenDone = false;
    FLAlertLayer::create("Extra lvls", "Could not download that level. Check the ID and your connection.", "OK")->show();
}

void ExtraLevelsPopup::openLevel(GJGameLevel* level) {
    auto scene = LevelInfoLayer::scene(level, false);
    CCDirector::get()->pushScene(CCTransitionFade::create(0.5f, scene));
}
