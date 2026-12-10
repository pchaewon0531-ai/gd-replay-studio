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
    if (!Popup::init(380.f, 260.f)) {
        return false;
    }
    m_gameLayer = gameLayer;
    this->setTitle("GD Replay Studio");

    auto winSize = m_mainLayer->getContentSize();

    m_statusLabel = CCLabelBMFont::create("Mode: IDLE", "goldFont.fnt");
    m_statusLabel->setScale(0.55f);
    m_statusLabel->setPosition({ winSize.width / 2.f, winSize.height - 42.f });
    m_mainLayer->addChild(m_statusLabel);

    m_infoLabel = CCLabelBMFont::create("Inputs: 0 | Tick: 0", "chatFont.fnt");
    m_infoLabel->setScale(0.65f);
    m_infoLabel->setPosition({ winSize.width / 2.f, winSize.height - 58.f });
    m_mainLayer->addChild(m_infoLabel);

    auto btnMenu = CCMenu::create();
    btnMenu->setPosition({ winSize.width / 2.f, winSize.height - 86.f });
    m_mainLayer->addChild(btnMenu);

    auto recSpr = ButtonSprite::create("Record", "goldFont.fnt", "GJ_button_01.png", 0.7f);
    recSpr->setScale(0.7f);
    m_recordBtn = CCMenuItemSpriteExtra::create(recSpr, this, menu_selector(ReplayPopup::onToggleRecord));
    m_recordBtn->setPosition({ -125.f, 0.f });
    btnMenu->addChild(m_recordBtn);

    auto playSpr = ButtonSprite::create("Replay", "goldFont.fnt", "GJ_button_01.png", 0.7f);
    playSpr->setScale(0.7f);
    m_playBtn = CCMenuItemSpriteExtra::create(playSpr, this, menu_selector(ReplayPopup::onTogglePlay));
    m_playBtn->setPosition({ -42.f, 0.f });
    btnMenu->addChild(m_playBtn);

    auto saveSpr = ButtonSprite::create("Save", "goldFont.fnt", "GJ_button_02.png", 0.7f);
    saveSpr->setScale(0.7f);
    auto saveBtn = CCMenuItemSpriteExtra::create(saveSpr, this, menu_selector(ReplayPopup::onSaveReplay));
    saveBtn->setPosition({ 42.f, 0.f });
    btnMenu->addChild(saveBtn);

    auto folderSpr = ButtonSprite::create("Folder", "goldFont.fnt", "GJ_button_04.png", 0.7f);
    folderSpr->setScale(0.7f);
    auto folderBtn = CCMenuItemSpriteExtra::create(folderSpr, this, menu_selector(ReplayPopup::onOpenFolder));
    folderBtn->setPosition({ 125.f, 0.f });
    btnMenu->addChild(folderBtn);

    auto listBg = CCScale9Sprite::create("square02_001.png");
    listBg->setContentSize({ 340.f, 132.f });
    listBg->setOpacity(90);
    listBg->setPosition({ winSize.width / 2.f, 82.f });
    m_mainLayer->addChild(listBg);

    m_scrollLayer = ScrollLayer::create({ 332.f, 124.f });
    m_scrollLayer->setPosition({ winSize.width / 2.f - 166.f, 20.f });
    m_mainLayer->addChild(m_scrollLayer);

    this->refreshUI();
    return true;
}

void ReplayPopup::refreshUI() {
    auto& mgr = ReplayManager::get();
    auto mode = mgr.getMode();

    std::string modeStr = "Mode: IDLE";
    if (mode == ReplayMode::Recording) modeStr = "Mode: RECORDING";
    else if (mode == ReplayMode::Playing) modeStr = "Mode: PLAYING";
    m_statusLabel->setString(modeStr.c_str());

    auto const& rep = mgr.getActiveReplay();
    auto infoStr = fmt::format("Inputs: {} | Tick: {} | {}",
        rep.inputs.size(),
        mgr.getCurrentTick(),
        mgr.getLoadedFilename().empty() ? rep.levelName : mgr.getLoadedFilename()
    );
    m_infoLabel->setString(infoStr.c_str());

    if (auto* spr = static_cast<ButtonSprite*>(m_recordBtn->getNormalImage())) {
        spr->setString(mode == ReplayMode::Recording ? "Stop Rec" : "Record");
    }
    if (auto* spr = static_cast<ButtonSprite*>(m_playBtn->getNormalImage())) {
        spr->setString(mode == ReplayMode::Playing ? "Stop Play" : "Replay");
    }

    m_scrollLayer->m_contentLayer->removeAllChildrenWithCleanup(true);
    m_listedPaths.clear();

    auto replays = mgr.listSavedReplays();
    float rowHeight = 32.f;
    float totalHeight = std::max(124.f, static_cast<float>(replays.size()) * rowHeight);
    m_scrollLayer->m_contentLayer->setContentSize({ 332.f, totalHeight });

    for (size_t i = 0; i < replays.size(); ++i) {
        auto const& item = replays[i];
        m_listedPaths.push_back(item.path);

        float y = totalHeight - (static_cast<float>(i) + 0.5f) * rowHeight;

        auto row = CCNode::create();
        row->setContentSize({ 332.f, rowHeight });
        row->setPosition({ 0.f, y - rowHeight / 2.f });

        auto title = CCLabelBMFont::create(
            fmt::format("{} ({} inputs)", item.levelName, item.inputCount).c_str(),
            "chatFont.fnt"
        );
        title->setScale(0.6f);
        title->setAnchorPoint({ 0.f, 0.5f });
        title->setPosition({ 8.f, rowHeight / 2.f });
        title->limitLabelWidth(210.f, 0.6f, 0.3f);
        row->addChild(title);

        auto rowMenu = CCMenu::create();
        rowMenu->setPosition({ 0.f, 0.f });
        row->addChild(rowMenu);

        auto loadSpr = ButtonSprite::create("Load", "goldFont.fnt", "GJ_button_01.png", 0.55f);
        loadSpr->setScale(0.55f);
        auto loadBtn = CCMenuItemSpriteExtra::create(loadSpr, this, menu_selector(ReplayPopup::onLoadReplay));
        loadBtn->setTag(static_cast<int>(i));
        loadBtn->setPosition({ 256.f, rowHeight / 2.f });
        rowMenu->addChild(loadBtn);

        auto delSpr = ButtonSprite::create("Del", "goldFont.fnt", "GJ_button_06.png", 0.55f);
        delSpr->setScale(0.55f);
        auto delBtn = CCMenuItemSpriteExtra::create(delSpr, this, menu_selector(ReplayPopup::onDeleteReplay));
        delBtn->setTag(static_cast<int>(i));
        delBtn->setPosition({ 304.f, rowHeight / 2.f });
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
