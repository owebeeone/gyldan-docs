#pragma once
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <gyldan/store/reference.h>

namespace gyldan::bplus_tree {
using EntryCount = store::Quantity<struct EntryCountTag>;
using Height = store::Quantity<struct HeightTag>;
using SlotPosition = store::Quantity<struct SlotPositionTag>;
using ReservationCount = store::Quantity<struct ReservationCountTag>;
using TreeId = store::Quantity<struct TreeIdTag>;

class SlotId : public base::TypedNumber<SlotId, std::uint64_t> {
    friend struct base::NumberAccess;

    explicit constexpr SlotId(std::uint64_t value) : TypedNumber(value) {}

    static constexpr SlotId from_representation(std::uint64_t value) {
        return SlotId(value);
    }

  public:
    static constexpr SlotId at(std::uint64_t value) {
        return SlotId(value);
    }
};

struct StandardCapacity {
    static constexpr auto leaf = EntryCount::of(8);
    static constexpr auto branch = EntryCount::of(8);
};

struct NodeOptions {
    static constexpr auto max_node_size = (std::numeric_limits<std::uint64_t>::max() - 4) / 2;
    std::uint64_t node_size = 8;

    constexpr bool valid() const noexcept {
        return node_size >= 2 && node_size <= max_node_size;
    }
};

struct RuntimeCapacity {};

enum class TreeFault {
    at_end,
    invalidated,
    foreign_domain,
    exhausted,
    failed_operation,
    interleaved_operation,
    invalid_capacity
};

class InvalidTreeUse : public std::logic_error {
    TreeFault reason_;

  public:
    explicit InvalidTreeUse(TreeFault reason)
        : std::logic_error("B+ tree operation refused"), reason_(reason) {}

    TreeFault fault() const noexcept {
        return reason_;
    }
};
enum class Insertion { inserted, assigned };
enum class Erasure { erased, absent };

namespace detail {
using Word = base::Fixed<base::WireU64>;

[[noreturn]] inline void damaged() {
    throw base::Damaged(base::Damage::inconsistent);
}

inline std::uint64_t checked_add(std::uint64_t left, std::uint64_t right) {
    if (right > std::numeric_limits<std::uint64_t>::max() - left) {
        throw InvalidTreeUse(TreeFault::exhausted);
    }
    return left + right;
}
} // namespace detail
} // namespace gyldan::bplus_tree
