#pragma once
#include <gyldan/catalog/kind_readers.h>

namespace gyldan::catalog {
namespace detail {
// A successful prefix check still has no trusted identity. Streaming callers
// use it solely to decide whether requesting a bounded remainder is permitted.
inline HeaderRead prefix_check(base::ByteView bytes, const KindRegistry &registry) {
    const auto matched = std::min(bytes.size(), signature.size());
    if (bytes.empty() ||
        !std::equal(bytes.begin(), bytes.begin() + static_cast<std::ptrdiff_t>(matched),
                    signature.begin())) {
        return fail(HeaderCheck::not_ours, HeaderField::signature, 0);
    }
    if (bytes.size() < prefix_size) {
        return fail(HeaderCheck::cut_short, HeaderField::signature, bytes.size());
    }
    KindBytes code{};
    std::copy_n(bytes.begin() + 8, 8, code.begin());
    const auto kind = FileKind::from_bytes(code);
    if (!registry.knows(kind)) {
        return fail(HeaderCheck::unknown_kind, HeaderField::kind, 8);
    }
    const auto *descriptor =
        registry.find(kind, MajorVersion::of(static_cast<std::uint16_t>(get(bytes, 16, 2))));
    if (!descriptor) {
        return fail(HeaderCheck::unknown_major, HeaderField::kind_major, 16, VersionDomain::kind);
    }
    if (get(bytes, 28, 2) != 1) {
        return fail(HeaderCheck::unknown_major, HeaderField::common_major, 28,
                    VersionDomain::common);
    }
    const auto total = get(bytes, 20, 4);
    const auto common = get(bytes, 24, 4);
    if (total > maximum_header || total % alignment != 0) {
        return fail(HeaderCheck::bad_length, HeaderField::total_length, 20);
    }
    if (common < minimum_common || common > total || common % alignment != 0) {
        return fail(HeaderCheck::bad_length, HeaderField::common_length, 24);
    }
    if (total - common < raw(descriptor->minimum) || total - common > raw(descriptor->maximum)) {
        return fail(HeaderCheck::bad_length, HeaderField::total_length, 20);
    }
    return {HeaderCheck::good, {}, {}, {}};
}

inline bool zeroes(base::ByteView bytes, std::size_t first, std::size_t last) {
    return std::all_of(bytes.begin() + static_cast<std::ptrdiff_t>(first),
                       bytes.begin() + static_cast<std::ptrdiff_t>(last),
                       [](auto byte) { return byte == 0; });
}

inline std::size_t role_size(FileRole role) {
    if (role == FileRole::unit_root) {
        return uuid_size;
    }
    if (role == FileRole::unit_segment) {
        return uuid_size + 8;
    }
    return 0;
}

inline bool role_agrees(FileKind kind, FileRole role) {
    return ((role == FileRole::root_journal || role == FileRole::unit_journal) &&
            kind == FileKind::journal()) ||
           (role == FileRole::unit_root && kind == FileKind::root()) ||
           (role == FileRole::unit_segment && kind == FileKind::segment());
}
} // namespace detail

// Streaming kind owners may request only this validated, bounded remainder.
// A successful prefix is not yet a trusted identity or a complete header.
struct HeaderProbe {
    HeaderRead result;
    std::optional<base::ByteCount> required;
};

inline HeaderProbe probe_header(base::ByteView prefix, const KindRegistry &registry) {
    auto result = detail::prefix_check(prefix, registry);
    if (result.check != HeaderCheck::good) {
        return {std::move(result), {}};
    }
    return {std::move(result), base::ByteCount::bytes(detail::get(prefix, 20, 4))};
}

inline HeaderRead read_header(base::ByteView bytes, const KindRegistry &registry) {
    using namespace detail;
    auto prefix = prefix_check(bytes, registry);
    if (prefix.check != HeaderCheck::good) {
        return prefix;
    }
    const auto common = static_cast<std::size_t>(get(bytes, 24, 4));
    const auto total = static_cast<std::size_t>(get(bytes, 20, 4));
    if (bytes.size() < identity_size) {
        return fail(HeaderCheck::cut_short, HeaderField::common_length, bytes.size());
    }
    const auto role_code = get(bytes, 80, 2);
    const auto payload = static_cast<std::size_t>(get(bytes, 82, 2));
    const auto parent_count = get(bytes, 84, 4);
    const auto extensions = get(bytes, 88, 4);
    // Calculate in 64 bits; even hostile u32 counts cannot overflow it.
    const auto used = identity_size + payload + parent_count * uuid_size + extensions;
    if (used > common - checksum_size ||
        aligned(static_cast<std::size_t>(used) + checksum_size) != common) {
        return fail(HeaderCheck::bad_length, HeaderField::common_length, 24);
    }
    if (bytes.size() < total) {
        return fail(HeaderCheck::cut_short, HeaderField::total_length, bytes.size());
    }
    if (raw(base::Crc32c::of(bytes.first(common - checksum_size))) !=
        get(bytes, common - checksum_size, checksum_size)) {
        return fail(HeaderCheck::bad_checksum, HeaderField::common_length, common - checksum_size);
    }
    for (const auto &[offset, field] :
         std::array<std::pair<std::size_t, HeaderField>, 3>{{{32, HeaderField::database_id},
                                                             {48, HeaderField::file_id},
                                                             {64, HeaderField::unit_id}}}) {
        if (uuid_at(bytes, offset).is_nil()) {
            return fail(HeaderCheck::nil_identity, field, offset);
        }
    }
    const auto parent_start = identity_size + payload;
    std::vector<UnitId> parents;
    for (std::size_t n = 0; n < parent_count; ++n) {
        const auto at = parent_start + n * uuid_size;
        const auto value = uuid_at(bytes, at);
        if (value.is_nil()) {
            return fail(HeaderCheck::nil_identity, HeaderField::parent, at, {},
                        ParentIndex::of(static_cast<std::uint32_t>(n)));
        }
        parents.push_back(UnitId::from_uuid(value));
    }
    if ((role_code == 3 || role_code == 4) && payload >= uuid_size &&
        uuid_at(bytes, identity_size).is_nil()) {
        return fail(HeaderCheck::nil_identity, HeaderField::working_set, identity_size);
    }
    const auto minor = static_cast<std::uint16_t>(get(bytes, 30, 2));
    if (minor == 0 && !zeroes(bytes, 92, 96)) {
        return fail(HeaderCheck::unused_not_zero, HeaderField::reserved, 92);
    }
    if (minor == 0 && !zeroes(bytes, static_cast<std::size_t>(used), common - checksum_size)) {
        return fail(HeaderCheck::unused_not_zero, HeaderField::padding,
                    static_cast<std::size_t>(used));
    }
    if (minor == 0 && extensions != 0) {
        return fail(HeaderCheck::unused_not_zero, HeaderField::extension,
                    parent_start + parents.size() * uuid_size);
    }
    std::vector<Extension> records;
    auto cursor = parent_start + parents.size() * uuid_size;
    const auto end = cursor + static_cast<std::size_t>(extensions);
    std::uint16_t previous = 0;
    while (cursor < end) {
        auto extension_error = [&](ExtensionFault reason) {
            return fail(HeaderCheck::bad_extension, HeaderField::extension, cursor, {}, {}, reason);
        };
        if (end - cursor < alignment) {
            return extension_error(ExtensionFault::cut_short);
        }
        const auto type = static_cast<std::uint16_t>(get(bytes, cursor, 2));
        const auto flags = get(bytes, cursor + 2, 2);
        const auto length = get(bytes, cursor + 4, 4);
        if (type == 0) {
            return extension_error(ExtensionFault::invalid_type);
        }
        if (type == previous) {
            return extension_error(ExtensionFault::duplicate_type);
        }
        if (type < previous) {
            return extension_error(ExtensionFault::noncanonical_order);
        }
        if (flags != 0) {
            return extension_error(ExtensionFault::unsupported_flags);
        }
        if (length > end - cursor - alignment) {
            return extension_error(ExtensionFault::bad_length);
        }
        const auto next = cursor + aligned(alignment + static_cast<std::size_t>(length));
        if (next > end) {
            return extension_error(ExtensionFault::bad_length);
        }
        if (!zeroes(bytes, cursor + alignment + static_cast<std::size_t>(length), next)) {
            return extension_error(ExtensionFault::nonzero_padding);
        }
        records.push_back(
            {ExtensionType::of(type),
             base::Bytes(bytes.begin() + static_cast<std::ptrdiff_t>(cursor + alignment),
                         bytes.begin() +
                             static_cast<std::ptrdiff_t>(cursor + alignment + length))});
        previous = type;
        cursor = next;
    }
    if (role_code < 1 || role_code > 4) {
        return fail(HeaderCheck::unknown_role, HeaderField::role, 80);
    }
    const auto role = static_cast<FileRole>(role_code);
    KindBytes code{};
    std::copy_n(bytes.begin() + 8, 8, code.begin());
    const auto kind = FileKind::from_bytes(code);
    const auto major = MajorVersion::of(static_cast<std::uint16_t>(get(bytes, 16, 2)));
    const auto *descriptor = registry.find(kind, major);
    if (payload != role_size(role) || !role_agrees(kind, role) ||
        std::ranges::find(descriptor->roles, role) == descriptor->roles.end()) {
        return fail(HeaderCheck::bad_role, HeaderField::role_payload, 82);
    }
    auto coordinates = Coordinates::none();
    if (role == FileRole::unit_root) {
        coordinates = Coordinates::root(WorkingSetId::from_uuid(uuid_at(bytes, identity_size)));
    }
    if (role == FileRole::unit_segment) {
        coordinates = Coordinates::segment(WorkingSetId::from_uuid(uuid_at(bytes, identity_size)),
                                           SegmentNumber::of(get(bytes, 112, 8)));
    }
    CommonHeader header{kind,
                        {major, MinorVersion::of(static_cast<std::uint16_t>(get(bytes, 18, 2)))},
                        {MajorVersion::of(1), MinorVersion::of(minor)},
                        DatabaseId::from_uuid(uuid_at(bytes, 32)),
                        FileId::from_uuid(uuid_at(bytes, 48)),
                        UnitId::from_uuid(uuid_at(bytes, 64)),
                        role,
                        coordinates,
                        std::move(parents),
                        std::move(records)};
    return {HeaderCheck::good, {}, std::move(header), layout(common, total)};
}

inline EncodedHeader encode_header(const CommonHeader &header, base::ByteView kind_header,
                                   const KindRegistry &registry) {
    using namespace detail;
    const auto *descriptor = registry.find(header.kind, header.version.major);
    if (!registry.knows(header.kind)) {
        throw InvalidHeaderArgument(HeaderArgumentFault::unknown_kind);
    }
    if (!descriptor || header.common_version.major != CommonVersion::current().major) {
        throw InvalidHeaderArgument(HeaderArgumentFault::unsupported_major);
    }
    if (header.role < FileRole::root_journal || header.role > FileRole::unit_segment ||
        !role_agrees(header.kind, header.role) ||
        std::ranges::find(descriptor->roles, header.role) == descriptor->roles.end()) {
        throw InvalidHeaderArgument(HeaderArgumentFault::bad_role);
    }
    const auto payload = role_size(header.role);
    if ((payload != 0) != header.coordinates.working_set().has_value() ||
        (header.role == FileRole::unit_segment) !=
            header.coordinates.segment_number().has_value()) {
        throw InvalidHeaderArgument(HeaderArgumentFault::bad_coordinates);
    }
    for (std::size_t n = 1; n < header.parents.size(); ++n) {
        if (header.parents[n] == header.parents[n - 1]) {
            throw InvalidHeaderArgument(HeaderArgumentFault::repeated_parent);
        }
        if (header.parents[n] < header.parents[n - 1]) {
            throw InvalidHeaderArgument(HeaderArgumentFault::invalid_parent_order);
        }
    }
    if (kind_header.size() % alignment != 0) {
        throw InvalidHeaderArgument(HeaderArgumentFault::kind_header_unaligned);
    }
    if (kind_header.size() < raw(descriptor->minimum) ||
        kind_header.size() > raw(descriptor->maximum)) {
        throw InvalidHeaderArgument(HeaderArgumentFault::bad_length);
    }
    if (raw(header.common_version.minor) == 0 && !header.extensions.empty()) {
        throw InvalidHeaderArgument(HeaderArgumentFault::bad_extension);
    }
    std::size_t extension_size = 0;
    std::uint16_t previous = 0;
    for (const auto &extension : header.extensions) {
        if (raw(extension.type) <= previous || extension.value.size() > maximum_header) {
            throw InvalidHeaderArgument(HeaderArgumentFault::bad_extension);
        }
        previous = raw(extension.type);
        extension_size += aligned(alignment + extension.value.size());
        if (extension_size > maximum_header) {
            throw InvalidHeaderArgument(HeaderArgumentFault::bad_length);
        }
    }
    if (header.parents.size() > maximum_header / uuid_size) {
        throw InvalidHeaderArgument(HeaderArgumentFault::bad_length);
    }
    const auto common = aligned(identity_size + payload + header.parents.size() * uuid_size +
                                extension_size + checksum_size);
    const auto total = common + kind_header.size();
    if (total > maximum_header) {
        throw InvalidHeaderArgument(HeaderArgumentFault::bad_length);
    }
    base::Bytes bytes(total, 0);
    std::copy(signature.begin(), signature.end(), bytes.begin());
    std::copy(header.kind.bytes().begin(), header.kind.bytes().end(), bytes.begin() + 8);
    put(bytes, 16, 2, raw(header.version.major));
    put(bytes, 18, 2, raw(header.version.minor));
    put(bytes, 20, 4, total);
    put(bytes, 24, 4, common);
    put(bytes, 28, 2, raw(header.common_version.major));
    put(bytes, 30, 2, raw(header.common_version.minor));
    put_uuid(bytes, 32, header.database.uuid());
    put_uuid(bytes, 48, header.file.uuid());
    put_uuid(bytes, 64, header.unit.uuid());
    put(bytes, 80, 2, static_cast<std::uint16_t>(header.role));
    put(bytes, 82, 2, payload);
    put(bytes, 84, 4, header.parents.size());
    put(bytes, 88, 4, extension_size);
    if (auto set = header.coordinates.working_set()) {
        put_uuid(bytes, identity_size, set->uuid());
    }
    if (auto segment = header.coordinates.segment_number()) {
        put(bytes, 112, 8, raw(*segment));
    }
    auto cursor = identity_size + payload;
    for (auto parent : header.parents) {
        put_uuid(bytes, cursor, parent.uuid());
        cursor += uuid_size;
    }
    for (const auto &extension : header.extensions) {
        put(bytes, cursor, 2, raw(extension.type));
        put(bytes, cursor + 4, 4, extension.value.size());
        std::copy(extension.value.begin(), extension.value.end(),
                  bytes.begin() + static_cast<std::ptrdiff_t>(cursor + alignment));
        cursor += aligned(alignment + extension.value.size());
    }
    put(bytes, common - checksum_size, checksum_size,
        raw(base::Crc32c::of(base::ByteView(bytes).first(common - checksum_size))));
    std::copy(kind_header.begin(), kind_header.end(),
              bytes.begin() + static_cast<std::ptrdiff_t>(common));
    return {std::move(bytes), layout(common, total)};
}
} // namespace gyldan::catalog
