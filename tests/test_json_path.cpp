#include <gtest/gtest.h>

#include "JsonPath.h"

using namespace jsoncrud;

TEST(JsonPathTest, SimpleKeyPathParsesIntoKeySegments) {
    auto segments = JsonPath::parse("address.city");
    ASSERT_EQ(segments.size(), 2u);
    EXPECT_EQ(segments[0].kind, PathSegment::Kind::Key);
    EXPECT_EQ(segments[0].key, "address");
    EXPECT_EQ(segments[1].key, "city");
}

TEST(JsonPathTest, IndexAndWildcardSegmentsParseCorrectly) {
    auto segments = JsonPath::parse("users[0].tags[*]");
    ASSERT_EQ(segments.size(), 4u);
    EXPECT_EQ(segments[1].kind, PathSegment::Kind::Index);
    EXPECT_EQ(segments[1].index, 0u);
    EXPECT_EQ(segments[3].kind, PathSegment::Kind::Wildcard);
}

TEST(JsonPathTest, AppendSegmentParsesFromEmptyBrackets) {
    auto segments = JsonPath::parse("items[]");
    ASSERT_EQ(segments.size(), 2u);
    EXPECT_EQ(segments[1].kind, PathSegment::Kind::Append);
}
