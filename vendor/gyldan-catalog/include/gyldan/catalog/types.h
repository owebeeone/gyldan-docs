#pragma once

#include <algorithm>
#include <array>
#include <compare>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>
#include <gyldan/base/byte_quantity.h>
#include <gyldan/base/bytes.h>
#include <gyldan/base/crc32c.h>
#include <gyldan/base/uuid.h>

namespace gyldan::catalog {
enum class HeaderArgumentFault {
    nil_identity,
    invalid_parent_order,
    repeated_parent,
    unknown_kind,
    unsupported_major,
    bad_role,
    bad_coordinates,
    bad_extension,
    bad_length,
    kind_header_unaligned,
    identity_mismatch,
    unsupported_parent_count
};
enum class NameFault { empty, too_long, invalid_character, reserved_stem };
enum class RegistryFault {
    duplicate_registration,
    invalid_bounds,
    invalid_descriptor,
    empty_reader
};
enum class ReaderFault {
    missing_lifetime,
    missing_closed_checksum,
    checksum_for_written,
    inconsistent_status
};
enum class ObservationFault { wrong_catalog };

template <class Fault> class ContractError : public std::logic_error {
    Fault fault_;

  public:
    explicit ContractError(Fault fault)
        : std::logic_error("catalog contract violation"), fault_(fault) {}

    Fault fault() const noexcept {
        return fault_;
    }
};

using InvalidHeaderArgument = ContractError<HeaderArgumentFault>;
using InvalidName = ContractError<NameFault>;
using RegistryError = ContractError<RegistryFault>;
using ReaderContractError = ContractError<ReaderFault>;
using InvalidObservation = ContractError<ObservationFault>;

template <class Domain> class Identity {
    base::Uuid value_;

    explicit Identity(base::Uuid value) : value_(value) {}

  public:
    static Identity from_uuid(base::Uuid value) {
        if (value.is_nil()) {
            throw InvalidHeaderArgument(HeaderArgumentFault::nil_identity);
        }
        return Identity(value);
    }

    base::Uuid uuid() const noexcept {
        return value_;
    }

    friend auto operator<=>(const Identity &, const Identity &) = default;
};
using DatabaseId = Identity<struct DatabaseDomain>;
using UnitId = Identity<struct UnitDomain>;
using FileId = Identity<struct FileDomain>;
using WorkingSetId = Identity<struct WorkingSetDomain>;

template <class Domain, base::UnsignedRepresentation R>
class Quantity : public base::TypedNumber<Quantity<Domain, R>, R> {
    friend struct base::NumberAccess;

    explicit constexpr Quantity(R value) : base::TypedNumber<Quantity<Domain, R>, R>(value) {}

    static constexpr Quantity from_representation(R value) noexcept {
        return Quantity(value);
    }

  public:
    static constexpr Quantity of(R value) noexcept {
        return Quantity(value);
    }
};
using MajorVersion = Quantity<struct MajorDomain, std::uint16_t>;
using MinorVersion = Quantity<struct MinorDomain, std::uint16_t>;
using SegmentNumber = Quantity<struct SegmentDomain, std::uint64_t>;
using ParentCount = Quantity<struct ParentCountDomain, std::uint32_t>;
using ParentIndex = Quantity<struct ParentIndexDomain, std::uint32_t>;
using EntryIndex = Quantity<struct EntryIndexDomain, std::uint64_t>;
using RoleCode = Quantity<struct RoleCodeDomain, std::uint16_t>;
using ExtensionType = Quantity<struct ExtensionTypeDomain, std::uint16_t>;
using KindDiagnosticCode = Quantity<struct KindDiagnosticDomain, std::uint64_t>;

using KindBytes = std::array<std::uint8_t, 8>;

class FileKind {
    KindBytes bytes_;

    explicit constexpr FileKind(KindBytes bytes) : bytes_(bytes) {}

  public:
    static constexpr FileKind journal() {
        return FileKind({'j', 'o', 'u', 'r', 'n', 'a', 'l', ' '});
    }

    static constexpr FileKind segment() {
        return FileKind({'s', 'e', 'g', 'm', 'e', 'n', 't', ' '});
    }

    static constexpr FileKind root() {
        return FileKind({'r', 'o', 'o', 't', ' ', ' ', ' ', ' '});
    }

    static constexpr FileKind from_bytes(KindBytes bytes) {
        return FileKind(bytes);
    }

    constexpr const KindBytes &bytes() const noexcept {
        return bytes_;
    }

    friend auto operator<=>(const FileKind &, const FileKind &) = default;
};

struct FormatVersion {
    MajorVersion major;
    MinorVersion minor;
    friend auto operator<=>(const FormatVersion &, const FormatVersion &) = default;
};

struct CommonVersion {
    MajorVersion major;
    MinorVersion minor;

    static constexpr CommonVersion current() {
        return {MajorVersion::of(1), MinorVersion::of(0)};
    }

    friend auto operator<=>(const CommonVersion &, const CommonVersion &) = default;
};
enum class FileRole { root_journal = 1, unit_journal = 2, unit_root = 3, unit_segment = 4 };

class Coordinates {
    std::optional<WorkingSetId> set_;
    std::optional<SegmentNumber> segment_;

    Coordinates(std::optional<WorkingSetId> set, std::optional<SegmentNumber> segment)
        : set_(set), segment_(segment) {}

  public:
    static Coordinates none() {
        return {{}, {}};
    }

    static Coordinates root(WorkingSetId set) {
        return {set, {}};
    }

    static Coordinates segment(WorkingSetId set, SegmentNumber number) {
        return {set, number};
    }

    std::optional<WorkingSetId> working_set() const noexcept {
        return set_;
    }

    std::optional<SegmentNumber> segment_number() const noexcept {
        return segment_;
    }

    friend bool operator==(const Coordinates &, const Coordinates &) = default;
};

struct Extension {
    ExtensionType type;
    base::Bytes value;
    friend bool operator==(const Extension &, const Extension &) = default;
};

struct CommonHeader {
    FileKind kind;
    FormatVersion version;
    CommonVersion common_version;
    DatabaseId database;
    FileId file;
    UnitId unit;
    FileRole role;
    Coordinates coordinates;
    std::vector<UnitId> parents;
    std::vector<Extension> extensions;
    friend bool operator==(const CommonHeader &, const CommonHeader &) = default;
};

struct ByteRange {
    base::ByteOffset from;
    base::ByteCount count;
};

struct HeaderLayout {
    ByteRange common;
    ByteRange kind;
    base::ByteOffset body;
};
enum class HeaderCheck {
    good,
    not_ours,
    cut_short,
    unknown_kind,
    unknown_major,
    bad_length,
    bad_checksum,
    nil_identity,
    unused_not_zero,
    bad_extension,
    unknown_role,
    bad_role
};
enum class HeaderField {
    signature,
    kind,
    kind_major,
    common_major,
    total_length,
    common_length,
    database_id,
    file_id,
    unit_id,
    role,
    role_payload,
    parent_count,
    parent,
    extension_length,
    extension,
    reserved,
    padding,
    working_set
};
enum class VersionDomain { kind, common };
enum class ExtensionFault {
    cut_short,
    bad_length,
    invalid_type,
    duplicate_type,
    noncanonical_order,
    unsupported_flags,
    nonzero_padding
};

struct HeaderDetail {
    HeaderField field;
    std::optional<base::ByteOffset> offset;
    std::optional<ParentIndex> parent;
    std::optional<VersionDomain> version;
    std::optional<ExtensionFault> extension;
};

struct HeaderRead {
    HeaderCheck check;
    std::optional<HeaderDetail> detail;
    std::optional<CommonHeader> header;
    std::optional<HeaderLayout> layout;
};

struct EncodedHeader {
    base::Bytes bytes;
    HeaderLayout layout;
};

namespace detail {
inline constexpr std::array<std::uint8_t, 8> signature{0x89, 0x47, 0x59, 0x4c,
                                                       0x0d, 0x0a, 0x1a, 0x0a};
inline constexpr std::size_t prefix_size = 32;
inline constexpr std::size_t identity_size = 96;
inline constexpr std::size_t minimum_common = 104;
inline constexpr std::size_t maximum_header = 65536;
inline constexpr std::size_t uuid_size = 16;
inline constexpr std::size_t alignment = 8;
inline constexpr std::size_t checksum_size = 4;

inline constexpr std::size_t aligned(std::size_t size) noexcept {
    return (size + 7) & ~std::size_t{7};
}

template <class N> constexpr auto raw(N number) {
    return base::NumberAccess::raw(number);
}

inline std::uint64_t get(base::ByteView bytes, std::size_t at, std::size_t width) {
    std::uint64_t value = 0;
    for (std::size_t n = 0; n < width; ++n) {
        value = (value << 8) | bytes[at + n];
    }
    return value;
}

inline void put(base::Bytes &bytes, std::size_t at, std::size_t width, std::uint64_t value) {
    for (std::size_t n = width; n != 0; --n) {
        bytes[at + n - 1] = static_cast<std::uint8_t>(value & 0xff);
        value >>= 8;
    }
}

inline base::Uuid uuid_at(base::ByteView bytes, std::size_t at) {
    base::Uuid::Bytes value{};
    std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(at), uuid_size, value.begin());
    return base::Uuid::from_bytes(value);
}

inline void put_uuid(base::Bytes &bytes, std::size_t at, base::Uuid value) {
    std::copy(value.bytes().begin(), value.bytes().end(),
              bytes.begin() + static_cast<std::ptrdiff_t>(at));
}

inline HeaderLayout layout(std::size_t common, std::size_t total) {
    return {{base::ByteOffset::zero(), base::ByteCount::bytes(common)},
            {base::ByteOffset::at(common), base::ByteCount::bytes(total - common)},
            base::ByteOffset::at(total)};
}

inline HeaderRead fail(HeaderCheck check, HeaderField field, std::size_t offset,
                       std::optional<VersionDomain> version = {},
                       std::optional<ParentIndex> parent = {},
                       std::optional<ExtensionFault> extension = {}) {
    return {check,
            HeaderDetail{field, base::ByteOffset::at(offset), parent, version, extension},
            {},
            {}};
}

inline std::vector<UnitId> normalized(std::vector<UnitId> parents) {
    std::ranges::sort(parents);
    parents.erase(std::unique(parents.begin(), parents.end()), parents.end());
    return parents;
}
} // namespace detail

inline constexpr base::ByteCount fixed_prefix_size() noexcept {
    return base::ByteCount::bytes(detail::prefix_size);
}

inline constexpr base::ByteCount smallest_common_header() noexcept {
    return base::ByteCount::bytes(detail::minimum_common);
}

inline constexpr base::ByteCount largest_header() noexcept {
    return base::ByteCount::bytes(detail::maximum_header);
}
} // namespace gyldan::catalog
