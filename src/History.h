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
    nlohmann::json oldValue;
    nlohmann::json newValue;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(HistoryEntry, timestamp, operation, path, oldValue, newValue)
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
