#include "ReplayManager.hpp"
#include <Geode/Geode.hpp>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

using namespace geode::prelude;

namespace replay {

ReplayManager& ReplayManager::get() {
    static ReplayManager instance;
    return instance;
}

std::filesystem::path ReplayManager::getReplaysDir() const {
    auto dir = std::filesystem::path(Mod::get()->getSaveDir().string()) / "replays";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return dir;
}

std::string ReplayManager::currentIsoTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &t);
#else
    localtime_r(&t, &tmBuf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%dT%H:%M:%S");
    return oss.str();
}

std::string ReplayManager::sanitizeFilename(std::string const& name) {
    std::string out;
    out.reserve(name.size());
    for (char c : name) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_') {
            out.push_back(c);
        } else if (c == ' ') {
            out.push_back('_');
        }
    }
    if (out.empty()) out = "replay";
    return out;
}

void ReplayManager::onLevelInit(GJBaseGameLayer* layer) {
    m_currentTick = 0;
    m_playbackIndex = 0;
    m_checkpoints.clear();

    if (layer && layer->m_level) {
        if (m_mode == ReplayMode::Idle) {
            m_replay.levelName = layer->m_level->m_levelName;
            m_replay.levelId = layer->m_level->m_levelID.value();
        }
    }
}

void ReplayManager::onLevelQuit() {
    if (m_mode == ReplayMode::Recording) {
        m_replay.durationTicks = std::max(m_replay.durationTicks, m_currentTick);
    }
    m_mode = ReplayMode::Idle;
    m_currentTick = 0;
    m_playbackIndex = 0;
    m_frameStepPaused = false;
    m_pendingSteps = 0;
    m_checkpoints.clear();
}

void ReplayManager::setFrameStepPaused(bool paused) {
    m_frameStepPaused = paused;
    m_pendingSteps = 0;
}

void ReplayManager::toggleFrameStep() {
    m_frameStepPaused = !m_frameStepPaused;
    m_pendingSteps = 0;
}

void ReplayManager::stepOneFrame() {
    if (!m_frameStepPaused) {
        m_frameStepPaused = true;
    }
    ++m_pendingSteps;
}

void ReplayManager::cyclePlaybackSpeed() {
    if (m_playbackSpeed >= 1.9f) m_playbackSpeed = 0.25f;
    else if (m_playbackSpeed >= 0.9f) m_playbackSpeed = 2.0f;
    else if (m_playbackSpeed >= 0.4f) m_playbackSpeed = 1.0f;
    else m_playbackSpeed = 0.5f;
}

bool ReplayManager::shouldUpdateFrame(float& dt) {
    if (!m_frameStepPaused) {
        dt *= m_playbackSpeed;
        return true;
    }
    if (m_pendingSteps > 0) {
        --m_pendingSteps;
        dt = 1.0f / 240.0f;
        return true;
    }
    return false;
}

void ReplayManager::startRecording(GJBaseGameLayer* layer) {
    m_mode = ReplayMode::Recording;
    m_currentTick = 0;
    m_playbackIndex = 0;
    m_checkpoints.clear();
    m_loadedFilename.clear();

    m_replay = ReplayData();
    if (layer && layer->m_level) {
        m_replay.levelName = layer->m_level->m_levelName;
        m_replay.levelId = layer->m_level->m_levelID.value();
    }
    if (auto* gm = GameManager::sharedState()) {
        m_replay.author = gm->m_playerName;
    }
    m_replay.tps = 240.0;
    m_replay.recordedAt = currentIsoTimestamp();

    log::info("Started recording replay for '{}' (ID: {})", m_replay.levelName, m_replay.levelId);
}

void ReplayManager::startPlaying() {
    if (m_replay.inputs.empty()) {
        log::warn("Cannot start playback: replay has no inputs.");
        return;
    }
    std::sort(m_replay.inputs.begin(), m_replay.inputs.end(), [](auto const& a, auto const& b) {
        return a.tick < b.tick;
    });
    m_mode = ReplayMode::Playing;
    m_currentTick = 0;
    m_playbackIndex = 0;
    log::info("Started playing replay ({} inputs)", m_replay.inputs.size());
}

void ReplayManager::stop() {
    if (m_mode == ReplayMode::Recording) {
        m_replay.durationTicks = std::max(m_replay.durationTicks, m_currentTick);
    }
    m_mode = ReplayMode::Idle;
    m_playbackIndex = 0;
    log::info("Replay mode stopped (Idle)");
}

void ReplayManager::onResetLevel(GJBaseGameLayer* layer) {
    if (m_mode == ReplayMode::Recording) {
        if (!layer || !layer->m_isPracticeMode) {
            m_currentTick = 0;
            m_replay.inputs.clear();
            m_replay.durationTicks = 0;
            m_checkpoints.clear();
        }
    } else if (m_mode == ReplayMode::Playing) {
        m_currentTick = 0;
        m_playbackIndex = 0;
    } else {
        m_currentTick = 0;
    }
}

void ReplayManager::onCheckpointStored(CheckpointObject* cp) {
    if (!cp || m_mode != ReplayMode::Recording) return;
    m_checkpoints[cp] = CheckpointSnapshot{
        m_currentTick,
        m_replay.inputs.size()
    };
}

void ReplayManager::onCheckpointLoaded(CheckpointObject* cp) {
    if (!cp) return;
    if (m_mode == ReplayMode::Recording) {
        auto it = m_checkpoints.find(cp);
        if (it != m_checkpoints.end()) {
            m_currentTick = it->second.tick;
            if (it->second.inputCount <= m_replay.inputs.size()) {
                m_replay.inputs.resize(it->second.inputCount);
            }
        }
    } else if (m_mode == ReplayMode::Playing) {
        // Re-sync playback index if user loads a checkpoint while replaying
        auto it = m_checkpoints.find(cp);
        if (it != m_checkpoints.end()) {
            m_currentTick = it->second.tick;
            m_playbackIndex = 0;
            while (m_playbackIndex < m_replay.inputs.size() &&
                   m_replay.inputs[m_playbackIndex].tick < m_currentTick) {
                ++m_playbackIndex;
            }
        }
    }
}

void ReplayManager::onPhysicsTick(GJBaseGameLayer* layer) {
    if (!layer) return;

    if (m_mode == ReplayMode::Playing) {
        while (m_playbackIndex < m_replay.inputs.size() &&
               m_replay.inputs[m_playbackIndex].tick <= m_currentTick) {
            auto const& ev = m_replay.inputs[m_playbackIndex];
            m_isInjectingInput = true;
            layer->handleButton(ev.down, ev.button, ev.player1);
            m_isInjectingInput = false;
            ++m_playbackIndex;
        }
    }

    ++m_currentTick;
    if (m_mode == ReplayMode::Recording) {
        m_replay.durationTicks = m_currentTick;
    }
}

bool ReplayManager::onHandleButton(GJBaseGameLayer* layer, bool down, int button, bool player1, bool isInjected) {
    if (m_isInjectingInput || isInjected) {
        return true;
    }

    if (m_mode == ReplayMode::Playing) {
        // Block manual player input during replay playback
        return false;
    }

    if (m_mode == ReplayMode::Recording) {
        float px = 0.0f;
        float py = 0.0f;
        if (layer && layer->m_player1) {
            auto pos = layer->m_player1->getPosition();
            px = pos.x;
            py = pos.y;
        }
        m_replay.inputs.push_back(InputEvent{
            m_currentTick,
            down,
            button,
            player1,
            px,
            py
        });
    }

    return true;
}

std::string ReplayManager::saveCurrentReplay(std::string const& customName) {
    std::string base = customName.empty() ? sanitizeFilename(m_replay.levelName) : sanitizeFilename(customName);
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    std::string filename = fmt::format("{}_{}.gdrep.json", base, ms);
    auto path = getReplaysDir() / filename;

    if (m_replay.recordedAt.empty()) {
        m_replay.recordedAt = currentIsoTimestamp();
    }

    if (m_replay.saveToFile(path)) {
        m_loadedFilename = filename;
        return filename;
    }
    return "";
}

bool ReplayManager::loadReplayFile(std::filesystem::path const& path) {
    ReplayData data;
    if (!ReplayData::loadFromFile(path, data)) {
        return false;
    }
    m_replay = std::move(data);
    m_loadedFilename = path.filename().string();
    m_playbackIndex = 0;
    return true;
}

bool ReplayManager::deleteReplayFile(std::filesystem::path const& path) {
    std::error_code ec;
    return std::filesystem::remove(path, ec);
}

std::vector<SavedReplayInfo> ReplayManager::listSavedReplays() const {
    std::vector<SavedReplayInfo> list;
    auto dir = getReplaysDir();
    std::error_code ec;
    if (!std::filesystem::exists(dir, ec)) return list;

    for (auto const& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file()) continue;
        auto name = entry.path().filename().string();
        if (name.size() < 11 || name.substr(name.size() - 11) != ".gdrep.json") continue;

        ReplayData data;
        if (ReplayData::loadFromFile(entry.path(), data)) {
            list.push_back(SavedReplayInfo{
                name,
                entry.path(),
                data.levelName,
                data.levelId,
                data.inputs.size(),
                data.durationTicks,
                data.recordedAt
            });
        }
    }

    std::sort(list.begin(), list.end(), [](auto const& a, auto const& b) {
        return a.recordedAt > b.recordedAt;
    });
    return list;
}

} // namespace replay
