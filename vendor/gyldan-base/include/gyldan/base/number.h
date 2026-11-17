// The machinery of a typed number (BASE-10 to BASE-12, BASE-14, BASE-16).
//
// A typed number is its own type. It compares only with its own type, has no
// public way to read its representation, and has only the operations its
// author gives it. The representation is reached through NumberAccess alone,
// by code that packs a number into stored bytes, passes it to the operating
// system, or indexes a structure by it (BASE-11).
//
// An author writes:
//
//     class Level : public gyldan::base::TypedNumber<Level, std::uint8_t> {
//     public:
//         static constexpr Level leaf() noexcept { return Level(1); }
//     private:
//         friend struct gyldan::base::NumberAccess;
//         constexpr explicit Level(std::uint8_t value) noexcept : TypedNumber(value) {}
//         // How NumberAccess::make makes one; omit it and make is ill-formed.
//         static constexpr Level from_representation(std::uint8_t value) noexcept { return
//         Level(value); }
//     };
#pragma once

#include <compare>
#include <concepts>
#include <type_traits>

#include "gyldan/base/detail/integer.h"

namespace gyldan::base {

struct NumberAccess;

// What a typed number may be represented by: an unsigned integer type that
// holds a number, so not bool and not a character type.
template <class T>
concept UnsignedRepresentation = detail::NumericInteger<T> && std::unsigned_integral<T>;

// `Derived` is the typed number itself, so two different typed numbers never
// compare, and the representation is a parameter so that a test can use a
// narrow one to reach wrap-around (BASE-14).
template <class Derived, UnsignedRepresentation Representation> class TypedNumber {
  public:
    using representation = Representation;

    friend constexpr bool operator==(const Derived &left, const Derived &right) noexcept {
        return left.value_ == right.value_;
    }

    friend constexpr std::strong_ordering operator<=>(const Derived &left,
                                                      const Derived &right) noexcept {
        return left.value_ <=> right.value_;
    }

  protected:
    constexpr explicit TypedNumber(Representation value) noexcept : value_(value) {}

    // For the derived type's own operations.
    constexpr Representation raw() const noexcept {
        return value_;
    }

  private:
    friend struct NumberAccess;

    Representation value_;
};

// The one way to a typed number's representation and back (BASE-11).
struct NumberAccess {
    template <class Derived, class Representation>
    static constexpr Representation
    raw(const TypedNumber<Derived, Representation> &number) noexcept {
        return number.value_;
    }

  private:
    // Whether a number's author allows making one back. Checked here, where
    // the private from_representation is accessible.
    template <class Number>
    static constexpr bool can_make = requires(typename Number::representation value) {
        { Number::from_representation(value) } -> std::same_as<Number>;
    };

  public:
    // A number made back from its representation, by the number's own
    // private from_representation, so a number that validates its values
    // (an alignment) validates here too. A number without one cannot be made.
    template <class Number>
        requires can_make<Number>
    static constexpr Number make(typename Number::representation value) noexcept(
        noexcept(Number::from_representation(value))) {
        return Number::from_representation(value);
    }
};

// A typed number over an unsigned integer (BASE-16): what a structure indexed
// by a typed number requires of its key. The structure reads the number and
// makes one back through NumberAccess, and in no other way.
template <class Number>
concept UnsignedTypedNumber =
    UnsignedRepresentation<typename Number::representation> &&
    std::derived_from<Number, TypedNumber<Number, typename Number::representation>> &&
    requires(const Number &number) {
        { NumberAccess::raw(number) } -> std::same_as<typename Number::representation>;
        { NumberAccess::make<Number>(NumberAccess::raw(number)) } -> std::same_as<Number>;
    };

} // namespace gyldan::base
