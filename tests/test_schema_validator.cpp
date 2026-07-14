#include <catch2/catch_test_macros.hpp>

#include <nlohmann/json.hpp>

#include "SchemaValidator.h"

using namespace jsoncrud;

TEST_CASE("SchemaValidator reports error when root type does not match") {
    nlohmann::json schema = {{"type", "object"}};
    SchemaValidator validator(schema);

    auto errors = validator.validate(nlohmann::json::array({1, 2, 3}));

    REQUIRE(errors.size() == 1);
    REQUIRE(errors[0].path == "$");
}

TEST_CASE("SchemaValidator reports error when a required field is missing") {
    nlohmann::json schema = {
        {"type", "object"},
        {"required", nlohmann::json::array({"name", "age"})}
    };
    SchemaValidator validator(schema);

    nlohmann::json data = {{"name", "Alice"}};

    auto errors = validator.validate(data);

    REQUIRE(errors.size() == 1);
    REQUIRE(errors[0].path == "$.age");
}

TEST_CASE("SchemaValidator reports error when a property type does not match") {
    nlohmann::json schema = {
        {"type", "object"},
        {"properties", {
            {"age", {{"type", "integer"}}}
        }}
    };
    SchemaValidator validator(schema);

    nlohmann::json data = {{"age", "thirty"}};

    auto errors = validator.validate(data);

    REQUIRE(errors.size() == 1);
    REQUIRE(errors[0].path == "$.age");
}

TEST_CASE("SchemaValidator returns no errors when data fully satisfies the schema") {
    nlohmann::json schema = {
        {"type", "object"},
        {"required", nlohmann::json::array({"name", "age"})},
        {"properties", {
            {"name", {{"type", "string"}}},
            {"age", {{"type", "integer"}}}
        }}
    };
    SchemaValidator validator(schema);

    nlohmann::json data = {{"name", "Alice"}, {"age", 30}};

    auto errors = validator.validate(data);

    REQUIRE(errors.empty());
}
