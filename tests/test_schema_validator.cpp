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

TEST(SchemaValidatorTest, ValidatesArrayItemsAgainstItemsSchema) {
    nlohmann::ordered_json schema = {
        {"type", "array"},
        {"items", {{"type", "integer"}}}
    };
    SchemaValidator validator(schema);

    nlohmann::ordered_json data = nlohmann::ordered_json::array({1, 2, "three"});

    auto errors = validator.validate(data);

    ASSERT_EQ(errors.size(), 1u);
    EXPECT_EQ(errors[0].path, "$[2]");
}

TEST(SchemaValidatorTest, ValidatesNestedArrayOfObjectsItemSchema) {
    nlohmann::ordered_json schema = {
        {"type", "object"},
        {"properties", {
            {"users", {
                {"type", "array"},
                {"items", {
                    {"type", "object"},
                    {"required", nlohmann::ordered_json::array({"name"})}
                }}
            }}
        }}
    };
    SchemaValidator validator(schema);

    nlohmann::ordered_json data = {
        {"users", nlohmann::ordered_json::array({
            nlohmann::ordered_json{{"name", "Alice"}},
            nlohmann::ordered_json::object()
        })}
    };

    auto errors = validator.validate(data);

    ASSERT_EQ(errors.size(), 1u);
    EXPECT_EQ(errors[0].path, "$.users[1].name");
}

TEST(SchemaValidatorTest, ReportsErrorWhenStringDoesNotMatchPattern) {
    nlohmann::ordered_json schema = {{"type", "string"}, {"pattern", "^[0-9]+$"}};
    SchemaValidator validator(schema);

    auto errors = validator.validate(nlohmann::ordered_json("abc"));

    ASSERT_EQ(errors.size(), 1u);
    EXPECT_EQ(errors[0].path, "$");
}

TEST(SchemaValidatorTest, AcceptsStringMatchingPattern) {
    nlohmann::ordered_json schema = {{"type", "string"}, {"pattern", "^[0-9]+$"}};
    SchemaValidator validator(schema);

    auto errors = validator.validate(nlohmann::ordered_json("12345"));

    EXPECT_TRUE(errors.empty());
}

TEST(SchemaValidatorTest, ReportsErrorWhenNumberOutOfMinMaxRange) {
    nlohmann::ordered_json schema = {{"type", "integer"}, {"minimum", 1}, {"maximum", 10}};
    SchemaValidator validator(schema);

    auto tooLow = validator.validate(nlohmann::ordered_json(0));
    auto tooHigh = validator.validate(nlohmann::ordered_json(11));
    auto inRange = validator.validate(nlohmann::ordered_json(5));

    ASSERT_EQ(tooLow.size(), 1u);
    ASSERT_EQ(tooHigh.size(), 1u);
    EXPECT_TRUE(inRange.empty());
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
