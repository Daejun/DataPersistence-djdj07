#include "Search.h"

namespace jsoncrud {

namespace {

void walk(const nlohmann::ordered_json& node, const std::string& currentPath, const std::string& key, std::vector<SearchMatch>& out) {
    if (node.is_object()) {
        for (auto it = node.begin(); it != node.end(); ++it) {
            std::string childPath = currentPath.empty() ? it.key() : currentPath + "." + it.key();
            if (it.key() == key) {
                out.push_back(SearchMatch{childPath, it.value()});
            }
            walk(it.value(), childPath, key, out);
        }
    } else if (node.is_array()) {
        for (size_t i = 0; i < node.size(); ++i) {
            std::string childPath = currentPath + "[" + std::to_string(i) + "]";
            walk(node[i], childPath, key, out);
        }
    }
}

} // namespace

std::vector<SearchMatch> Search::findByKey(const nlohmann::ordered_json& root, const std::string& key) {
    std::vector<SearchMatch> out;
    walk(root, "", key, out);
    return out;
}

} // namespace jsoncrud
