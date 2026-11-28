#pragma once
#include <cstdint>
#include <limits>

namespace gyldan::base {
// Per-handle settings for the persisted tree layout.
struct TreeLayout {
    // A B+ branch can have one more child than its number of keys.
    static constexpr auto maximum_node_size = (std::numeric_limits<std::uint64_t>::max() - 4) / 2;

    std::uint64_t bplus_node_size = 14;
    std::uint64_t radix_node_size = 32;

    static constexpr bool supports(std::uint64_t size) noexcept {
        return size >= 2 && size <= maximum_node_size;
    }

    constexpr bool valid() const noexcept {
        return supports(bplus_node_size) && supports(radix_node_size);
    }

    friend constexpr bool operator==(const TreeLayout &, const TreeLayout &) = default;
};
} // namespace gyldan::base
