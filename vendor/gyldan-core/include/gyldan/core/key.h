// One normalized integer key form; no-key, boolean, integer, real, text order.
#pragma once
#include <algorithm>
#include <cmath>
#include <compare>
#include <optional>
#include <string_view>
#include <utility>
#include <type_traits>
#include <exception>
#include <variant>
#include "gyldan/core/traits.h"

namespace gyldan::core {
enum class KeyKind { none, boolean, integer, real, text };

template <class Traits = FoundationTraits> class BasicKey {
  public:
    BasicKey(const BasicKey &) = default;
    BasicKey(BasicKey &&) noexcept = default;

    BasicKey &operator=(BasicKey other) noexcept {
        payload_.swap(other.payload_);
        return *this;
    }

    using Integer = typename Traits::integer_type;
    using BigInteger = typename Traits::bigint_type;
    using Text = typename Traits::text_type;

    static BasicKey none() {
        return BasicKey(std::monostate{});
    }

    static BasicKey flag(bool value) {
        return BasicKey(value);
    }

    static BasicKey index(ListPosition position) {
        const auto value = NumericCodec::to_external(position);
        if (const auto small = compact_integer(value)) {
            return BasicKey(*small);
        }
        return BasicKey(BigInteger::from_int64(value));
    }

    static BasicKey integer(const BigInteger &value) {
        if (const auto small = compact_integer(value.to_int64())) {
            return BasicKey(*small);
        }
        return BasicKey(value);
    }

    static BasicKey integer(BigInteger &&value) {
        if (const auto small = compact_integer(value.to_int64())) {
            return BasicKey(*small);
        }
        return BasicKey(std::move(value));
    }

    static BasicKey real(double value) {
        if (std::isnan(value)) {
            throw ValueError(ValueFault::invalid_key);
        }
        return BasicKey(value == 0.0 ? 0.0 : value);
    }

    static BasicKey text(Text value) {
        return BasicKey(std::move(value));
    }

    KeyKind kind() const noexcept {
        return std::visit(
            [](const auto &value) -> KeyKind {
                using T = std::decay_t<decltype(value)>;
                if constexpr (std::is_same_v<T, std::monostate>) {
                    return KeyKind::none;
                } else if constexpr (std::is_same_v<T, bool>) {
                    return KeyKind::boolean;
                } else if constexpr (std::is_same_v<T, Integer> || std::is_same_v<T, BigInteger>) {
                    return KeyKind::integer;
                } else if constexpr (std::is_same_v<T, double>) {
                    return KeyKind::real;
                } else {
                    return KeyKind::text;
                }
            },
            payload_);
    }

    bool is_none() const noexcept {
        return kind() == KeyKind::none;
    }

    bool is_large_integer() const noexcept {
        return std::holds_alternative<BigInteger>(payload_);
    }

    bool as_flag() const {
        return get<bool>();
    }

    std::optional<Integer> as_index() const {
        if (const auto *small = std::get_if<Integer>(&payload_)) {
            return *small;
        }
        if (is_large_integer()) {
            return std::nullopt;
        }
        throw ValueError(ValueFault::wrong_key_kind);
    }

    BigInteger as_integer() const {
        if (const auto *small = std::get_if<Integer>(&payload_)) {
            return BigInteger::from_int64(NumericCodec::to_external(*small));
        }
        return get<BigInteger>();
    }

    const BigInteger &as_large_integer() const {
        return get<BigInteger>();
    }

    double as_real() const {
        return get<double>();
    }

    const Text &as_text() const {
        return get<Text>();
    }

    friend bool operator==(const BasicKey &, const BasicKey &) = default;

    friend std::strong_ordering operator<=>(const BasicKey &left, const BasicKey &right) {
        if (left.kind() != right.kind()) {
            return left.kind() <=> right.kind();
        }
        switch (left.kind()) {
        case KeyKind::none: {
            return std::strong_ordering::equal;
        }
        case KeyKind::boolean: {
            return left.as_flag() <=> right.as_flag();
        }
        case KeyKind::integer: {
            return compare_integer(left, right);
        }
        case KeyKind::real: {
            if (left.as_real() < right.as_real()) {
                return std::strong_ordering::less;
            }
            if (left.as_real() > right.as_real()) {
                return std::strong_ordering::greater;
            }
            return std::strong_ordering::equal;
        }
        case KeyKind::text: {
            // Unsigned UTF-8 byte order is Unicode code-point order on valid UTF-8.
            // Invalid native byte text remains byte-preserving; no normalization.
            return std::lexicographical_compare_three_way(
                left.as_text().begin(), left.as_text().end(), right.as_text().begin(),
                right.as_text().end(), [](char a, char b) {
                    return static_cast<unsigned char>(a) <=> static_cast<unsigned char>(b);
                });
        }
        }
        std::terminate();
    }

  private:
    using Payload = std::variant<std::monostate, bool, Integer, BigInteger, double, Text>;

    template <class T> explicit BasicKey(T value) : payload_(std::move(value)) {}

    static std::optional<Integer> compact_integer(std::optional<std::int64_t> value) {
        using Representation = typename Integer::representation;
        if (value && std::in_range<Representation>(*value)) {
            return NumericCodec::from_external<Integer>(static_cast<Representation>(*value));
        }
        return std::nullopt;
    }

    template <class T> const T &get() const {
        if (const auto *value = std::get_if<T>(&payload_)) {
            return *value;
        }
        throw ValueError(ValueFault::wrong_key_kind);
    }

    static std::strong_ordering compare_integer(const BasicKey &left, const BasicKey &right) {
        const auto *a = std::get_if<Integer>(&left.payload_);
        const auto *b = std::get_if<Integer>(&right.payload_);
        if (a != nullptr && b != nullptr) {
            return *a <=> *b;
        }
        if (a == nullptr && b == nullptr) {
            return left.as_large_integer() <=> right.as_large_integer();
        }
        // A large arm lies outside the small representation's signed range.
        if (a != nullptr) {
            return right.as_large_integer().sign() == bigint::Sign::negative
                       ? std::strong_ordering::greater
                       : std::strong_ordering::less;
        }
        return left.as_large_integer().sign() == bigint::Sign::negative
                   ? std::strong_ordering::less
                   : std::strong_ordering::greater;
    }

    static_assert(std::is_nothrow_move_constructible_v<Payload> &&
                  std::is_nothrow_swappable_v<Payload>);
    Payload payload_;
};

using Key = BasicKey<>;
} // namespace gyldan::core
