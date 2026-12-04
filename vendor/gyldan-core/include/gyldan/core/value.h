// Owning model values. Float identity is its bits, not numeric equality.
#pragma once
#include <bit>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <type_traits>
#include <exception>
#include <variant>
#include "gyldan/base/bytes.h"
#include "gyldan/core/traits.h"
#include "gyldan/core/types.h"

namespace gyldan::core {
using base::Uuid;
using bigint::BigInt;
enum class ValueKind { text, integer, real, bigint, boolean, null, reference, bytes };

namespace detail {
struct Null {
    friend bool operator==(Null, Null) noexcept = default;
};

struct Real {
    explicit Real(double value) noexcept : bits(std::bit_cast<std::uint64_t>(value)) {}

    double value() const noexcept {
        return std::bit_cast<double>(bits);
    }

    friend bool operator==(Real, Real) noexcept = default;
    std::uint64_t bits;
};

static_assert(sizeof(double) == sizeof(std::uint64_t) && std::numeric_limits<double>::is_iec559 &&
                  std::numeric_limits<double>::digits == 53,
              "Core requires IEEE binary64");
} // namespace detail

template <class Traits = FoundationTraits> class BasicValue {
  public:
    BasicValue(const BasicValue &) = default;
    BasicValue(BasicValue &&) noexcept = default;

    BasicValue &operator=(BasicValue other) noexcept {
        payload_.swap(other.payload_);
        return *this;
    }

    using traits_type = Traits;
    using Text = typename Traits::text_type;
    using Integer = typename Traits::integer_type;
    using BigInteger = typename Traits::bigint_type;
    using Identity = typename Traits::uuid_type;
    using Reference = std::optional<Identity>;

    static BasicValue string(Text value) {
        return BasicValue(std::move(value));
    }

    static BasicValue bytes(base::Bytes value) {
        return BasicValue(std::move(value));
    }

    static BasicValue integer(Integer value) {
        return BasicValue(value);
    }

    static BasicValue real(double value) {
        return BasicValue(detail::Real(value));
    }

    static BasicValue bigint(BigInteger value) {
        return BasicValue(std::move(value));
    }

    static BasicValue boolean(bool value) {
        return BasicValue(value);
    }

    static BasicValue null() {
        return BasicValue(detail::Null{});
    }

    static BasicValue reference(Identity target) {
        return BasicValue(Reference{std::move(target)});
    }

    static BasicValue null_reference() {
        return BasicValue(Reference{});
    }

    ValueKind kind() const noexcept {
        return std::visit(
            [](const auto &v) -> ValueKind {
                using T = std::decay_t<decltype(v)>;
                if constexpr (std::is_same_v<T, Text>) {
                    return ValueKind::text;
                } else if constexpr (std::is_same_v<T, Integer>) {
                    return ValueKind::integer;
                } else if constexpr (std::is_same_v<T, detail::Real>) {
                    return ValueKind::real;
                } else if constexpr (std::is_same_v<T, BigInteger>) {
                    return ValueKind::bigint;
                } else if constexpr (std::is_same_v<T, bool>) {
                    return ValueKind::boolean;
                } else if constexpr (std::is_same_v<T, detail::Null>) {
                    return ValueKind::null;
                } else if constexpr (std::is_same_v<T, base::Bytes>) {
                    return ValueKind::bytes;
                } else {
                    return ValueKind::reference;
                }
            },
            payload_);
    }

    PropertyType type() const noexcept {
        switch (kind()) {
        case ValueKind::text: {
            return PropertyType::string;
        }
        case ValueKind::integer:
        case ValueKind::real: {
            return PropertyType::number;
        }
        case ValueKind::bigint: {
            return PropertyType::bigint;
        }
        case ValueKind::boolean: {
            return PropertyType::boolean;
        }
        case ValueKind::null: {
            return PropertyType::null;
        }
        case ValueKind::reference: {
            return PropertyType::concept_instance;
        }
        case ValueKind::bytes: {
            return PropertyType::bytes;
        }
        }
        std::terminate();
    }

    bool is_string() const noexcept {
        return kind() == ValueKind::text;
    }

    bool is_bytes() const noexcept {
        return kind() == ValueKind::bytes;
    }

    bool is_integer() const noexcept {
        return kind() == ValueKind::integer;
    }

    bool is_real() const noexcept {
        return kind() == ValueKind::real;
    }

    bool is_bigint() const noexcept {
        return kind() == ValueKind::bigint;
    }

    bool is_boolean() const noexcept {
        return kind() == ValueKind::boolean;
    }

    bool is_null() const noexcept {
        return kind() == ValueKind::null;
    }

    bool is_reference() const noexcept {
        return kind() == ValueKind::reference;
    }

    bool is_null_reference() const noexcept {
        return is_reference() && !std::get<Reference>(payload_).has_value();
    }

    const Text &as_string() const {
        return get<Text>();
    }

    const base::Bytes &as_bytes() const {
        return get<base::Bytes>();
    }

    Integer as_integer() const {
        return get<Integer>();
    }

    double as_real() const {
        return get<detail::Real>().value();
    }

    const BigInteger &as_bigint() const {
        return get<BigInteger>();
    }

    bool as_boolean() const {
        return get<bool>();
    }

    const Reference &as_reference() const {
        return get<Reference>();
    }

    friend bool operator==(const BasicValue &, const BasicValue &) = default;

  private:
    using Payload =
        std::variant<Text, Integer, detail::Real, BigInteger, bool, detail::Null, Reference,
                     base::Bytes>;

    template <class T> explicit BasicValue(T value) : payload_(std::move(value)) {}

    template <class T> const T &get() const {
        if (const auto *value = std::get_if<T>(&payload_)) {
            return *value;
        }
        throw ValueError(ValueFault::wrong_value_kind);
    }

    static_assert(std::is_nothrow_move_constructible_v<Payload> &&
                  std::is_nothrow_swappable_v<Payload>);
    Payload payload_;
};

using Value = BasicValue<>;
} // namespace gyldan::core
