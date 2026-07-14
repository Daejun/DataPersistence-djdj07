#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "Crud.h"

using namespace jsoncrud;

TEST(CrudTest, GetRetrievesExistingKeyAndArrayIndex) {
    nlohmann::ordered_json root = {
        {"name", "Alice"},
        {"tags", {"a", "b", "c"}}
    };

    EXPECT_EQ(Crud::get(root, "name"), "Alice");
    EXPECT_EQ(Crud::get(root, "tags[1]"), "b");
}

TEST(CrudTest, GetRetrievesNestedPathWithObjectAndArraySegments) {
    nlohmann::ordered_json root = {
        {"a", {
            {"b", nlohmann::ordered_json::array({
                {{"c", 42}}
            })}
        }}
    };

    EXPECT_EQ(Crud::get(root, "a.b[0].c"), 42);
}

TEST(CrudTest, GetThrowsOnMissingKeyPath) {
    nlohmann::ordered_json root = {{"name", "Alice"}};

    EXPECT_THROW(Crud::get(root, "missing"), std::runtime_error);
}

TEST(CrudTest, GetThrowsOnOutOfRangeArrayIndex) {
    nlohmann::ordered_json root = {{"tags", {"a", "b"}}};

    EXPECT_THROW(Crud::get(root, "tags[5]"), std::runtime_error);
}

TEST(CrudTest, SetReplacesAnExistingScalarValue) {
    nlohmann::ordered_json root = {{"name", "Alice"}};

    Crud::set(root, "name", nlohmann::ordered_json("Bob"));

    EXPECT_EQ(root["name"], "Bob");
}

TEST(CrudTest, SetReplacesAnExistingObjectValue) {
    nlohmann::ordered_json root = {{"address", {{"city", "Seoul"}}}};

    Crud::set(root, "address", nlohmann::ordered_json{{"city", "Busan"}});

    EXPECT_EQ(root["address"]["city"], "Busan");
}

TEST(CrudTest, SetReplacesAnExistingArrayElement) {
    nlohmann::ordered_json root = {{"tags", {"a", "b", "c"}}};

    Crud::set(root, "tags[1]", nlohmann::ordered_json("z"));

    EXPECT_EQ(root["tags"][1], "z");
    EXPECT_EQ(root["tags"].size(), 3u);
}

TEST(CrudTest, SetThrowsWhenTargetPathDoesNotExist) {
    nlohmann::ordered_json root = {{"name", "Alice"}};

    EXPECT_THROW(Crud::set(root, "missing", nlohmann::ordered_json(1)), std::runtime_error);
}

TEST(CrudTest, AddAppendsToAnExistingArrayUsingBrackets) {
    nlohmann::ordered_json root = {{"tags", {"a", "b"}}};

    Crud::add(root, "tags[]", nlohmann::ordered_json("c"));

    EXPECT_EQ(root["tags"].size(), 3u);
    EXPECT_EQ(root["tags"][2], "c");
}

TEST(CrudTest, AddAutoCreatesMissingIntermediateObjectPath) {
    nlohmann::ordered_json root = nlohmann::ordered_json::object();

    Crud::add(root, "a.b.c[]", nlohmann::ordered_json(1));

    EXPECT_TRUE(root["a"]["b"]["c"].is_array());
    EXPECT_EQ(root["a"]["b"]["c"].size(), 1u);
    EXPECT_EQ(root["a"]["b"]["c"][0], 1);
}

TEST(CrudTest, AddSetsAMissingScalarKeyWhenCreateMissingApplies) {
    nlohmann::ordered_json root = nlohmann::ordered_json::object();

    Crud::add(root, "name", nlohmann::ordered_json("Alice"));

    EXPECT_EQ(root["name"], "Alice");
}

TEST(CrudTest, AddThrowsWhenAppendingBracketsToNonArrayNonNullNode) {
    nlohmann::ordered_json root = {{"name", "Alice"}};

    EXPECT_THROW(Crud::add(root, "name[]", nlohmann::ordered_json(1)), std::runtime_error);
}

TEST(CrudTest, RemoveDeletesAnObjectKey) {
    nlohmann::ordered_json root = {{"name", "Alice"}, {"age", 30}};

    Crud::remove(root, "age");

    EXPECT_FALSE(root.contains("age"));
    EXPECT_TRUE(root.contains("name"));
}

TEST(CrudTest, RemoveDeletesAnArrayIndexAndShiftsRemainingElements) {
    nlohmann::ordered_json root = {{"tags", {"a", "b", "c"}}};

    Crud::remove(root, "tags[1]");

    EXPECT_EQ(root["tags"].size(), 2u);
    EXPECT_EQ(root["tags"][0], "a");
    EXPECT_EQ(root["tags"][1], "c");
}

TEST(CrudTest, RemoveThrowsOnInvalidArrayIndex) {
    nlohmann::ordered_json root = {{"tags", {"a", "b"}}};

    EXPECT_THROW(Crud::remove(root, "tags[9]"), std::runtime_error);
}
