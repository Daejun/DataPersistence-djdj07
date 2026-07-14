#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace jsoncrud {

struct ValidationError {
    std::string path;
    std::string message;
};

class SchemaValidator {
public:
    explicit SchemaValidator(nlohmann::json schema);

    std::vector<ValidationError> validate(const nlohmann::json& data) const;

private:
    nlohmann::json schema_;
};

} // namespace jsoncrud
