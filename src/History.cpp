#include "History.h"

#include <fstream>

namespace jsoncrud {

History::History(std::filesystem::path logFile) : logFile_(std::move(logFile)) {}

void History::record(const HistoryEntry& entry) {
    nlohmann::json j;
    j["timestamp"] = entry.timestamp;
    j["operation"] = entry.operation;
    j["path"] = entry.path;
    j["oldValue"] = entry.oldValue;
    j["newValue"] = entry.newValue;

    std::ofstream out(logFile_, std::ios::app);
    out << j.dump() << "\n";
}

std::vector<HistoryEntry> History::load() const {
    std::vector<HistoryEntry> entries;
    std::ifstream in(logFile_);
    if (!in) {
        return entries;
    }

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        nlohmann::json j = nlohmann::json::parse(line);
        entries.push_back(HistoryEntry{
            j.value("timestamp", ""),
            j.value("operation", ""),
            j.value("path", ""),
            j.value("oldValue", nlohmann::json()),
            j.value("newValue", nlohmann::json())
        });
    }
    return entries;
}

} // namespace jsoncrud
