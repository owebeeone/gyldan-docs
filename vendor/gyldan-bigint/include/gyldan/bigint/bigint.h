// gyldan::bigint::BigInt: a signed integer of any size, held exactly.
//
// Header-only, and free of any library but the C++ standard library. A value
// has one form, compares exactly with another value and with a double, and
// crosses boundaries as decimal text or as a sign and magnitude bytes. The
// only arithmetic is negation.
//
//     using gyldan::bigint::BigInt;
//     const BigInt big =
//     BigInt::parse("1606938044258990275541962092341162602522202993782792835301376"); big >
//     BigInt::from_int64(0);              // true big.compare(std::ldexp(1.0, 200));        //
//     std::partial_ordering::equivalent, exactly big.to_int64();                           //
//     std::nullopt: it does not fit big.negated().to_string();                //
//     "-1606938044258990275541962092341162602522202993782792835301376"
#pragma once

#include <compare>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "gyldan/bigint/detail/traits.h"
#include "gyldan/bigint/detail/value.h"
#include "gyldan/bigint/errors.h"
#include "gyldan/bigint/sign.h"

namespace gyldan::bigint {

class BigInt {
  public:
    // Zero.
    BigInt() noexcept = default;

    static BigInt from_int64(std::int64_t value) {
        return BigInt(Value::from_signed(value));
    }

    static BigInt from_uint64(std::uint64_t value) {
        return BigInt(Value::from_unsigned(value));
    }

    // A value from its sign and its magnitude least significant byte first
    // (BIGINT-8). High zero bytes are accepted; a zero magnitude is zero
    // whatever the sign.
    static BigInt from_magnitude(Sign sign, std::span<const std::uint8_t> least_significant_first) {
        return BigInt(Value::from_least_first(sign, least_significant_first));
    }

    // A value from its sign and its magnitude most significant byte first,
    // the order of stored bytes (BIGINT-13). Leading zero bytes are accepted.
    static BigInt from_stored_magnitude(Sign sign,
                                        std::span<const std::uint8_t> most_significant_first) {
        return BigInt(Value::from_most_first(sign, most_significant_first));
    }

    // The integer a double holds (BIGINT-5). Throws InvalidDouble, a
    // std::domain_error, for NaN, an infinity or a fractional part.
    static BigInt from_double(double value) {
        return BigInt(Value::from_double(value));
    }

    // Decimal text: an optional '+' or '-', then one or more ASCII digits
    // (BIGINT-6). Throws InvalidDecimal, a std::invalid_argument, otherwise.
    static BigInt parse(std::string_view decimal) {
        return BigInt(Value::parse(decimal));
    }

    Sign sign() const noexcept {
        return value_.sign();
    }

    bool is_zero() const noexcept {
        return value_.is_zero();
    }

    // The magnitude, least significant byte first, with no high zero bytes;
    // empty for zero (BIGINT-8).
    std::vector<std::uint8_t> magnitude() const {
        return value_.least_first();
    }

    // The magnitude, most significant byte first, with no leading zero
    // bytes; empty for zero (BIGINT-13).
    std::vector<std::uint8_t> stored_magnitude() const {
        return value_.most_first();
    }

    // The value, if it is within the signed 64-bit range (BIGINT-7).
    std::optional<std::int64_t> to_int64() const noexcept {
        return value_.to_int64();
    }

    // The one decimal form of the value (BIGINT-12).
    std::string to_string() const {
        return value_.to_text();
    }

    BigInt negated() const {
        return BigInt(value_.negated());
    }

    friend bool operator==(const BigInt &left, const BigInt &right) noexcept {
        return left.value_ == right.value_;
    }

    friend std::strong_ordering operator<=>(const BigInt &left, const BigInt &right) noexcept {
        return left.value_ <=> right.value_;
    }

    // This value against a double, exactly; unordered against NaN (BIGINT-10).
    std::partial_ordering compare(double other) const noexcept {
        return value_.compare(other);
    }

  private:
    using Value = detail::BasicValue<detail::StandardTraits>;

    static_assert(std::is_same_v<Value::octets_type, std::vector<std::uint8_t>>);
    static_assert(std::is_same_v<Value::text_type, std::string>);

    explicit BigInt(Value value) noexcept : value_(std::move(value)) {}

    Value value_;
};

} // namespace gyldan::bigint
