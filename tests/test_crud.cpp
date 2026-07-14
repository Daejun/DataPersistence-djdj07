#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "Crud.h"

using namespace jsoncrud;

TEST(CrudTest, GetRetrievesExistingKeyAndArrayIndex) {
    nlohmann::json root = {
        {"name", "Alice"},
        {"tags", {"a", "b", "c"}}
    };

    EXPECT_EQ(Crud::get(root, "name"), "Alice");
    EXPECT_EQ(Crud::get(root, "tags[1]"), "b");
}

TEST(CrudTest, GetRetrievesNestedPathWithObjectAndArraySegments) {
    nlohmann::json root = {
        {"a", {
            {"b", nlohmann::json::array({
                {{"c", 42}}
            })}
        }}
    };

    EXPECT_EQ(Crud::get(root, "a.b[0].c"), 42);
}

TEST(CrudTest, GetThrowsOnMissingKeyPath) {
    nlohmann::json root = {{"name", "Alice"}};

    EXPECT_THROW(Crud::get(root, "missing"), std::runtime_error);
}

TEST(CrudTest, GetThrowsOnOutOfRangeArrayIndex) {
    nlohmann::json root = {{"tags", {"a", "b"}}};

    EXPECT_THROW(Crud::get(root, "tags[5]"), std::runtime_error);
}

TEST(CrudTest, SetReplacesAnExistingScalarValue) {
    nlohmann::json root = {{"name", "Alice"}};

    Crud::set(root, "name", nlohmann::json("Bob"));

    EXPECT_EQ(root["name"], "Bob");
}

TEST(CrudTest, SetReplacesAnExistingObjectValue) {
    nlohmann::json root = {{"address", {{"city", "Seoul"}}}};

    Crud::set(root, "address", nlohmann::json{{"city", "Busan"}});

    EXPECT_EQ(root["address"]["city"], "Busan");
}

TEST(CrudTest, SetReplacesAnExistingArrayElement) {
    nlohmann::json root = {{"tags", {"a", "b", "c"}}};

    Crud::set(root, "tags[1]", nlohmann::json("z"));

    EXPECT_EQ(root["tags"][1], "z");
    EXPECT_EQ(root["tags"].size(), 3u);
}

TEST(CrudTest, SetThrowsWhenTargetPathDoesNotExist) {
    nlohmann::json root = {{"name", "Alice"}};

    EXPECT_THROW(Crud::set(root, "missing", nlohmann::json(1)), std::runtime_error);
}

TEST(CrudTest, AddAppendsToAnExistingArrayUsingBrackets) {
    nlohmann::json root = {{"tags", {"a", "b"}}};

    Crud::add(root, "tags[]", nlohmann::json("c"));

    EXPECT_EQ(root["tags"].size(), 3u);
    EXPECT_EQ(root["tags"][2], "c");
}

TEST(CrudTest, AddAutoCreatesMissingIntermediateObjectPath) {
    nlohmann::json root = nlohmann::json::object();

    Crud::add(root, "a.b.c[]", nlohmann::json(1));

    EXPECT_TRUE(root["a"]["b"]["c"].is_array());
    EXPECT_EQ(root["a"]["b"]["c"].size(), 1u);
    EXPECT_EQ(root["a"]["b"]["c"][0], 1);
}

TEST(CrudTest, AddSetsAMissingScalarKeyWhenCreateMissingApplies) {
    nlohmann::json root = nlohmann::json::object();

    Crud::add(root, "name", nlohmann::json("Alice"));

    EXPECT_EQ(root["name"], "Alice");
}

TEST(CrudTest, AddThrowsWhenAppendingBracketsToNonArrayNonNullNode) {
    nlohmann::json root = {{"name", "Alice"}};

    EXPECT_THROW(Crud::add(root, "name[]", nlohmann::json(1)), std::runtime_error);
}

TEST(CrudTest, RemoveDeletesAnObjectKey) {
    nlohmann::json root = {{"name", "Alice"}, {"age", 30}};

    Crud::remove(root, "age");

    EXPECT_FALSE(root.contains("age"));
    EXPECT_TRUE(root.contains("name"));
}

TEST(CrudTest, RemoveDeletesAnArrayIndexAndShiftsRemainingElements) {
    nlohmann::json root = {{"tags", {"a", "b", "c"}}};

    Crud::remove(root, "tags[1]");

    EXPECT_EQ(root["tags"].size(), 2u);
    EXPECT_EQ(root["tags"][0], "a");
    EXPECT_EQ(root["tags"][1], "c");
}

TEST(CrudTest, RemoveThrowsOnInvalidArrayIndex) {
    nlohmann::json root = {{"tags", {"a", "b"}}};

    EXPECT_THROW(Crud::remove(root, "tags[9]"), std::runtime_error);
}
