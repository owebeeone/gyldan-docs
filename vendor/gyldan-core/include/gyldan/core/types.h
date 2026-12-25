#pragma once
#include <string_view>
#include "gyldan/core/errors.h"

namespace gyldan::core {
enum class PropertyType { string, number, bigint, boolean, null, concept_instance, unknown, bytes, handle };
enum class HandleMode { overlay, cow };
enum class Required { required, optional };
enum class Pinning { live, fixed };
enum class SnapshotState { visible, committed };
enum class ClosureState { open, closed };
enum class InTransaction { open, none };

inline constexpr PropertyType storage_type(PropertyType type) {
    return type == PropertyType::handle ? PropertyType::string : type;
}

inline constexpr std::string_view type_name(PropertyType type) {
    switch (type) {
    case PropertyType::string: {
        return "string";
    }
    case PropertyType::number: {
        return "number";
    }
    case PropertyType::bigint: {
        return "bigint";
    }
    case PropertyType::boolean: {
        return "boolean";
    }
    case PropertyType::null: {
        return "null";
    }
    case PropertyType::concept_instance: {
        return "concept_instance";
    }
    case PropertyType::unknown: {
        return "unknown";
    }
    case PropertyType::bytes: {
        return "bytes";
    }
    case PropertyType::handle: {
        return "handle";
    }
    }
    throw ValueError(ValueFault::unknown_property_type);
}

inline PropertyType parse_type(std::string_view name) {
    for (const auto type :
         {PropertyType::string, PropertyType::number, PropertyType::bigint, PropertyType::boolean,
          PropertyType::null, PropertyType::concept_instance, PropertyType::unknown,
          PropertyType::bytes, PropertyType::handle}) {
        if (type_name(type) == name) {
            return type;
        }
    }
    throw ValueError(ValueFault::unknown_property_type);
}
} // namespace gyldan::core
