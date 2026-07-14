#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Search.h"

using namespace jsoncrud;

TEST_CASE("Search::findByKey finds all occurrences of a key in nested objects and arrays") {
    nlohmann::json root = {
        {"name", "root"},
        {"users", nlohmann::json::array({
            {{"name", "Alice"}, {"age", 30}},
            {{"name", "Bob"}, {"age", 25}}
        })}
    };

    auto matches = Search::findByKey(root, "name");

    REQUIRE(matches.size() == 3);

    std::vector<std::string> paths;
    for (const auto& m : matches) {
        paths.push_back(m.path);
    }

    REQUIRE(std::find(paths.begin(), paths.end(), "name") != paths.end());
    REQUIRE(std::find(paths.begin(), paths.end(), "users[0].name") != paths.end());
    REQUIRE(std::find(paths.begin(), paths.end(), "users[1].name") != paths.end());
}

TEST_CASE("Search::findByKey returns an empty vector when no key matches") {
    nlohmann::json root = {{"name", "root"}, {"value", 1}};

    auto matches = Search::findByKey(root, "missing");

    REQUIRE(matches.empty());
}
