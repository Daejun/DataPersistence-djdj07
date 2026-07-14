#include "JsonPath.h"

#include <stdexcept>

namespace jsoncrud {

std::vector<PathSegment> JsonPath::parse(const std::string& path) {
    std::vector<PathSegment> segments;
    size_t i = 0;
    const size_t n = path.size();

    while (i < n) {
        if (path[i] == '.') {
            ++i;
            continue;
        }

        if (path[i] == '[') {
            size_t close = path.find(']', i);
            if (close == std::string::npos) {
                throw std::invalid_argument("JsonPath: unmatched '[' in path: " + path);
            }

            std::string inner = path.substr(i + 1, close - i - 1);
            if (inner.empty()) {
                segments.push_back(PathSegment{PathSegment::Kind::Append, "", 0});
            } else if (inner == "*") {
                segments.push_back(PathSegment{PathSegment::Kind::Wildcard, "", 0});
            } else {
                size_t idx = std::stoul(inner);
                segments.push_back(PathSegment{PathSegment::Kind::Index, "", idx});
            }

            i = close + 1;
            continue;
        }

        size_t start = i;
        while (i < n && path[i] != '.' && path[i] != '[') {
            ++i;
        }

        std::string key = path.substr(start, i - start);
        if (!key.empty()) {
            segments.push_back(PathSegment{PathSegment::Kind::Key, key, 0});
        }
    }

    return segments;
}

} // namespace jsoncrud
