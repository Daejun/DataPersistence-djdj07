#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace jsoncrud {

struct SearchMatch {
    std::string path;
    nlohmann::json value;
};

class Search {
public:
    static std::vector<SearchMatch> findByKey(const nlohmann::json& root, const std::string& key);
};

} // namespace jsoncrud
