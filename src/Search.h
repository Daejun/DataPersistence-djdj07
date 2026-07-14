#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace jsoncrud {

struct SearchMatch {
    std::string path;
    nlohmann::ordered_json value;
};

class Search {
public:
    static std::vector<SearchMatch> findByKey(const nlohmann::ordered_json& root, const std::string& key);
};

} // namespace jsoncrud
