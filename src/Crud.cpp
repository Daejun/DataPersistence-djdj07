#include "Crud.h"

#include <stdexcept>

namespace jsoncrud {

namespace {

void ensureContainer(nlohmann::ordered_json* node, bool wantArray, bool createMissing, const std::string& errorMessage) {
    bool isDesiredKind = wantArray ? node->is_array() : node->is_object();
    if (!isDesiredKind) {
        if (createMissing && node->is_null()) {
            *node = wantArray ? nlohmann::ordered_json::array() : nlohmann::ordered_json::object();
        } else {
            throw std::runtime_error(errorMessage);
        }
    }
}

nlohmann::ordered_json* step(nlohmann::ordered_json* current, const PathSegment& seg, bool createMissing) {
    switch (seg.kind) {
        case PathSegment::Kind::Key: {
            ensureContainer(current, false, createMissing,
                             "경로 오류: 객체가 아닌 노드에 키 '" + seg.key + "' 접근 시도");
            if (!current->contains(seg.key)) {
                if (!createMissing) {
                    throw std::runtime_error("경로를 찾을 수 없습니다: " + seg.key);
                }
                (*current)[seg.key] = nullptr;
            }
            return &(*current)[seg.key];
        }
        case PathSegment::Kind::Index: {
            if (!current->is_array()) {
                throw std::runtime_error("경로 오류: 배열이 아닌 노드에 인덱스 접근 시도");
            }
            if (seg.index >= current->size()) {
                throw std::runtime_error("배열 인덱스 범위 초과: " + std::to_string(seg.index));
            }
            return &(*current)[seg.index];
        }
        case PathSegment::Kind::Append: {
            ensureContainer(current, true, createMissing, "경로 오류: 배열이 아닌 노드에 요소 추가 시도");
            current->push_back(nullptr);
            return &current->back();
        }
        case PathSegment::Kind::Wildcard:
            throw std::runtime_error("와일드카드 경로는 CRUD 단일 노드 접근에 사용할 수 없습니다 (search 명령을 사용하세요)");
    }
    throw std::runtime_error("알 수 없는 경로 세그먼트");
}

const nlohmann::ordered_json* stepConst(const nlohmann::ordered_json* current, const PathSegment& seg) {
    switch (seg.kind) {
        case PathSegment::Kind::Key: {
            if (!current->is_object()) {
                throw std::runtime_error("경로 오류: 객체가 아닌 노드에 키 '" + seg.key + "' 접근 시도");
            }
            if (!current->contains(seg.key)) {
                throw std::runtime_error("경로를 찾을 수 없습니다: " + seg.key);
            }
            return &current->at(seg.key);
        }
        case PathSegment::Kind::Index: {
            if (!current->is_array()) {
                throw std::runtime_error("경로 오류: 배열이 아닌 노드에 인덱스 접근 시도");
            }
            if (seg.index >= current->size()) {
                throw std::runtime_error("배열 인덱스 범위 초과: " + std::to_string(seg.index));
            }
            return &current->at(seg.index);
        }
        case PathSegment::Kind::Append: {
            if (!current->is_array()) {
                throw std::runtime_error("경로 오류: 배열이 아닌 노드에 요소 추가 시도");
            }
            static const nlohmann::ordered_json kAppendedNull = nullptr;
            return &kAppendedNull;
        }
        case PathSegment::Kind::Wildcard:
            throw std::runtime_error("와일드카드 경로는 CRUD 단일 노드 접근에 사용할 수 없습니다 (search 명령을 사용하세요)");
    }
    throw std::runtime_error("알 수 없는 경로 세그먼트");
}

} // namespace

nlohmann::ordered_json* Crud::resolve(nlohmann::ordered_json& root, const std::vector<PathSegment>& segments, bool createMissing) {
    nlohmann::ordered_json* current = &root;
    for (const auto& seg : segments) {
        current = step(current, seg, createMissing);
    }
    return current;
}

nlohmann::ordered_json Crud::get(const nlohmann::ordered_json& root, const std::string& path) {
    auto segments = JsonPath::parse(path);
    const nlohmann::ordered_json* current = &root;
    for (const auto& seg : segments) {
        current = stepConst(current, seg);
    }
    return *current;
}

void Crud::set(nlohmann::ordered_json& root, const std::string& path, nlohmann::ordered_json value) {
    auto segments = JsonPath::parse(path);
    nlohmann::ordered_json* node = resolve(root, segments, false);
    *node = std::move(value);
}

void Crud::add(nlohmann::ordered_json& root, const std::string& path, nlohmann::ordered_json value) {
    auto segments = JsonPath::parse(path);
    nlohmann::ordered_json* node = resolve(root, segments, true);
    *node = std::move(value);
}

void Crud::remove(nlohmann::ordered_json& root, const std::string& path) {
    auto segments = JsonPath::parse(path);
    if (segments.empty()) {
        throw std::runtime_error("루트는 삭제할 수 없습니다");
    }

    PathSegment last = segments.back();
    segments.pop_back();
    nlohmann::ordered_json* parent = segments.empty() ? &root : resolve(root, segments, false);

    if (last.kind == PathSegment::Kind::Key) {
        parent->erase(last.key);
    } else if (last.kind == PathSegment::Kind::Index) {
        if (!parent->is_array() || last.index >= parent->size()) {
            throw std::runtime_error("삭제할 배열 인덱스가 유효하지 않습니다");
        }
        parent->erase(parent->begin() + last.index);
    } else {
        throw std::runtime_error("지원하지 않는 삭제 경로입니다");
    }
}

} // namespace jsoncrud
