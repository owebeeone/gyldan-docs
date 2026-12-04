// Model refusals (CORE-53). Stored byte damage remains base::Damaged.
#pragma once
#include <stdexcept>
#include <string>
#include <string_view>
#include "gyldan/base/uuid.h"

namespace gyldan::core {
enum class KeyFault {
    unknown_instance,
    unknown_concept,
    unknown_property,
    unknown_change,
    unknown_branch,
    ambiguous_branch,
    missing_value
};
enum class ValueFault {
    wrong_value_kind,
    wrong_key_kind,
    invalid_key,
    empty_property_name,
    unknown_property_type,
    invalid_version,
    inheritance_cycle,
    conflicting_definition,
    wrong_reference_target,
    no_entry_key,
    nan_condition_value,
    unordered_condition_range,
    mixed_condition_bounds,
    invalid_condition,
    invalid_query_order,
    invalid_segment_size,
    invalid_tree_layout,
    value_too_large,
    invalid_validator,
    unsupported_validator,
    validator_failed,
    migration_vocabulary_conflict,
    invalid_migration,
    invalid_migration_result,
    migration_cycle,
    migration_conflict,
    migration_dependency_missing,
    migration_failed,
};
enum class StateFault {
    number_exhausted,
    no_transaction,
    transaction_open,
    fixed_handle,
    closed_handle,
    read_only,
    stale_after_io_failure,
    writer_busy,
    outcome_unknown,
    forked_session,
    rebuilding,
    condition_not_leaf,
    look_not_entry,
    query_scan_required,
    no_provider,
    invalid_cursor,
    missing_metadata,
    schema_changed,
    migration_requires_write,
    migration_runner_unavailable,
    migration_runtime_mismatch,
    migration_dependency_changed,
    migration_capture_changed,
    migration_context_ended,
    migration_transaction_control,
    immutable_migration_metadata,
    migration_token_stale,
    migration_scan_incomplete,
};

namespace detail {
inline std::string describe(KeyFault reason) {
    switch (reason) {
    case KeyFault::unknown_instance: {
        return "unknown instance";
    }
    case KeyFault::unknown_concept: {
        return "unknown concept";
    }
    case KeyFault::unknown_property: {
        return "unknown property";
    }
    case KeyFault::unknown_branch:
        return "unknown branch";
    case KeyFault::ambiguous_branch:
        return "ambiguous branch";
    case KeyFault::unknown_change: {
        return "unknown change";
    }
    case KeyFault::missing_value: {
        return "missing value";
    }
    }
    return "missing requested entity";
}

inline std::string describe(ValueFault reason) {
    switch (reason) {
    case ValueFault::wrong_value_kind: {
        return "wrong value kind";
    }
    case ValueFault::wrong_key_kind: {
        return "wrong key kind";
    }
    case ValueFault::invalid_key: {
        return "invalid key";
    }
    case ValueFault::empty_property_name: {
        return "empty property name";
    }
    case ValueFault::unknown_property_type: {
        return "unknown property type";
    }
    case ValueFault::invalid_version: {
        return "empty or repeated ancestry in version";
    }
    case ValueFault::inheritance_cycle: {
        return "inheritance cycle";
    }
    case ValueFault::conflicting_definition: {
        return "conflicting definition";
    }
    case ValueFault::wrong_reference_target: {
        return "wrong reference target";
    }
    case ValueFault::no_entry_key: {
        return "an entry condition requires a keyed entry";
    }
    case ValueFault::nan_condition_value: {
        return "NaN is not a condition literal";
    }
    case ValueFault::unordered_condition_range: {
        return "this value kind cannot bound a range";
    }
    case ValueFault::mixed_condition_bounds: {
        return "condition bounds have incompatible kinds";
    }
    case ValueFault::invalid_condition: {
        return "invalid condition";
    }
    case ValueFault::invalid_query_order: {
        return "invalid query order";
    }
    case ValueFault::invalid_segment_size: {
        return "invalid segment size";
    }
    case ValueFault::invalid_tree_layout: {
        return "tree node sizes must be at least two and fit the storage layout";
    }
    case ValueFault::value_too_large: {
        return "value exceeds storage limit";
    }
    case ValueFault::invalid_validator: {
        return "invalid property validator";
    }
    case ValueFault::unsupported_validator: {
        return "property validator is outside the supported schema policy";
    }
    case ValueFault::validator_failed: {
        return "property validator refused the value";
    }
    case ValueFault::migration_vocabulary_conflict: {
        return "migration vocabulary conflicts with the installed schema";
    }
    case ValueFault::invalid_migration: {
        return "invalid migration";
    }
    case ValueFault::invalid_migration_result: {
        return "invalid migration result";
    }
    case ValueFault::migration_cycle: {
        return "migration dependency cycle";
    }
    case ValueFault::migration_conflict: {
        return "migration binding conflict";
    }
    case ValueFault::migration_dependency_missing: {
        return "migration dependency missing";
    }
    case ValueFault::migration_failed: {
        return "migration failed";
    }
    }
    return "invalid model value";
}

inline std::string describe(StateFault reason) {
    switch (reason) {
    case StateFault::number_exhausted: {
        return "model number exhausted";
    }
    case StateFault::no_transaction: {
        return "no transaction";
    }
    case StateFault::transaction_open: {
        return "transaction already open";
    }
    case StateFault::fixed_handle: {
        return "fixed handle";
    }
    case StateFault::closed_handle: {
        return "closed handle";
    }
    case StateFault::read_only: {
        return "read only";
    }
    case StateFault::stale_after_io_failure: {
        return "session stale after I/O failure";
    }
    case StateFault::writer_busy: {
        return "writer busy";
    }
    case StateFault::outcome_unknown: {
        return "commit outcome unknown";
    }
    case StateFault::forked_session: {
        return "storage inherited across fork";
    }
    case StateFault::rebuilding: {
        return "backend rebuilding";
    }
    case StateFault::condition_not_leaf: {
        return "this condition has no leaf test";
    }
    case StateFault::look_not_entry: {
        return "this look has no entry key";
    }
    case StateFault::query_scan_required: {
        return "a complete candidate scan is required";
    }
    case StateFault::no_provider: {
        return "no model provider";
    }
    case StateFault::invalid_cursor: {
        return "invalid query cursor result";
    }
    case StateFault::missing_metadata: {
        return "query schema metadata is unavailable";
    }
    case StateFault::schema_changed: {
        return "schema changed";
    }
    case StateFault::migration_requires_write: {
        return "migration requires write access";
    }
    case StateFault::migration_runner_unavailable: {
        return "migration runner unavailable";
    }
    case StateFault::migration_runtime_mismatch: {
        return "migration runtime mismatch";
    }
    case StateFault::migration_dependency_changed: {
        return "migration dependency changed";
    }
    case StateFault::migration_capture_changed: {
        return "migration read capture changed";
    }
    case StateFault::migration_context_ended: {
        return "migration context ended";
    }
    case StateFault::migration_transaction_control: {
        return "migration callback cannot mutate Gyldan state";
    }
    case StateFault::immutable_migration_metadata: {
        return "migration metadata is immutable";
    }
    case StateFault::migration_token_stale: {
        return "migration assessment token is stale";
    }
    case StateFault::migration_scan_incomplete: {
        return "migration scan is incomplete";
    }
    }
    return "invalid model state";
}
} // namespace detail

class KeyError : public std::runtime_error {
  public:
    explicit KeyError(KeyFault reason)
        : std::runtime_error(detail::describe(reason)), reason_(reason) {}

    KeyFault reason() const noexcept {
        return reason_;
    }

  private:
    KeyFault reason_;
};

class ValueError : public std::invalid_argument {
  public:
    explicit ValueError(ValueFault reason)
        : std::invalid_argument(detail::describe(reason)), reason_(reason) {}

    ValueError(ValueFault reason, const std::string &message)
        : std::invalid_argument(message), reason_(reason) {}

    ValueFault reason() const noexcept {
        return reason_;
    }

  private:
    ValueFault reason_;
};

class StateError : public std::logic_error {
  public:
    explicit StateError(StateFault reason)
        : std::logic_error(detail::describe(reason)), reason_(reason) {}

    StateFault reason() const noexcept {
        return reason_;
    }

  private:
    StateFault reason_;
};

class WriterBusy : public StateError {
  public:
    explicit WriterBusy(base::Uuid unit) : StateError(StateFault::writer_busy), unit_(unit) {}

    const base::Uuid &unit() const noexcept {
        return unit_;
    }

  private:
    base::Uuid unit_;
};

class CommitOutcomeUnknown : public StateError {
  public:
    CommitOutcomeUnknown(base::Uuid handle, base::Uuid transaction)
        : StateError(StateFault::outcome_unknown), handle_(handle), transaction_(transaction) {}

    const base::Uuid &handle() const noexcept {
        return handle_;
    }

    const base::Uuid &transaction() const noexcept {
        return transaction_;
    }

  private:
    base::Uuid handle_;
    base::Uuid transaction_;
};

inline void require_property_name(std::string_view name) {
    if (name.empty()) {
        throw ValueError(ValueFault::empty_property_name);
    }
}
} // namespace gyldan::core
