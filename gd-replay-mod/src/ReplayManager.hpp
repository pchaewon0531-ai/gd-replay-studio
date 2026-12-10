#pragma once

#include "ReplayData.hpp"
#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

class GJBaseGameLayer;
class CheckpointObject;

namespace replay {

enum class ReplayMode {
    Idle,
    Recording,
    Playing
};

struct SavedReplayInfo {
    std::string filename;
    std::filesystem::path path;
    std::string levelName;
    int levelId = 0;
    size_t inputCount = 0;
    uint64_t durationTicks = 0;
    std::string recordedAt;
};

class ReplayManager {
public:
    static ReplayManager& get();

    ReplayMode getMode() const { return m_mode; }
    uint64_t getCurrentTick() const { return m_currentTick; }
    ReplayData const& getActiveReplay() const { return m_replay; }
    std::string const& getLoadedFilename() const { return m_loadedFilename; }

    void startRecording(GJBaseGameLayer* layer);
    void startPlaying();
    void stop();

    // Frame stepper & speed controls
    bool isFrameStepPaused() const { return m_frameStepPaused; }
    void setFrameStepPaused(bool paused);
    void toggleFrameStep();
    void stepOneFrame();
    float getPlaybackSpeed() const { return m_playbackSpeed; }
    void cyclePlaybackSpeed();
    bool shouldUpdateFrame(float& dt);

    void onLevelInit(GJBaseGameLayer* layer);
    void onLevelQuit();
    void onResetLevel(GJBaseGameLayer* layer);
    void onCheckpointStored(CheckpointObject* cp);
    void onCheckpointLoaded(CheckpointObject* cp);

    void onPhysicsTick(GJBaseGameLayer* layer);
    // Returns true if the original handleButton should be allowed to run
    bool onHandleButton(GJBaseGameLayer* layer, bool down, int button, bool player1, bool isInjected);

    std::filesystem::path getReplaysDir() const;
    std::string saveCurrentReplay(std::string const& customName = "");
    bool loadReplayFile(std::filesystem::path const& path);
    bool deleteReplayFile(std::filesystem::path const& path);
    std::vector<SavedReplayInfo> listSavedReplays() const;

private:
    ReplayManager() = default;

    struct CheckpointSnapshot {
        uint64_t tick = 0;
        size_t inputCount = 0;
    };

    ReplayMode m_mode = ReplayMode::Idle;
    uint64_t m_currentTick = 0;
    size_t m_playbackIndex = 0;
    bool m_isInjectingInput = false;
    bool m_frameStepPaused = false;
    int m_pendingSteps = 0;
    float m_playbackSpeed = 1.0f;

    ReplayData m_replay;
    std::string m_loadedFilename;
    std::unordered_map<CheckpointObject*, CheckpointSnapshot> m_checkpoints;

    static std::string currentIsoTimestamp();
    static std::string sanitizeFilename(std::string const& name);
};

} // namespace replay
