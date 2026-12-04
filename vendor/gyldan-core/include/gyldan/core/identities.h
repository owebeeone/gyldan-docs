// Logical identity and ancestry coordinates, never allocator transaction IDs.
#pragma once
#include <optional>
#include <utility>
#include <vector>
#include "gyldan/core/version.h"
#include "gyldan/base/uuid.h"

namespace gyldan::core {
enum class TransactionStatus { committed, not_committed, unknown };

class TransactionOutcome {
  public:
    static TransactionOutcome committed(std::optional<ChangeNumber> change = std::nullopt) {
        return TransactionOutcome(TransactionStatus::committed, change);
    }

    static TransactionOutcome not_committed() {
        return TransactionOutcome(TransactionStatus::not_committed, std::nullopt);
    }

    static TransactionOutcome unknown() {
        return TransactionOutcome(TransactionStatus::unknown, std::nullopt);
    }

    TransactionStatus status() const noexcept {
        return status_;
    }

    const std::optional<ChangeNumber> &change() const noexcept {
        return change_;
    }

    friend bool operator==(const TransactionOutcome &,
                           const TransactionOutcome &) noexcept = default;

  private:
    TransactionOutcome(TransactionStatus status, std::optional<ChangeNumber> change)
        : status_(status), change_(change) {}

    TransactionStatus status_;
    std::optional<ChangeNumber> change_;
};
} // namespace gyldan::core
