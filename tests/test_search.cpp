#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Search.h"

using namespace jsoncrud;

TEST(SearchTest, FindByKeyFindsAllOccurrencesInNestedObjectsAndArrays) {
    nlohmann::ordered_json root = {
        {"name", "root"},
        {"users", nlohmann::ordered_json::array({
            {{"name", "Alice"}, {"age", 30}},
            {{"name", "Bob"}, {"age", 25}}
        })}
    };

    auto matches = Search::findByKey(root, "name");

    ASSERT_EQ(matches.size(), 3u);

    std::vector<std::string> paths;
    for (const auto& m : matches) {
        paths.push_back(m.path);
    }

    EXPECT_NE(std::find(paths.begin(), paths.end(), "name"), paths.end());
    EXPECT_NE(std::find(paths.begin(), paths.end(), "users[0].name"), paths.end());
    EXPECT_NE(std::find(paths.begin(), paths.end(), "users[1].name"), paths.end());
}

TEST(SearchTest, FindByKeyReturnsEmptyVectorWhenNoKeyMatches) {
    nlohmann::ordered_json root = {{"name", "root"}, {"value", 1}};

    auto matches = Search::findByKey(root, "missing");

    EXPECT_TRUE(matches.empty());
}
