// Gyldan BigInt refusals, each with a named reason.
//
// Each error derives from the standard exception the interface names, so a
// caller that catches std::invalid_argument or std::domain_error still catches
// it. A caller that needs to know why asks reason(), never the message.
#pragma once

#include <stdexcept>

namespace gyldan::bigint {

// Why decimal text was refused (BIGINT-6).
enum class DecimalFault {
    missing_digits,    // the text is empty, or is only its sign
    invalid_character, // a character after the optional sign is not an ASCII digit
};

// Why a double was refused (BIGINT-5).
enum class DoubleFault {
    not_a_number, // NaN
    infinite,     // either infinity
    fractional,   // a finite value with a nonzero fractional part
};

enum class AllocatorFault { unequal };

// An operation between bound values with unequal allocators.
class InvalidAllocator : public std::invalid_argument {
  public:
    explicit InvalidAllocator(AllocatorFault reason)
        : std::invalid_argument("BigInt assignment and swap require equal allocators"),
          reason_(reason) {}

    AllocatorFault reason() const noexcept {
        return reason_;
    }

  private:
    AllocatorFault reason_;
};

// Decimal text that BigInt::parse refused.
class InvalidDecimal : public std::invalid_argument {
  public:
    explicit InvalidDecimal(DecimalFault reason)
        : std::invalid_argument(describe(reason)), reason_(reason) {}

    DecimalFault reason() const noexcept {
        return reason_;
    }

  private:
    static const char *describe(DecimalFault reason) noexcept {
        switch (reason) {
        case DecimalFault::missing_digits: {
            return "decimal text for a BigInt needs at least one digit";
        }
        case DecimalFault::invalid_character: {
            return "decimal text for a BigInt is an optional sign followed by ASCII digits only";
        }
        }
        return "decimal text for a BigInt was refused";
    }

    DecimalFault reason_;
};

// A double that BigInt::from_double refused.
class InvalidDouble : public std::domain_error {
  public:
    explicit InvalidDouble(DoubleFault reason)
        : std::domain_error(describe(reason)), reason_(reason) {}

    DoubleFault reason() const noexcept {
        return reason_;
    }

  private:
    static const char *describe(DoubleFault reason) noexcept {
        switch (reason) {
        case DoubleFault::not_a_number: {
            return "a BigInt cannot be made from NaN";
        }
        case DoubleFault::infinite: {
            return "a BigInt cannot be made from an infinity";
        }
        case DoubleFault::fractional: {
            return "a BigInt cannot be made from a double with a fractional part";
        }
        }
        return "a BigInt cannot be made from this double";
    }

    DoubleFault reason_;
};

} // namespace gyldan::bigint
