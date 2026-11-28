#pragma once
#include <gyldan/catalog/header.h>
#include <gyldan/catalog/inventory.h>

namespace gyldan::catalog {
enum class LookupState { found, unknown_file, missing, conflicted, changed, invalid_header };
// Strict lookup preserves unique-name observation semantics. The explicit
// read-only policy may coalesce names only after proving one physical identity
// and identical validated common envelopes; diagnostics remain untouched.
enum class LookupPolicy { strict, same_physical_aliases };
enum class MappedVersionPolicy { supported_only, observe_incompatible };

class ReplacementRefused : public std::logic_error {
    LookupState reason_;

  public:
    explicit ReplacementRefused(LookupState reason)
        : std::logic_error("catalog replacement refused"), reason_(reason) {}

    LookupState reason() const noexcept {
        return reason_;
    }
};

template <class File> struct LookupResult {
    LookupState state;
    std::optional<OpenedFile<File>> opened;
    std::optional<KnownFile> metadata;
    std::optional<HeaderRead> invalid;

    LookupResult(LookupState result, std::optional<OpenedFile<File>> handle = {},
                 std::optional<KnownFile> info = {}, std::optional<HeaderRead> bad = {})
        : state(result), opened(std::move(handle)), metadata(std::move(info)),
          invalid(std::move(bad)) {}

    LookupResult(LookupResult &&) = default;
    LookupResult &operator=(LookupResult &&) = default;
    LookupResult(const LookupResult &) = delete;
    LookupResult &operator=(const LookupResult &) = delete;
};

struct Created {
    files::Creation outcome;
    files::FileName name;
    HeaderLayout layout;
    std::optional<FileId> file;
};

template <class Traits> class Catalog {
  public:
    using folder = typename Traits::folder;
    using file = typename folder::file;

  private:
    using Access = typename Traits::file_access;
    folder &folder_;
    KindReaders readers_;
    MappedVersionPolicy mapped_versions_;
    const std::shared_ptr<const detail::ObservationScope> scope_ =
        std::make_shared<detail::ObservationScope>();

    struct Read {
        HeaderRead result;
        base::Bytes bytes;
    };
    enum class ReadExtent { entire_header, common_only };

    Read bounded_read(file &opened, ReadExtent extent = ReadExtent::entire_header) const {
        auto bytes = opened.read(base::ByteOffset::zero(), fixed_prefix_size());
        const auto *registry = &readers_.registry();
        auto prefix = detail::prefix_check(bytes, *registry);
        std::optional<KindRegistry> envelope_registry;
        if (mapped_versions_ == MappedVersionPolicy::observe_incompatible &&
            prefix.check == HeaderCheck::unknown_major &&
            prefix.detail->version == VersionDomain::kind) {
            KindBytes code{};
            std::copy_n(bytes.begin() + 8, code.size(), code.begin());
            const auto kind = FileKind::from_bytes(code);
            const auto major = MajorVersion::of(static_cast<std::uint16_t>(detail::get(bytes, 16, 2)));
            if ((kind == FileKind::root() || kind == FileKind::segment()) &&
                detail::raw(major) != 0) {
                const auto role = kind == FileKind::root() ? FileRole::unit_root
                                                           : FileRole::unit_segment;
                envelope_registry.emplace(*registry);
                envelope_registry->add({kind, major, base::ByteCount::bytes(0), largest_header(),
                                        {role}});
                registry = &*envelope_registry;
                extent = ReadExtent::common_only;
                prefix = detail::prefix_check(bytes, *registry);
            }
        }
        if (prefix.check != HeaderCheck::good) {
            return {std::move(prefix), std::move(bytes)};
        }
        auto next =
            opened.read(base::ByteOffset::at(detail::prefix_size),
                        base::ByteCount::bytes(detail::identity_size - detail::prefix_size));
        base::append(bytes, next);
        auto checked = read_header(bytes, *registry);
        if (checked.check != HeaderCheck::cut_short || bytes.size() < detail::identity_size) {
            return {std::move(checked), std::move(bytes)};
        }
        const auto total = detail::get(bytes, 20, 4);
        const auto wanted = extent == ReadExtent::common_only ? detail::get(bytes, 24, 4) : total;
        next = opened.read(base::ByteOffset::at(bytes.size()),
                           base::ByteCount::bytes(wanted - bytes.size()));
        base::append(bytes, next);
        if (extent == ReadExtent::common_only && bytes.size() == wanted) {
            // The pure envelope reader requires declared availability but never
            // interprets private bytes. Supply scratch padding, not file data.
            bytes.resize(static_cast<std::size_t>(total), 0);
        }
        auto result = read_header(bytes, *registry);
        return {std::move(result), std::move(bytes)};
    }

    KnownFile known(const files::FileName &name, files::PhysicalFile identity,
                    files::NameCount count, const Read &read) const {
        const auto &header = *read.result.header;
        const auto &layout = *read.result.layout;
        const auto common = static_cast<std::size_t>(detail::raw(layout.common.count));
        const auto kind_size = static_cast<std::size_t>(detail::raw(layout.kind.count));
        auto metadata =
            readers_.read(header, base::ByteView(read.bytes).subspan(common, kind_size));
        return {header,
                layout,
                name,
                identity,
                count,
                base::Bytes(read.bytes.begin(),
                            read.bytes.begin() + static_cast<std::ptrdiff_t>(common)),
                std::move(metadata)};
    }

    void check_scope(const Inventory &inventory) const {
        if (inventory.scope_ != scope_) {
            throw InvalidObservation(ObservationFault::wrong_catalog);
        }
    }

  public:
    explicit Catalog(folder &source, KindReaders readers,
                     MappedVersionPolicy mapped_versions = MappedVersionPolicy::supported_only)
        : folder_(source), readers_(std::move(readers)), mapped_versions_(mapped_versions) {}

    Catalog(const Catalog &) = delete;
    Catalog &operator=(const Catalog &) = delete;
    Catalog(Catalog &&) = delete;
    Catalog &operator=(Catalog &&) = delete;

    Inventory scan() const {
        Inventory inventory(scope_);
        std::map<files::PhysicalFile, std::uint64_t> temporary_aliases;
        for (const auto &leftover : folder_.leftovers()) {
            try {
                ++temporary_aliases[Access::identity_of_temporary(folder_, leftover.temporary)];
            } catch (
                const files::NotFound &) { /* A concurrently removed temporary entry is absent. */
            }
        }
        auto entries = folder_.entries();
        std::ranges::sort(
            entries, [](const auto &a, const auto &b) { return Access::compare_names(a, b) < 0; });
        for (const auto &name : entries) {
            if (auto ascii = Access::ascii_name(name); ascii && detail::operational_name(*ascii)) {
                continue;
            }
            std::optional<OpenedFile<file>> opened;
            std::optional<Read> read;
            try {
                opened.emplace(Access::open_read(folder_, name));
                read.emplace(bounded_read(opened->file));
            } catch (const files::NotFound &) {
                continue;
            }
            if (read->result.check == HeaderCheck::not_ours) {
                continue;
            }
            if (read->result.check != HeaderCheck::good) {
                auto kind = ProblemKind::damaged_header;
                switch (read->result.check) {
                case HeaderCheck::unknown_kind:
                    kind = ProblemKind::unknown_kind;
                    break;
                case HeaderCheck::unknown_major:
                    kind = ProblemKind::unknown_major;
                    break;
                case HeaderCheck::unknown_role:
                    kind = ProblemKind::unknown_role;
                    break;
                case HeaderCheck::bad_role:
                    kind = ProblemKind::invalid_role;
                    break;
                default:
                    break;
                }
                auto problem = detail::problem(kind);
                problem.names.push_back(name);
                problem.header_check = read->result.check;
                problem.header_detail = read->result.detail;
                inventory.unassigned_.push_back(std::move(problem));
                continue;
            }
            // Reader exceptions are deliberately outside the disappearing-name catch.
            auto observed = known(name, opened->physical, opened->names, *read);
            detail::InventoryBuilder::add(inventory, std::move(observed));
        }
        detail::InventoryBuilder::finish(inventory);
        for (auto &database : inventory.databases_) {
            // Builder owns mutable construction. Alias checks append via that same boundary.
            for (const auto &observed : database.files()) {
                const auto total = detail::raw(observed.names);
                const auto found = temporary_aliases.find(observed.physical);
                const auto discounted = found == temporary_aliases.end() ? 0 : found->second;
                if (observed.metadata.lifetime == Lifetime::written && total > 1 &&
                    total - 1 > discounted) {
                    detail::InventoryBuilder::add_problem(
                        database, detail::problem(ProblemKind::second_name_on_written_file,
                                                  std::array{&observed}));
                }
            }
            detail::InventoryBuilder::sort_problems(database);
        }
        if constexpr (requires { folder_.prune_expired_identities(); }) {
            folder_.prune_expired_identities();
        }
        return inventory;
    }

    ScanSelection scan_and_select(const DatabaseSelector &selector) const {
        auto inventory = scan();
        auto selection = inventory.select(selector);
        return {std::move(inventory), std::move(selection)};
    }

    LookupResult<file> lookup(const Inventory &inventory, DatabaseId database_id, FileId file_id,
                              LookupPolicy policy = LookupPolicy::strict) const {
        check_scope(inventory);
        const auto *database = inventory.database(database_id);
        if (!database) {
            return {LookupState::unknown_file};
        }
        std::vector<const KnownFile *> observations;
        for (const auto &item : database->files()) {
            if (item.header.file == file_id) {
                observations.push_back(&item);
            }
        }
        if (observations.empty()) {
            return {LookupState::unknown_file};
        }
        const auto *observed = observations.front();
        if (policy == LookupPolicy::strict && observations.size() != 1) {
            return {LookupState::conflicted};
        }
        for (const auto *alias : observations) {
            if (alias->physical != observed->physical ||
                alias->common_bytes != observed->common_bytes) {
                return {LookupState::conflicted};
            }
        }
        for (const auto &problem : database->problems()) {
            if ((problem.kind == ProblemKind::role_conflict ||
                 problem.kind == ProblemKind::coordinate_conflict ||
                 problem.kind == ProblemKind::role_owner_mismatch) &&
                std::ranges::find(problem.files, file_id) != problem.files.end()) {
                // Inventory deliberately reports aliases as role/coordinate
                // conflicts too. Ignore only that exact one-identity group,
                // never a genuinely competing role or malformed owner.
                if (policy == LookupPolicy::same_physical_aliases && observations.size() > 1 &&
                    problem.kind != ProblemKind::role_owner_mismatch && problem.files.size() == 1) {
                    continue;
                }
                return {LookupState::conflicted};
            }
        }
        std::optional<OpenedFile<file>> selected;
        std::optional<KnownFile> fresh;
        for (const auto *alias : observations) {
            std::optional<OpenedFile<file>> opened;
            std::optional<Read> read;
            try {
                opened.emplace(Access::open_read(folder_, alias->name));
                if (opened->physical != alias->physical) {
                    return {LookupState::changed};
                }
                read.emplace(bounded_read(opened->file));
            } catch (const files::NotFound &) {
                return {LookupState::missing};
            }
            if (read->result.check != HeaderCheck::good) {
                return {LookupState::invalid_header, {}, {}, std::move(read->result)};
            }
            const auto common =
                static_cast<std::size_t>(detail::raw(read->result.layout->common.count));
            if (common != alias->common_bytes.size() ||
                !std::equal(alias->common_bytes.begin(), alias->common_bytes.end(),
                            read->bytes.begin())) {
                return {LookupState::changed};
            }
            auto checked = known(alias->name, opened->physical, opened->names, *read);
            if (!selected) {
                selected = std::move(opened);
                fresh = std::move(checked);
            } else if (checked.metadata.check != fresh->metadata.check ||
                       checked.metadata.lifetime != fresh->metadata.lifetime ||
                       checked.metadata.closed_contents != fresh->metadata.closed_contents) {
                return {LookupState::changed};
            }
        }
        return {LookupState::found, std::move(selected), std::move(fresh)};
    }

    template <class WriteBody>
        requires std::same_as<std::invoke_result_t<WriteBody &, file &, const HeaderLayout &>, void>
    Created create_file(const NamingContext &context, const CommonHeader &header,
                        base::ByteView kind_header, WriteBody &&write_body) {
        if (context.handle.database != header.database || context.handle.unit != header.unit ||
            context.handle.parents != header.parents) {
            throw InvalidHeaderArgument(HeaderArgumentFault::identity_mismatch);
        }
        if (header.parents.size() > 1) {
            throw InvalidHeaderArgument(HeaderArgumentFault::unsupported_parent_count);
        }
        if ((header.role == FileRole::root_journal && !header.parents.empty()) ||
            (header.role == FileRole::unit_journal && header.parents.empty()) ||
            std::ranges::find(header.parents, header.unit) != header.parents.end()) {
            throw InvalidHeaderArgument(HeaderArgumentFault::bad_role);
        }
        auto encoded = encode_header(header, kind_header, readers_.registry());
        auto name = Access::name_from_ascii(name_of(context.stem, header).text());
        const auto outcome = folder_.create(name, [&](file &candidate) {
            candidate.append(encoded.bytes);
            std::invoke(write_body, candidate, std::as_const(encoded.layout));
        });
        return {outcome, std::move(name), encoded.layout,
                outcome == files::Creation::created ? std::optional(header.file) : std::nullopt};
    }

    template <class Prepare>
        requires files::TemporaryFolder<folder> && std::invocable<Prepare &, file &> &&
                 (!std::is_reference_v<std::invoke_result_t<Prepare &, file &>>) &&
                 (std::is_void_v<std::invoke_result_t<Prepare &, file &>> ||
                  std::move_constructible<std::invoke_result_t<Prepare &, file &>>)
    std::invoke_result_t<Prepare &, file &> with_temporary_file(const NamingContext &context,
                                                                const CommonHeader &header,
                                                                Prepare &&prepare) {
        if (context.handle.database != header.database || context.handle.unit != header.unit ||
            context.handle.parents != header.parents) {
            throw InvalidHeaderArgument(HeaderArgumentFault::identity_mismatch);
        }
        const auto target = Access::name_from_ascii(name_of(context.stem, header).text());
        return folder_.with_temporary_file(target, std::forward<Prepare>(prepare));
    }

    template <class Prepare>
        requires files::ReplaceableFolder<folder> &&
                 std::same_as<std::invoke_result_t<Prepare &, file &, const KnownFile &>, void>
    files::ReplacementReport replace_file(const Inventory &inventory, DatabaseId database_id,
                                          FileId file_id, Prepare &&prepare) {
        auto opened = lookup(inventory, database_id, file_id, LookupPolicy::strict);
        if (opened.state != LookupState::found) {
            throw ReplacementRefused(opened.state);
        }
        const auto observed = *opened.metadata;
        if (observed.names.has_other_names()) {
            throw ReplacementRefused(LookupState::conflicted);
        }
        if (observed.metadata.check != KindCheck::good) {
            throw ReplacementRefused(LookupState::invalid_header);
        }
        return folder_.replace(observed.name, observed.physical, [&](file &candidate) {
            // The owner supplies a complete image. Catalog alone revalidates
            // its envelope, retaining exact original opaque common bytes.
            std::invoke(prepare, candidate, std::as_const(observed));
            const auto read = bounded_read(candidate);
            if (read.result.check != HeaderCheck::good) {
                throw ReplacementRefused(LookupState::invalid_header);
            }
            const auto common =
                static_cast<std::size_t>(detail::raw(read.result.layout->common.count));
            if (common != observed.common_bytes.size() || *read.result.header != observed.header ||
                read.result.layout->common.from != observed.layout.common.from ||
                read.result.layout->common.count != observed.layout.common.count ||
                read.result.layout->kind.from != observed.layout.kind.from ||
                read.result.layout->kind.count != observed.layout.kind.count ||
                read.result.layout->body != observed.layout.body ||
                !std::equal(observed.common_bytes.begin(), observed.common_bytes.end(),
                            read.bytes.begin())) {
                throw ReplacementRefused(LookupState::changed);
            }
            const auto checked =
                known(observed.name, candidate.physical(), candidate.names(), read);
            if (checked.metadata.check != KindCheck::good) {
                throw ReplacementRefused(LookupState::invalid_header);
            }
        });
    }

    std::vector<files::Leftover> leftovers_of(const Inventory &inventory, DatabaseId database_id,
                                              UnitId unit) const {
        check_scope(inventory);
        const auto *database = inventory.database(database_id);
        if (!database || !database->info().stem || !database->root_journal()) {
            return {};
        }
        const auto ancestry = database->parents_of(unit);
        if (ancestry.state != ParentState::agreed) {
            return {};
        }
        if (std::ranges::any_of(database->problems(), [&](const auto &problem) {
                return (problem.kind == ProblemKind::role_owner_mismatch ||
                        problem.kind == ProblemKind::role_conflict) &&
                       std::ranges::find(problem.units, unit) != problem.units.end();
            })) {
            return {};
        }
        const auto parents = detail::normalized(ancestry.lists.front());
        std::vector<files::Leftover> result;
        for (const auto &leftover : folder_.leftovers()) {
            std::optional<Read> read;
            try {
                auto temporary = Access::open_temporary(folder_, leftover.temporary);
                read.emplace(bounded_read(temporary, ReadExtent::common_only));
            } catch (const files::NotFound &) {
                continue;
            }
            if (read->result.check != HeaderCheck::good) {
                continue;
            }
            const auto &header = *read->result.header;
            if (header.database != database_id || header.unit != unit ||
                detail::normalized(header.parents) != parents) {
                continue;
            }
            const auto target =
                Access::name_from_ascii(name_of(*database->info().stem, header).text());
            if (Access::compare_names(target, leftover.made_for) == 0) {
                result.push_back(leftover);
            }
        }
        std::ranges::sort(result, [](const auto &a, const auto &b) {
            return a.temporary.native().native() < b.temporary.native().native();
        });
        return result;
    }
};
} // namespace gyldan::catalog
