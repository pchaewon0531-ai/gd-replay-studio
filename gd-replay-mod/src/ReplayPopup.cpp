#include "ReplayPopup.hpp"
#include "ReplayManager.hpp"
#include <Geode/Geode.hpp>
#include <Geode/utils/file.hpp>

using namespace geode::prelude;

namespace replay {

ReplayPopup* ReplayPopup::create(GJBaseGameLayer* gameLayer) {
    auto ret = new ReplayPopup();
    if (ret && ret->init(gameLayer)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool ReplayPopup::init(GJBaseGameLayer* gameLayer) {
    if (!Popup::init(420.f, 290.f)) {
        return false;
    }
    m_gameLayer = gameLayer;
    this->setTitle("GD Replay Studio");

    auto winSize = m_mainLayer->getContentSize();

    // Top status card
    auto statusCard = CCScale9Sprite::create("square02_001.png");
    statusCard->setContentSize({ 388.f, 44.f });
    statusCard->setOpacity(110);
    statusCard->setPosition({ winSize.width / 2.f, winSize.height - 56.f });
    m_mainLayer->addChild(statusCard);

    m_statusLabel = CCLabelBMFont::create("IDLE", "goldFont.fnt");
    m_statusLabel->setScale(0.55f);
    m_statusLabel->setPosition({ winSize.width / 2.f, winSize.height - 47.f });
    m_mainLayer->addChild(m_statusLabel);

    m_infoLabel = CCLabelBMFont::create("Inputs: 0 | Tick: 0 | 0.00s", "chatFont.fnt");
    m_infoLabel->setScale(0.62f);
    m_infoLabel->setColor({ 190, 215, 255 });
    m_infoLabel->setPosition({ winSize.width / 2.f, winSize.height - 65.f });
    m_mainLayer->addChild(m_infoLabel);

    // Action toolbar (5 buttons)
    auto btnMenu = CCMenu::create();
    btnMenu->setPosition({ winSize.width / 2.f, winSize.height - 98.f });
    m_mainLayer->addChild(btnMenu);

    auto recSpr = ButtonSprite::create("Record", "goldFont.fnt", "GJ_button_06.png", 0.6f);
    recSpr->setScale(0.56f);
    m_recordBtn = CCMenuItemSpriteExtra::create(recSpr, this, menu_selector(ReplayPopup::onToggleRecord));
    m_recordBtn->setPosition({ -160.f, 0.f });
    btnMenu->addChild(m_recordBtn);

    auto playSpr = ButtonSprite::create("Replay", "goldFont.fnt", "GJ_button_01.png", 0.6f);
    playSpr->setScale(0.56f);
    m_playBtn = CCMenuItemSpriteExtra::create(playSpr, this, menu_selector(ReplayPopup::onTogglePlay));
    m_playBtn->setPosition({ -96.f, 0.f });
    btnMenu->addChild(m_playBtn);

    auto stepSpr = ButtonSprite::create("Freeze", "goldFont.fnt", "GJ_button_04.png", 0.6f);
    stepSpr->setScale(0.56f);
    m_stepBtn = CCMenuItemSpriteExtra::create(stepSpr, this, menu_selector(ReplayPopup::onToggleFrameStep));
    m_stepBtn->setPosition({ -32.f, 0.f });
    btnMenu->addChild(m_stepBtn);

    auto speedSpr = ButtonSprite::create("1.0x", "goldFont.fnt", "GJ_button_03.png", 0.6f);
    speedSpr->setScale(0.56f);
    m_speedBtn = CCMenuItemSpriteExtra::create(speedSpr, this, menu_selector(ReplayPopup::onCycleSpeed));
    m_speedBtn->setPosition({ 32.f, 0.f });
    btnMenu->addChild(m_speedBtn);

    auto saveSpr = ButtonSprite::create("Save", "goldFont.fnt", "GJ_button_02.png", 0.6f);
    saveSpr->setScale(0.56f);
    auto saveBtn = CCMenuItemSpriteExtra::create(saveSpr, this, menu_selector(ReplayPopup::onSaveReplay));
    saveBtn->setPosition({ 96.f, 0.f });
    btnMenu->addChild(saveBtn);

    auto folderSpr = ButtonSprite::create("Folder", "goldFont.fnt", "GJ_button_05.png", 0.6f);
    folderSpr->setScale(0.56f);
    auto folderBtn = CCMenuItemSpriteExtra::create(folderSpr, this, menu_selector(ReplayPopup::onOpenFolder));
    folderBtn->setPosition({ 160.f, 0.f });
    btnMenu->addChild(folderBtn);

    // Saved replays list container
    auto listTitle = CCLabelBMFont::create("Saved Replays", "goldFont.fnt");
    listTitle->setScale(0.42f);
    listTitle->setAnchorPoint({ 0.f, 0.5f });
    listTitle->setPosition({ 18.f, winSize.height - 125.f });
    m_mainLayer->addChild(listTitle);

    auto listBg = CCScale9Sprite::create("square02_001.png");
    listBg->setContentSize({ 388.f, 126.f });
    listBg->setOpacity(95);
    listBg->setPosition({ winSize.width / 2.f, 94.f });
    m_mainLayer->addChild(listBg);

    m_scrollLayer = ScrollLayer::create({ 380.f, 118.f });
    m_scrollLayer->setPosition({ winSize.width / 2.f - 190.f, 35.f });
    m_mainLayer->addChild(m_scrollLayer);

    // Footer hotkeys hint
    auto footerLabel = CCLabelBMFont::create(
        "F9: Menu  |  F10: Rec  |  F11: Play  |  F7: Freeze  |  F8: +1 Frame",
        "chatFont.fnt"
    );
    footerLabel->setScale(0.55f);
    footerLabel->setColor({ 170, 185, 215 });
    footerLabel->setPosition({ winSize.width / 2.f, 18.f });
    m_mainLayer->addChild(footerLabel);

    this->refreshUI();
    return true;
}

void ReplayPopup::refreshUI() {
    auto& mgr = ReplayManager::get();
    auto mode = mgr.getMode();
    bool frozen = mgr.isFrameStepPaused();

    std::string modeStr = "IDLE";
    ccColor3B modeColor = { 210, 215, 225 };
    if (mode == ReplayMode::Recording) {
        modeStr = "RECORDING";
        modeColor = { 255, 100, 100 };
    } else if (mode == ReplayMode::Playing) {
        modeStr = "PLAYING";
        modeColor = { 90, 255, 150 };
    }
    if (frozen) {
        modeStr += "  [FRAME FROZEN]";
        if (mode == ReplayMode::Idle) {
            modeColor = { 100, 225, 255 };
        }
    }
    m_statusLabel->setString(modeStr.c_str());
    m_statusLabel->setColor(modeColor);

    auto const& rep = mgr.getActiveReplay();
    double sec = static_cast<double>(mgr.getCurrentTick()) / (rep.tps > 0.0 ? rep.tps : 240.0);
    auto infoStr = fmt::format(
        "Inputs: {}  |  Tick: {} ({:.2f}s)  |  {}",
        rep.inputs.size(),
        mgr.getCurrentTick(),
        sec,
        mgr.getLoadedFilename().empty() ? rep.levelName : mgr.getLoadedFilename()
    );
    m_infoLabel->setString(infoStr.c_str());
    m_infoLabel->limitLabelWidth(372.f, 0.62f, 0.35f);

    if (auto* spr = static_cast<ButtonSprite*>(m_recordBtn->getNormalImage())) {
        spr->setString(mode == ReplayMode::Recording ? "Stop Rec" : "Record");
    }
    if (auto* spr = static_cast<ButtonSprite*>(m_playBtn->getNormalImage())) {
        spr->setString(mode == ReplayMode::Playing ? "Stop Play" : "Replay");
    }
    if (auto* spr = static_cast<ButtonSprite*>(m_stepBtn->getNormalImage())) {
        spr->setString(frozen ? "Unfreeze" : "Freeze");
    }
    if (auto* spr = static_cast<ButtonSprite*>(m_speedBtn->getNormalImage())) {
        spr->setString(fmt::format("{:.2g}x", mgr.getPlaybackSpeed()).c_str());
    }

    m_scrollLayer->m_contentLayer->removeAllChildrenWithCleanup(true);
    m_listedPaths.clear();

    auto replays = mgr.listSavedReplays();
    float rowHeight = 34.f;
    float totalHeight = std::max(118.f, static_cast<float>(replays.size()) * rowHeight);
    m_scrollLayer->m_contentLayer->setContentSize({ 380.f, totalHeight });

    if (replays.empty()) {
        auto emptyLbl = CCLabelBMFont::create("No saved replays yet. Press F10 to record!", "chatFont.fnt");
        emptyLbl->setScale(0.6f);
        emptyLbl->setColor({ 150, 165, 195 });
        emptyLbl->setPosition({ 190.f, totalHeight / 2.f });
        m_scrollLayer->m_contentLayer->addChild(emptyLbl);
    }

    for (size_t i = 0; i < replays.size(); ++i) {
        auto const& item = replays[i];
        m_listedPaths.push_back(item.path);

        float y = totalHeight - (static_cast<float>(i) + 0.5f) * rowHeight;

        auto row = CCNode::create();
        row->setContentSize({ 380.f, rowHeight });
        row->setPosition({ 0.f, y - rowHeight / 2.f });

        auto rowCard = CCScale9Sprite::create("square02_001.png");
        rowCard->setContentSize({ 372.f, rowHeight - 4.f });
        rowCard->setOpacity(i % 2 == 0 ? 55 : 30);
        rowCard->setPosition({ 190.f, rowHeight / 2.f });
        row->addChild(rowCard);

        double itemSec = static_cast<double>(item.durationTicks) / 240.0;
        auto title = CCLabelBMFont::create(
            fmt::format("{}  ({} inputs, {:.1f}s)", item.levelName, item.inputCount, itemSec).c_str(),
            "chatFont.fnt"
        );
        title->setScale(0.6f);
        title->setAnchorPoint({ 0.f, 0.5f });
        title->setPosition({ 12.f, rowHeight / 2.f });
        title->limitLabelWidth(250.f, 0.6f, 0.35f);
        row->addChild(title);

        auto rowMenu = CCMenu::create();
        rowMenu->setPosition({ 0.f, 0.f });
        row->addChild(rowMenu);

        auto loadSpr = ButtonSprite::create("Load", "goldFont.fnt", "GJ_button_01.png", 0.52f);
        loadSpr->setScale(0.52f);
        auto loadBtn = CCMenuItemSpriteExtra::create(loadSpr, this, menu_selector(ReplayPopup::onLoadReplay));
        loadBtn->setTag(static_cast<int>(i));
        loadBtn->setPosition({ 302.f, rowHeight / 2.f });
        rowMenu->addChild(loadBtn);

        auto delSpr = ButtonSprite::create("Del", "goldFont.fnt", "GJ_button_06.png", 0.52f);
        delSpr->setScale(0.52f);
        auto delBtn = CCMenuItemSpriteExtra::create(delSpr, this, menu_selector(ReplayPopup::onDeleteReplay));
        delBtn->setTag(static_cast<int>(i));
        delBtn->setPosition({ 350.f, rowHeight / 2.f });
        rowMenu->addChild(delBtn);

        m_scrollLayer->m_contentLayer->addChild(row);
    }

    m_scrollLayer->moveToTop();
}

void ReplayPopup::onToggleRecord(CCObject*) {
    auto& mgr = ReplayManager::get();
    if (mgr.getMode() == ReplayMode::Recording) {
        mgr.stop();
        Notification::create("Recording stopped", NotificationIcon::Info)->show();
    } else {
        mgr.startRecording(m_gameLayer);
        Notification::create("Recording started!", NotificationIcon::Success)->show();
    }
    this->refreshUI();
}

void ReplayPopup::onTogglePlay(CCObject*) {
    auto& mgr = ReplayManager::get();
    if (mgr.getMode() == ReplayMode::Playing) {
        mgr.stop();
        Notification::create("Replay stopped", NotificationIcon::Info)->show();
    } else {
        if (mgr.getActiveReplay().inputs.empty()) {
            Notification::create("No replay loaded or recorded!", NotificationIcon::Warning)->show();
            return;
        }
        mgr.startPlaying();
        Notification::create("Replay playback armed!", NotificationIcon::Success)->show();
    }
    this->refreshUI();
}

void ReplayPopup::onToggleFrameStep(CCObject*) {
    auto& mgr = ReplayManager::get();
    mgr.toggleFrameStep();
    Notification::create(
        mgr.isFrameStepPaused() ? "Frame Freeze ON (F8 to step)" : "Frame Freeze OFF",
        NotificationIcon::Info
    )->show();
    this->refreshUI();
}

void ReplayPopup::onCycleSpeed(CCObject*) {
    auto& mgr = ReplayManager::get();
    mgr.cyclePlaybackSpeed();
    Notification::create(
        fmt::format("Speed: {:.2g}x", mgr.getPlaybackSpeed()),
        NotificationIcon::Info
    )->show();
    this->refreshUI();
}

void ReplayPopup::onSaveReplay(CCObject*) {
    auto& mgr = ReplayManager::get();
    if (mgr.getActiveReplay().inputs.empty()) {
        Notification::create("Nothing to save (0 inputs)", NotificationIcon::Warning)->show();
        return;
    }
    auto saved = mgr.saveCurrentReplay();
    if (!saved.empty()) {
        Notification::create(fmt::format("Saved: {}", saved), NotificationIcon::Success)->show();
    } else {
        Notification::create("Failed to save replay", NotificationIcon::Error)->show();
    }
    this->refreshUI();
}

void ReplayPopup::onOpenFolder(CCObject*) {
    file::openFolder(ReplayManager::get().getReplaysDir().string());
}

void ReplayPopup::onLoadReplay(CCObject* sender) {
    int idx = sender->getTag();
    if (idx < 0 || static_cast<size_t>(idx) >= m_listedPaths.size()) return;

    if (ReplayManager::get().loadReplayFile(m_listedPaths[idx])) {
        Notification::create("Replay loaded!", NotificationIcon::Success)->show();
    } else {
        Notification::create("Failed to load replay", NotificationIcon::Error)->show();
    }
    this->refreshUI();
}

void ReplayPopup::onDeleteReplay(CCObject* sender) {
    int idx = sender->getTag();
    if (idx < 0 || static_cast<size_t>(idx) >= m_listedPaths.size()) return;

    if (ReplayManager::get().deleteReplayFile(m_listedPaths[idx])) {
        Notification::create("Replay deleted", NotificationIcon::Info)->show();
    }
    this->refreshUI();
}

} // namespace replay
