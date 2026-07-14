#include "SchemaValidator.h"

namespace jsoncrud {

namespace {

constexpr const char* kRootPath = "$";

bool typeMatches(const nlohmann::json& value, const std::string& type) {
    if (type == "object") return value.is_object();
    if (type == "array") return value.is_array();
    if (type == "string") return value.is_string();
    if (type == "number") return value.is_number();
    if (type == "integer") return value.is_number_integer();
    if (type == "boolean") return value.is_boolean();
    if (type == "null") return value.is_null();
    return true;
}

} // namespace

SchemaValidator::SchemaValidator(nlohmann::json schema) : schema_(std::move(schema)) {}

std::vector<ValidationError> SchemaValidator::validate(const nlohmann::json& data) const {
    std::vector<ValidationError> errors;

    if (schema_.contains("type") && !typeMatches(data, schema_.at("type").get<std::string>())) {
        errors.push_back({kRootPath, "타입이 스키마와 일치하지 않습니다: " + schema_.at("type").get<std::string>()});
    }

    if (schema_.contains("required") && data.is_object()) {
        for (const auto& field : schema_.at("required")) {
            std::string name = field.get<std::string>();
            if (!data.contains(name)) {
                errors.push_back({std::string(kRootPath) + "." + name, "필수 필드가 없습니다"});
            }
        }
    }

    if (schema_.contains("properties") && data.is_object()) {
        for (auto it = schema_.at("properties").begin(); it != schema_.at("properties").end(); ++it) {
            const std::string& name = it.key();
            if (!data.contains(name) || !it.value().contains("type")) {
                continue;
            }
            std::string type = it.value().at("type").get<std::string>();
            if (!typeMatches(data.at(name), type)) {
                errors.push_back({std::string(kRootPath) + "." + name, "타입이 스키마와 일치하지 않습니다: " + type});
            }
        }
    }

    return errors;
}

} // namespace jsoncrud
