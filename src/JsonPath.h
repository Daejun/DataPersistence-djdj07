#pragma once

#include <string>
#include <vector>

namespace jsoncrud {

struct PathSegment {
    enum class Kind { Key, Index, Wildcard, Append };

    Kind kind;
    std::string key;
    size_t index = 0;
};

class JsonPath {
public:
    static std::vector<PathSegment> parse(const std::string& path);
};

} // namespace jsoncrud
