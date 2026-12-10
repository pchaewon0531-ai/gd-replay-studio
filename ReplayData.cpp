#include "ReplayData.hpp"
#include <Geode/Geode.hpp>
#include <fstream>

using namespace geode::prelude;

namespace replay {

matjson::Value InputEvent::toJson() const {
    auto obj = matjson::Value::object();
    obj["tick"] = tick;
    obj["down"] = down;
    obj["button"] = button;
    obj["player1"] = player1;
    obj["x"] = x;
    obj["y"] = y;
    return obj;
}

InputEvent InputEvent::fromJson(matjson::Value const& val) {
    InputEvent ev;
    ev.tick = val["tick"].as<uint64_t>().unwrapOr(0);
    ev.down = val["down"].as<bool>().unwrapOr(false);
    ev.button = val["button"].as<int>().unwrapOr(1);
    ev.player1 = val["player1"].as<bool>().unwrapOr(true);
    ev.x = static_cast<float>(val["x"].as<double>().unwrapOr(0.0));
    ev.y = static_cast<float>(val["y"].as<double>().unwrapOr(0.0));
    return ev;
}

matjson::Value ReplayData::toJson() const {
    auto obj = matjson::Value::object();
    obj["format"] = format;
    obj["version"] = version;
    obj["levelName"] = levelName;
    obj["levelId"] = levelId;
    obj["author"] = author;
    obj["tps"] = tps;
    obj["durationTicks"] = durationTicks;
    obj["recordedAt"] = recordedAt;

    auto arr = matjson::Value::array();
    for (auto const& ev : inputs) {
        arr.push(ev.toJson());
    }
    obj["inputs"] = arr;
    return obj;
}

ReplayData ReplayData::fromJson(matjson::Value const& val) {
    ReplayData data;
    data.format = val["format"].as<std::string>().unwrapOr("gd-replay-studio");
    data.version = val["version"].as<int>().unwrapOr(1);
    data.levelName = val["levelName"].as<std::string>().unwrapOr("Unknown Level");
    data.levelId = val["levelId"].as<int>().unwrapOr(0);
    data.author = val["author"].as<std::string>().unwrapOr("Player");
    data.tps = val["tps"].as<double>().unwrapOr(240.0);
    data.durationTicks = val["durationTicks"].as<uint64_t>().unwrapOr(0);
    data.recordedAt = val["recordedAt"].as<std::string>().unwrapOr("");

    if (val["inputs"].isArray()) {
        for (auto const& item : val["inputs"].asArray().unwrap()) {
            data.inputs.push_back(InputEvent::fromJson(item));
        }
    }
    return data;
}

bool ReplayData::saveToFile(std::filesystem::path const& path) const {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        log::error("Failed to open replay file for writing: {}", path.string());
        return false;
    }

    out << toJson().dump(2);
    return out.good();
}

bool ReplayData::loadFromFile(std::filesystem::path const& path, ReplayData& outData) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        log::error("Failed to open replay file for reading: {}", path.string());
        return false;
    }

    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto parsed = matjson::parse(content);
    if (!parsed) {
        log::error("Failed to parse replay JSON {}: {}", path.string(), parsed.unwrapErr());
        return false;
    }

    outData = ReplayData::fromJson(parsed.unwrap());
    return true;
}

} // namespace replay
