#include "History.h"

#include <fstream>

namespace jsoncrud {

History::History(std::filesystem::path logFile) : logFile_(std::move(logFile)) {}

void History::record(const HistoryEntry& entry) {
    nlohmann::ordered_json j = entry;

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
        nlohmann::ordered_json j = nlohmann::ordered_json::parse(line);
        entries.push_back(j.get<HistoryEntry>());
    }
    return entries;
}

} // namespace jsoncrud
