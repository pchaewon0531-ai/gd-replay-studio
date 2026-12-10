#pragma once

#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <filesystem>
#include <vector>

class GJBaseGameLayer;

namespace replay {

class ReplayPopup : public geode::Popup {
public:
    static ReplayPopup* create(GJBaseGameLayer* gameLayer = nullptr);

protected:
    bool init(GJBaseGameLayer* gameLayer);
    void refreshUI();

    void onToggleRecord(cocos2d::CCObject*);
    void onTogglePlay(cocos2d::CCObject*);
    void onToggleFrameStep(cocos2d::CCObject*);
    void onCycleSpeed(cocos2d::CCObject*);
    void onSaveReplay(cocos2d::CCObject*);
    void onOpenFolder(cocos2d::CCObject*);
    void onLoadReplay(cocos2d::CCObject* sender);
    void onDeleteReplay(cocos2d::CCObject* sender);

private:
    GJBaseGameLayer* m_gameLayer = nullptr;
    cocos2d::CCLabelBMFont* m_statusLabel = nullptr;
    cocos2d::CCLabelBMFont* m_infoLabel = nullptr;
    CCMenuItemSpriteExtra* m_recordBtn = nullptr;
    CCMenuItemSpriteExtra* m_playBtn = nullptr;
    CCMenuItemSpriteExtra* m_stepBtn = nullptr;
    CCMenuItemSpriteExtra* m_speedBtn = nullptr;
    geode::ScrollLayer* m_scrollLayer = nullptr;
    std::vector<std::filesystem::path> m_listedPaths;
};

} // namespace replay
