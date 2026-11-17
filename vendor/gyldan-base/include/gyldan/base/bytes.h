// A growable run of bytes and a read-only view of bytes (BASE-30, BASE-33).
//
// A view borrows: it keeps no owner and expires when the bytes it views are
// destroyed or moved.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <string_view>
#include <vector>

#include "gyldan/base/error.h"

namespace gyldan::base {

using Bytes = std::vector<std::uint8_t>;
using ByteView = std::span<const std::uint8_t>;

// The bytes of a piece of text, borrowed, with no encoding or copy.
inline ByteView view_of(std::string_view text) noexcept {
    return ByteView(reinterpret_cast<const std::uint8_t *>(text.data()), text.size());
}

// Appends `bytes` to `to`, in order. `bytes` may view `to` itself. Throws
// InvalidArgument, result_does_not_fit, when the result would exceed the
// largest run of bytes; if growing fails, `to` is unchanged.
inline void append(Bytes &to, ByteView bytes) {
    if (bytes.empty()) {
        return;
    }
    if (bytes.size() > to.max_size() - to.size()) {
        throw InvalidArgument(ArgumentFault::result_does_not_fit);
    }
    const std::uint8_t *const start = to.data();
    const std::uint8_t *const end = start + to.size();
    const std::less<const std::uint8_t *> before;
    const bool views_destination = !before(bytes.data(), start) && before(bytes.data(), end);
    // Growing may move the destination, so a view of it is found again by
    // its offset. If growing throws, `to` is unchanged.
    const std::size_t offset =
        views_destination ? static_cast<std::size_t>(bytes.data() - start) : 0;
    const std::size_t count = bytes.size();
    const std::size_t old_size = to.size();
    to.resize(old_size + count);
    const std::uint8_t *const source = views_destination ? to.data() + offset : bytes.data();
    std::copy_n(source, count, to.data() + old_size);
}

} // namespace gyldan::base
