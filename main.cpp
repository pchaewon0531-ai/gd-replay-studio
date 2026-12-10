#include "ReplayManager.hpp"
#include "ReplayPopup.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using namespace replay;

class $modify(ReplayBaseGameLayer, GJBaseGameLayer) {
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        ReplayManager::get().onPhysicsTick(this);
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        if (!ReplayManager::get().onHandleButton(this, down, button, isPlayer1, false)) {
            return;
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

class $modify(ReplayPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* m_hudLabel = nullptr;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        ReplayManager::get().onLevelInit(this);

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto hud = CCLabelBMFont::create("", "chatFont.fnt");
        hud->setScale(0.6f);
        hud->setAnchorPoint({ 1.f, 1.f });
        hud->setPosition({ winSize.width - 10.f, winSize.height - 8.f });
        hud->setZOrder(100);
        this->addChild(hud);
        m_fields->m_hudLabel = hud;

        this->schedule(schedule_selector(ReplayPlayLayer::updateReplayHud), 0.1f);
        return true;
    }

    void update(float dt) {
        if (!ReplayManager::get().shouldUpdateFrame(dt)) {
            return;
        }
        PlayLayer::update(dt);
    }

    void updateReplayHud(float) {
        if (!m_fields->m_hudLabel) return;
        auto& mgr = ReplayManager::get();
        std::string text;
        ccColor3B color = { 255, 255, 255 };

        switch (mgr.getMode()) {
            case ReplayMode::Recording:
                text = fmt::format("REC [{}]", mgr.getActiveReplay().inputs.size());
                color = { 255, 80, 80 };
                break;
            case ReplayMode::Playing:
                text = fmt::format("PLAY [T:{}]", mgr.getCurrentTick());
                color = { 80, 255, 140 };
                break;
            case ReplayMode::Idle:
            default:
                break;
        }

        if (mgr.isFrameStepPaused()) {
            if (!text.empty()) text += " | ";
            text += fmt::format("FROZEN [T:{}] (F8:+1f)", mgr.getCurrentTick());
            if (mgr.getMode() == ReplayMode::Idle) {
                color = { 100, 225, 255 };
            }
        }

        m_fields->m_hudLabel->setString(text.c_str());
        m_fields->m_hudLabel->setColor(color);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        ReplayManager::get().onResetLevel(this);
    }

    void storeCheckpoint(CheckpointObject* checkpoint) {
        PlayLayer::storeCheckpoint(checkpoint);
        ReplayManager::get().onCheckpointStored(checkpoint);
    }

    void loadFromCheckpoint(CheckpointObject* checkpoint) {
        PlayLayer::loadFromCheckpoint(checkpoint);
        ReplayManager::get().onCheckpointLoaded(checkpoint);
    }

    void onQuit() {
        ReplayManager::get().onLevelQuit();
        PlayLayer::onQuit();
    }
};

class $modify(ReplayPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto menu = this->getChildByID("left-button-menu");
        if (!menu) {
            menu = CCMenu::create();
            menu->setPosition({ 40.f, 100.f });
            this->addChild(menu);
        }

        auto spr = ButtonSprite::create("Replay", "goldFont.fnt", "GJ_button_01.png", 0.65f);
        spr->setScale(0.65f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(ReplayPauseLayer::onOpenReplayStudio)
        );
        menu->addChild(btn);
        menu->updateLayout();
    }

    void onOpenReplayStudio(CCObject*) {
        ReplayPopup::create(PlayLayer::get())->show();
    }
};

class $modify(ReplayKeyboardDispatcher, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool isKeyDown, bool isKeyRepeat, double timestamp) {
        if (isKeyDown && !isKeyRepeat) {
            if (key == enumKeyCodes::KEY_F7) {
                auto& mgr = ReplayManager::get();
                mgr.toggleFrameStep();
                Notification::create(
                    mgr.isFrameStepPaused() ? "Frame Freeze ON (F8: +1 frame)" : "Frame Freeze OFF",
                    NotificationIcon::Info
                )->show();
                return true;
            }
            if (key == enumKeyCodes::KEY_F8) {
                ReplayManager::get().stepOneFrame();
                return true;
            }
            if (key == enumKeyCodes::KEY_F9) {
                ReplayPopup::create(PlayLayer::get())->show();
                return true;
            }
            if (key == enumKeyCodes::KEY_F10) {
                auto& mgr = ReplayManager::get();
                if (mgr.getMode() == ReplayMode::Recording) {
                    mgr.stop();
                    Notification::create("Recording stopped", NotificationIcon::Info)->show();
                } else {
                    mgr.startRecording(PlayLayer::get());
                    Notification::create("Recording started!", NotificationIcon::Success)->show();
                }
                return true;
            }
            if (key == enumKeyCodes::KEY_F11) {
                auto& mgr = ReplayManager::get();
                if (mgr.getMode() == ReplayMode::Playing) {
                    mgr.stop();
                    Notification::create("Replay stopped", NotificationIcon::Info)->show();
                } else if (!mgr.getActiveReplay().inputs.empty()) {
                    mgr.startPlaying();
                    Notification::create("Replay playback armed!", NotificationIcon::Success)->show();
                } else {
                    Notification::create("No replay loaded!", NotificationIcon::Warning)->show();
                }
                return true;
            }
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, isKeyDown, isKeyRepeat, timestamp);
    }
};
