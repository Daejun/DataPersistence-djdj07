#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "JsonPath.h"

namespace jsoncrud {

class Crud {
public:
    static nlohmann::json* resolve(nlohmann::json& root, const std::vector<PathSegment>& segments, bool createMissing = false);

    static nlohmann::json get(const nlohmann::json& root, const std::string& path);
    static void set(nlohmann::json& root, const std::string& path, nlohmann::json value);
    static void add(nlohmann::json& root, const std::string& path, nlohmann::json value);
    static void remove(nlohmann::json& root, const std::string& path);
};

} // namespace jsoncrud
