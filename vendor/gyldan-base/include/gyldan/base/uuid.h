// The one UUID type (BASE-20, BASE-21, BASE-25, BASE-26).
//
// Sixteen bytes in the order of the text form on every machine, with the
// alignment of a byte and no padding, so it is valid as it is in a file's
// header and as a plain value in store memory. It holds a UUID of any
// version; only a new UUID from a source has the form of version 4.
#pragma once

#include <algorithm>
#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>

#include "gyldan/base/error.h"

namespace gyldan::base {

namespace detail {

inline constexpr std::size_t uuid_bytes = 16;
inline constexpr std::size_t uuid_text_length = 36;
inline constexpr std::array<std::size_t, 4> uuid_dash_positions{8, 13, 18, 23};
inline constexpr char uuid_dash = '-';
inline constexpr unsigned nibble_bits = 4;
inline constexpr std::size_t hex_digits_per_byte = 2;
inline constexpr std::uint8_t low_nibble = 0x0f;
inline constexpr std::string_view lowercase_hex_digits = "0123456789abcdef";
inline constexpr std::uint8_t decimal_digits = 10;

constexpr bool is_uuid_dash_position(std::size_t position) noexcept {
    return std::ranges::find(uuid_dash_positions, position) != uuid_dash_positions.end();
}

// The value of a hexadecimal digit of either case; none for anything else.
constexpr std::optional<std::uint8_t> hex_value(char character) noexcept {
    if (character >= '0' && character <= '9') {
        return static_cast<std::uint8_t>(character - '0');
    }
    if (character >= 'a' && character <= 'f') {
        return static_cast<std::uint8_t>(character - 'a' + decimal_digits);
    }
    if (character >= 'A' && character <= 'F') {
        return static_cast<std::uint8_t>(character - 'A' + decimal_digits);
    }
    return std::nullopt;
}

} // namespace detail

class Uuid {
  public:
    using Bytes = std::array<std::uint8_t, detail::uuid_bytes>;

    // The nil UUID.
    constexpr Uuid() noexcept = default;

    static constexpr Uuid from_bytes(const Bytes &bytes) noexcept {
        Uuid uuid;
        uuid.bytes_ = bytes;
        return uuid;
    }

    // The 8-4-4-4-12 text form, with hexadecimal digits of either case.
    // Throws InvalidArgument, not_uuid_text, for anything else (BASE-21). In a
    // constant expression, malformed text fails to compile.
    static constexpr Uuid parse(std::string_view text) {
        if (text.size() != detail::uuid_text_length) {
            throw InvalidArgument(ArgumentFault::not_uuid_text);
        }
        Bytes bytes{};
        auto out = bytes.begin();
        std::size_t position = 0;
        while (position < detail::uuid_text_length) {
            if (detail::is_uuid_dash_position(position)) {
                if (text[position] != detail::uuid_dash) {
                    throw InvalidArgument(ArgumentFault::not_uuid_text);
                }
                ++position;
                continue;
            }
            const std::optional<std::uint8_t> high = detail::hex_value(text[position]);
            const std::optional<std::uint8_t> low = detail::hex_value(text[position + 1]);
            if (!high.has_value() || !low.has_value()) {
                throw InvalidArgument(ArgumentFault::not_uuid_text);
            }
            *out = static_cast<std::uint8_t>((*high << detail::nibble_bits) | *low);
            ++out;
            position += detail::hex_digits_per_byte;
        }
        return from_bytes(bytes);
    }

    constexpr const Bytes &bytes() const noexcept {
        return bytes_;
    }

    constexpr bool is_nil() const noexcept {
        return bytes_ == Bytes{};
    }

    // The text form, always in lowercase.
    std::string text() const {
        std::string text;
        text.reserve(detail::uuid_text_length);
        for (const std::uint8_t byte : bytes_) {
            if (detail::is_uuid_dash_position(text.size())) {
                text.push_back(detail::uuid_dash);
            }
            text.push_back(detail::lowercase_hex_digits[byte >> detail::nibble_bits]);
            text.push_back(detail::lowercase_hex_digits[byte & detail::low_nibble]);
        }
        return text;
    }

    friend constexpr bool operator==(const Uuid &, const Uuid &) noexcept = default;

    // The order of the bytes.
    friend constexpr std::strong_ordering operator<=>(const Uuid &,
                                                      const Uuid &) noexcept = default;

  private:
    Bytes bytes_{};
};

static_assert(sizeof(Uuid) == detail::uuid_bytes && alignof(Uuid) == 1, "BASE-25");
static_assert(std::is_trivially_copyable_v<Uuid> && std::is_standard_layout_v<Uuid>, "BASE-25");
static_assert(std::has_unique_object_representations_v<Uuid>, "BASE-25: no padding");

} // namespace gyldan::base

// A hash over all sixteen bytes; equal UUIDs hash equally. It is not a stored
// format, and nothing may order stored data by it.
template <> struct std::hash<gyldan::base::Uuid> {
    std::size_t operator()(const gyldan::base::Uuid &uuid) const noexcept {
        // FNV-1a, 64-bit.
        constexpr std::uint64_t offset_basis = 0xcbf29ce484222325;
        constexpr std::uint64_t prime = 0x100000001b3;
        std::uint64_t state = offset_basis;
        for (const std::uint8_t byte : uuid.bytes()) {
            state = (state ^ byte) * prime;
        }
        return static_cast<std::size_t>(state);
    }
};
