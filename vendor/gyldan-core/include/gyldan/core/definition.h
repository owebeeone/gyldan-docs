#pragma once
#include <optional>
#include <string>
#include "gyldan/core/key.h"
#include "gyldan/core/value.h"

namespace gyldan::core {
struct PropertyRef {
    Uuid instance;
    std::string property;
    Key key;
    friend bool operator==(const PropertyRef &, const PropertyRef &) = default;
};

struct InitialProperty {
    std::string property;
    Key key;
    Value value;
};

// Full logical metadata. Attachment/inheritance validation belongs to Engine.
struct PropertyDefinition {
    Uuid definition;
    std::string name;
    PropertyType type;
    Required required;
    std::optional<Value> default_value;
    std::optional<Uuid> target_concept;
    std::optional<std::string> python_name = std::nullopt;
    std::optional<std::string> shape = std::nullopt;
    std::optional<std::string> element_type = std::nullopt;
    std::optional<std::string> value_type = std::nullopt;
    std::optional<std::string> validator = std::nullopt;
    friend bool operator==(const PropertyDefinition &, const PropertyDefinition &) = default;
};

struct PropertyReading {
    std::optional<Value> value;
    std::optional<Uuid> definition;
    Required required;
    std::optional<Value> default_value;
};
} // namespace gyldan::core
