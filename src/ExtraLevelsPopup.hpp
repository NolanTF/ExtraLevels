#pragma once
#include <Geode/Geode.hpp>
#include <Geode/binding/LevelDownloadDelegate.hpp>

class ExtraLevelsPopup : public geode::Popup, public LevelDownloadDelegate {
protected:
    geode::TextInput* m_input = nullptr;
    geode::ScrollLayer* m_scroll = nullptr;
    int m_pendingId = 0;
    bool m_openWhenDone = false;
    bool m_addWhenDone = false;

    bool initPopup();
    void refreshList();
    void onAdd(cocos2d::CCObject*);
    void onPlay(cocos2d::CCObject*);
    void onRemove(cocos2d::CCObject*);
    void openLevel(GJGameLevel* level);

    void levelDownloadFinished(GJGameLevel* level) override;
    void levelDownloadFailed(int id) override;

    static std::vector<int> loadIds();
    static void saveIds(std::vector<int> const& ids);

public:
    static ExtraLevelsPopup* create();
    ~ExtraLevelsPopup() override;
};
