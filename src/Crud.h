#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "JsonPath.h"

namespace jsoncrud {

class Crud {
public:
    static nlohmann::ordered_json* resolve(nlohmann::ordered_json& root, const std::vector<PathSegment>& segments, bool createMissing = false);

    static nlohmann::ordered_json get(const nlohmann::ordered_json& root, const std::string& path);
    static void set(nlohmann::ordered_json& root, const std::string& path, nlohmann::ordered_json value);
    static void add(nlohmann::ordered_json& root, const std::string& path, nlohmann::ordered_json value);
    static void remove(nlohmann::ordered_json& root, const std::string& path);
};

} // namespace jsoncrud
