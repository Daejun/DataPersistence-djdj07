#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace jsoncrud {

struct HistoryEntry {
    std::string timestamp;
    std::string operation;
    std::string path;
    nlohmann::ordered_json oldValue;
    nlohmann::ordered_json newValue;

    // NLOHMANN_DEFINE_TYPE_INTRUSIVE hardcodes nlohmann::json, so it can't target
    // ordered_json; these friend functions are its ordered_json equivalent.
    friend void to_json(nlohmann::ordered_json& j, const HistoryEntry& t) {
        j["timestamp"] = t.timestamp;
        j["operation"] = t.operation;
        j["path"] = t.path;
        j["oldValue"] = t.oldValue;
        j["newValue"] = t.newValue;
    }

    friend void from_json(const nlohmann::ordered_json& j, HistoryEntry& t) {
        j.at("timestamp").get_to(t.timestamp);
        j.at("operation").get_to(t.operation);
        j.at("path").get_to(t.path);
        j.at("oldValue").get_to(t.oldValue);
        j.at("newValue").get_to(t.newValue);
    }
};

class History {
public:
    explicit History(std::filesystem::path logFile);

    void record(const HistoryEntry& entry);
    std::vector<HistoryEntry> load() const;

private:
    std::filesystem::path logFile_;
};

} // namespace jsoncrud
