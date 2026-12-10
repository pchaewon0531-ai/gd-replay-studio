#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
#include <matjson.hpp>

namespace replay {

struct InputEvent {
    uint64_t tick = 0;
    bool down = false;
    int button = 1;       // 1 = Jump, 2 = Left (Platformer), 3 = Right (Platformer)
    bool player1 = true;
    float x = 0.0f;
    float y = 0.0f;

    matjson::Value toJson() const;
    static InputEvent fromJson(matjson::Value const& val);
};

struct ReplayData {
    std::string format = "gd-replay-studio";
    int version = 1;
    std::string levelName = "Unknown Level";
    int levelId = 0;
    std::string author = "Player";
    double tps = 240.0;
    uint64_t durationTicks = 0;
    std::string recordedAt;
    std::vector<InputEvent> inputs;

    matjson::Value toJson() const;
    static ReplayData fromJson(matjson::Value const& val);

    bool saveToFile(std::filesystem::path const& path) const;
    static bool loadFromFile(std::filesystem::path const& path, ReplayData& outData);
};

} // namespace replay
