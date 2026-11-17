// Logical identity and ancestry coordinates, never allocator transaction IDs.
#pragma once
#include <optional>
#include <utility>
#include <vector>
#include "gyldan/core/numbers.h"
#include "gyldan/base/uuid.h"

namespace gyldan::core {
using base::Uuid;

struct LayerChange {
    Uuid handle;
    ChangeNumber change;
    friend bool operator==(const LayerChange &, const LayerChange &) noexcept = default;
};

class Version {
  public:
    explicit Version(std::vector<LayerChange> layers) : layers_(std::move(layers)) {
        if (layers_.empty()) {
            throw ValueError(ValueFault::invalid_version);
        }
        for (auto current = layers_.begin(); current != layers_.end(); ++current) {
            for (auto previous = layers_.begin(); previous != current; ++previous) {
                if (previous->handle == current->handle) {
                    throw ValueError(ValueFault::invalid_version);
                }
            }
        }
    }

    const std::vector<LayerChange> &layers() const noexcept {
        return layers_;
    }

    friend bool operator==(const Version &, const Version &) noexcept = default;

  private:
    std::vector<LayerChange> layers_;
};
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
