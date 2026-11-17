// The one error gyldan shares, and gyldan-base's own refusals.
//
// Every error carries a named reason (BASE-60). A message is built only when
// an error is constructed, which happens only when it is raised (BASE-62).
#pragma once

#include <stdexcept>
#include <string>
#include <string_view>

namespace gyldan::base {

// What is wrong with stored bytes (BASE-63). Each reason describes the bytes,
// never what they hold, so it means the same in every repository (BASE-65).
enum class Damage {
    cut_short,         // the bytes end before what they hold does
    unknown_kind,      // not the kind of thing their place holds, or a kind or version not known
    invalid_value,     // a value outside what its place allows
    not_canonical,     // a value that is not in its one form
    checksum_mismatch, // contents that do not match their checksum
    trailing_bytes,    // bytes after the end of what was read
    inconsistent,      // two parts that must agree and do not
    missing,           // a value that must be present is absent: a null or an empty place
};

// gyldan-base's own refusals (BASE-64).
enum class ArgumentFault {
    alignment_not_power_of_two, // an alignment that is not a power of two
    distance_runs_downwards,    // a distance whose end is before its start
    result_does_not_fit,        // a result that does not fit its representation (BASE-18)
    not_uuid_text,              // text that is not exactly the UUID text form (BASE-21)
    read_past_end,              // a read that would go past the end of a view (BASE-32)
};

namespace detail {

constexpr const char *describe(Damage reason) noexcept {
    switch (reason) {
    case Damage::cut_short: {
        return "stored bytes end before what they hold does";
    }
    case Damage::unknown_kind: {
        return "stored bytes are not the kind of thing their place holds, or of a kind or version not known";
    }
    case Damage::invalid_value: {
        return "a stored value is outside what its place allows";
    }
    case Damage::not_canonical: {
        return "a stored value is not in its one form";
    }
    case Damage::checksum_mismatch: {
        return "stored contents do not match their checksum";
    }
    case Damage::trailing_bytes: {
        return "bytes follow the end of what was read";
    }
    case Damage::inconsistent: {
        return "two stored parts that must agree do not";
    }
    case Damage::missing: {
        return "a stored value that must be present is absent";
    }
    }
    return "stored bytes are not what this code wrote";
}

constexpr const char *describe(ArgumentFault reason) noexcept {
    switch (reason) {
    case ArgumentFault::alignment_not_power_of_two: {
        return "an alignment is a power of two";
    }
    case ArgumentFault::distance_runs_downwards: {
        return "a distance runs upwards, from an offset to one not below it";
    }
    case ArgumentFault::result_does_not_fit: {
        return "the result does not fit its representation";
    }
    case ArgumentFault::not_uuid_text: {
        return "a UUID is written as 8-4-4-4-12 hexadecimal digits";
    }
    case ArgumentFault::read_past_end: {
        return "the read goes past the end of the bytes";
    }
    }
    return "an argument was refused";
}

inline std::string with_context(const char *message, std::string_view context) {
    std::string text(message);
    text.append(": ");
    text.append(context);
    return text;
}

} // namespace detail

// Stored bytes that are not what this code wrote (BASE-61). The only error
// shared between repositories; there is no common base class for gyldan's
// errors.
class Damaged : public std::runtime_error {
  public:
    explicit Damaged(Damage reason)
        : std::runtime_error(detail::describe(reason)), reason_(reason) {}

    // With context of the raiser's choosing, copied into the message.
    Damaged(Damage reason, std::string_view context)
        : std::runtime_error(detail::with_context(detail::describe(reason), context)),
          reason_(reason) {}

    Damage reason() const noexcept {
        return reason_;
    }

  private:
    Damage reason_;
};

// An argument gyldan-base refuses (BASE-64).
class InvalidArgument : public std::invalid_argument {
  public:
    explicit InvalidArgument(ArgumentFault reason)
        : std::invalid_argument(detail::describe(reason)), reason_(reason) {}

    ArgumentFault reason() const noexcept {
        return reason_;
    }

  private:
    ArgumentFault reason_;
};

} // namespace gyldan::base
