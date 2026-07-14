#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "SchemaValidator.h"

using namespace jsoncrud;

TEST(SchemaValidatorTest, ReportsErrorWhenRootTypeDoesNotMatch) {
    nlohmann::ordered_json schema = {{"type", "object"}};
    SchemaValidator validator(schema);

    auto errors = validator.validate(nlohmann::ordered_json::array({1, 2, 3}));

    ASSERT_EQ(errors.size(), 1u);
    EXPECT_EQ(errors[0].path, "$");
}

TEST(SchemaValidatorTest, ReportsErrorWhenARequiredFieldIsMissing) {
    nlohmann::ordered_json schema = {
        {"type", "object"},
        {"required", nlohmann::ordered_json::array({"name", "age"})}
    };
    SchemaValidator validator(schema);

    nlohmann::ordered_json data = {{"name", "Alice"}};

    auto errors = validator.validate(data);

    ASSERT_EQ(errors.size(), 1u);
    EXPECT_EQ(errors[0].path, "$.age");
}

TEST(SchemaValidatorTest, ReportsErrorWhenAPropertyTypeDoesNotMatch) {
    nlohmann::ordered_json schema = {
        {"type", "object"},
        {"properties", {
            {"age", {{"type", "integer"}}}
        }}
    };
    SchemaValidator validator(schema);

    nlohmann::ordered_json data = {{"age", "thirty"}};

    auto errors = validator.validate(data);

    ASSERT_EQ(errors.size(), 1u);
    EXPECT_EQ(errors[0].path, "$.age");
}

TEST(SchemaValidatorTest, RecursesIntoNestedObjectProperties) {
    nlohmann::ordered_json schema = {
        {"type", "object"},
        {"properties", {
            {"address", {
                {"type", "object"},
                {"required", nlohmann::ordered_json::array({"city"})},
                {"properties", {
                    {"city", {{"type", "string"}}}
                }}
            }}
        }}
    };
    SchemaValidator validator(schema);

    nlohmann::ordered_json data = {{"address", nlohmann::ordered_json::object()}};

    auto errors = validator.validate(data);

    ASSERT_EQ(errors.size(), 1u);
    EXPECT_EQ(errors[0].path, "$.address.city");
}

TEST(SchemaValidatorTest, ReportsNestedTypeMismatchAtTheNestedPath) {
    nlohmann::ordered_json schema = {
        {"type", "object"},
        {"properties", {
            {"address", {{"type", "object"}}}
        }}
    };
    SchemaValidator validator(schema);

    nlohmann::ordered_json data = {{"address", "not-an-object"}};

    auto errors = validator.validate(data);

    ASSERT_EQ(errors.size(), 1u);
    EXPECT_EQ(errors[0].path, "$.address");
}

TEST(SchemaValidatorTest, ReturnsNoErrorsWhenDataFullySatisfiesTheSchema) {
    nlohmann::ordered_json schema = {
        {"type", "object"},
        {"required", nlohmann::ordered_json::array({"name", "age"})},
        {"properties", {
            {"name", {{"type", "string"}}},
            {"age", {{"type", "integer"}}}
        }}
    };
    SchemaValidator validator(schema);

    nlohmann::ordered_json data = {{"name", "Alice"}, {"age", 30}};

    auto errors = validator.validate(data);

    EXPECT_TRUE(errors.empty());
}
