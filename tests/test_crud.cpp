#include <catch2/catch_test_macros.hpp>

#include <nlohmann/json.hpp>

#include "Crud.h"

using namespace jsoncrud;

TEST_CASE("Crud::get retrieves existing key and array index") {
    nlohmann::json root = {
        {"name", "Alice"},
        {"tags", {"a", "b", "c"}}
    };

    REQUIRE(Crud::get(root, "name") == "Alice");
    REQUIRE(Crud::get(root, "tags[1]") == "b");
}

TEST_CASE("Crud::get retrieves nested path with object and array segments") {
    nlohmann::json root = {
        {"a", {
            {"b", nlohmann::json::array({
                {{"c", 42}}
            })}
        }}
    };

    REQUIRE(Crud::get(root, "a.b[0].c") == 42);
}

TEST_CASE("Crud::get throws on missing key path") {
    nlohmann::json root = {{"name", "Alice"}};

    REQUIRE_THROWS_AS(Crud::get(root, "missing"), std::runtime_error);
}

TEST_CASE("Crud::get throws on out-of-range array index") {
    nlohmann::json root = {{"tags", {"a", "b"}}};

    REQUIRE_THROWS_AS(Crud::get(root, "tags[5]"), std::runtime_error);
}

TEST_CASE("Crud::set replaces an existing scalar value") {
    nlohmann::json root = {{"name", "Alice"}};

    Crud::set(root, "name", nlohmann::json("Bob"));

    REQUIRE(root["name"] == "Bob");
}

TEST_CASE("Crud::set replaces an existing object value") {
    nlohmann::json root = {{"address", {{"city", "Seoul"}}}};

    Crud::set(root, "address", nlohmann::json{{"city", "Busan"}});

    REQUIRE(root["address"]["city"] == "Busan");
}

TEST_CASE("Crud::set replaces an existing array element") {
    nlohmann::json root = {{"tags", {"a", "b", "c"}}};

    Crud::set(root, "tags[1]", nlohmann::json("z"));

    REQUIRE(root["tags"][1] == "z");
    REQUIRE(root["tags"].size() == 3);
}

TEST_CASE("Crud::set throws when target path does not exist") {
    nlohmann::json root = {{"name", "Alice"}};

    REQUIRE_THROWS_AS(Crud::set(root, "missing", nlohmann::json(1)), std::runtime_error);
}

TEST_CASE("Crud::add appends to an existing array using []") {
    nlohmann::json root = {{"tags", {"a", "b"}}};

    Crud::add(root, "tags[]", nlohmann::json("c"));

    REQUIRE(root["tags"].size() == 3);
    REQUIRE(root["tags"][2] == "c");
}

TEST_CASE("Crud::add auto-creates missing intermediate object path") {
    nlohmann::json root = nlohmann::json::object();

    Crud::add(root, "a.b.c[]", nlohmann::json(1));

    REQUIRE(root["a"]["b"]["c"].is_array());
    REQUIRE(root["a"]["b"]["c"].size() == 1);
    REQUIRE(root["a"]["b"]["c"][0] == 1);
}

TEST_CASE("Crud::add sets a missing scalar key when createMissing applies") {
    nlohmann::json root = nlohmann::json::object();

    Crud::add(root, "name", nlohmann::json("Alice"));

    REQUIRE(root["name"] == "Alice");
}

TEST_CASE("Crud::add throws when appending [] to a non-array, non-null node") {
    nlohmann::json root = {{"name", "Alice"}};

    REQUIRE_THROWS_AS(Crud::add(root, "name[]", nlohmann::json(1)), std::runtime_error);
}

TEST_CASE("Crud::remove deletes an object key") {
    nlohmann::json root = {{"name", "Alice"}, {"age", 30}};

    Crud::remove(root, "age");

    REQUIRE_FALSE(root.contains("age"));
    REQUIRE(root.contains("name"));
}

TEST_CASE("Crud::remove deletes an array index and shifts remaining elements") {
    nlohmann::json root = {{"tags", {"a", "b", "c"}}};

    Crud::remove(root, "tags[1]");

    REQUIRE(root["tags"].size() == 2);
    REQUIRE(root["tags"][0] == "a");
    REQUIRE(root["tags"][1] == "c");
}

TEST_CASE("Crud::remove throws on invalid array index") {
    nlohmann::json root = {{"tags", {"a", "b"}}};

    REQUIRE_THROWS_AS(Crud::remove(root, "tags[9]"), std::runtime_error);
}
