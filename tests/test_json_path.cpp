#include <catch2/catch_test_macros.hpp>

#include "JsonPath.h"

using namespace jsoncrud;

TEST_CASE("simple key path parses into key segments") {
    auto segments = JsonPath::parse("address.city");
    REQUIRE(segments.size() == 2);
    REQUIRE(segments[0].kind == PathSegment::Kind::Key);
    REQUIRE(segments[0].key == "address");
    REQUIRE(segments[1].key == "city");
}

TEST_CASE("index and wildcard segments parse correctly") {
    auto segments = JsonPath::parse("users[0].tags[*]");
    REQUIRE(segments.size() == 4);
    REQUIRE(segments[1].kind == PathSegment::Kind::Index);
    REQUIRE(segments[1].index == 0);
    REQUIRE(segments[3].kind == PathSegment::Kind::Wildcard);
}

TEST_CASE("append segment parses from empty brackets") {
    auto segments = JsonPath::parse("items[]");
    REQUIRE(segments.size() == 2);
    REQUIRE(segments[1].kind == PathSegment::Kind::Append);
}
