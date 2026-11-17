#pragma once
#include <map>
#include <memory>
#include <set>
#include <span>
#include <gyldan/catalog/file_access.h>
#include <gyldan/catalog/kind_readers.h>

namespace gyldan::catalog {
template <class Traits> class Catalog;
enum class ProblemKind {
    damaged_header,
    unknown_kind,
    unknown_major,
    unknown_role,
    invalid_role,
    kind_metadata_damaged,
    kind_metadata_unsupported,
    missing_kind_reader,
    duplicate_file_id,
    missing_parent_handle,
    foreign_parent_handle,
    parent_list_conflict,
    repeated_parent,
    noncanonical_parent_order,
    unsupported_parent_count,
    self_parent,
    parent_cycle,
    missing_root_journal,
    role_conflict,
    role_owner_mismatch,
    coordinate_conflict,
    name_mismatch,
    invalid_database_stem,
    second_name_on_written_file
};

struct Problem {
    ProblemKind kind;
    std::vector<FileId> files;
    std::vector<UnitId> units;
    std::vector<files::FileName> names;
    std::optional<HeaderCheck> header_check;
    std::optional<HeaderDetail> header_detail;
    std::optional<KindProblem> kind_detail;
};

struct KnownFile {
    CommonHeader header;
    HeaderLayout layout;
    files::FileName name;
    files::PhysicalFile physical;
    files::NameCount names;
    base::Bytes common_bytes;
    KindMetadata metadata;
};
enum class Completeness { complete, incomplete };
enum class ParentState { unknown_unit, agreed, conflicted };

struct ParentObservation {
    ParentState state;
    std::vector<std::vector<UnitId>> lists;
    std::vector<FileId> supporting_files;
};

struct DatabaseInfo {
    DatabaseId database;
    std::optional<DatabaseStem> stem;
    std::optional<files::FileName> root_journal;
    std::vector<Problem> problems;
};

namespace detail {
struct ObservationScope {};
struct InventoryBuilder;

inline bool name_less(const files::FileName &a, const files::FileName &b) {
    return a.native().native() < b.native().native();
}

inline Problem problem(ProblemKind kind, std::span<const KnownFile *const> participants = {}) {
    Problem result{kind, {}, {}, {}, {}, {}, {}};
    for (const auto *item : participants) {
        result.files.push_back(item->header.file);
        result.units.push_back(item->header.unit);
        result.names.push_back(item->name);
    }
    std::ranges::sort(result.files);
    result.files.erase(std::unique(result.files.begin(), result.files.end()), result.files.end());
    std::ranges::sort(result.units);
    result.units.erase(std::unique(result.units.begin(), result.units.end()), result.units.end());
    std::ranges::sort(result.names, name_less);
    result.names.erase(std::unique(result.names.begin(), result.names.end()), result.names.end());
    return result;
}

inline bool problem_less(const Problem &a, const Problem &b) {
    if (a.kind != b.kind) {
        return a.kind < b.kind;
    }
    if (a.files != b.files) {
        return a.files < b.files;
    }
    if (a.units != b.units) {
        return a.units < b.units;
    }
    return std::lexicographical_compare(a.names.begin(), a.names.end(), b.names.begin(),
                                        b.names.end(), name_less);
}
} // namespace detail

class DatabaseFiles {
    friend struct detail::InventoryBuilder;
    DatabaseId database_;
    std::vector<KnownFile> files_;
    std::vector<UnitId> units_;
    std::vector<Problem> problems_;
    std::optional<DatabaseStem> stem_;

    explicit DatabaseFiles(DatabaseId database) : database_(database) {}

    template <class Predicate> std::vector<KnownFile> matching(Predicate predicate) const {
        std::vector<KnownFile> result;
        for (const auto &file : files_) {
            if (predicate(file)) {
                result.push_back(file);
            }
        }
        return result;
    }

  public:
    DatabaseId database() const noexcept {
        return database_;
    }

    DatabaseInfo info() const {
        auto root = root_journal();
        return {database_, stem_, root ? std::optional(root->name) : std::nullopt, problems_};
    }

    std::span<const UnitId> units() const noexcept {
        return units_;
    }

    std::span<const KnownFile> files() const noexcept {
        return files_;
    }

    std::span<const Problem> problems() const noexcept {
        return problems_;
    }

    std::vector<KnownFile> files_of(UnitId unit) const {
        return matching([&](const auto &file) { return file.header.unit == unit; });
    }

    ParentObservation parents_of(UnitId unit) const {
        ParentObservation result{ParentState::unknown_unit, {}, {}};
        std::optional<std::vector<UnitId>> agreed;
        for (const auto &file : files_) {
            if (file.header.unit == unit) {
                result.lists.push_back(file.header.parents);
                result.supporting_files.push_back(file.header.file);
                const auto parents = detail::normalized(file.header.parents);
                if (!agreed) {
                    agreed = parents;
                    result.state = ParentState::agreed;
                } else if (*agreed != parents) {
                    result.state = ParentState::conflicted;
                }
            }
        }
        return result;
    }

    std::optional<KnownFile> find(FileId id) const {
        auto found = matching([&](const auto &file) { return file.header.file == id; });
        if (found.size() != 1) {
            return {};
        }
        return found.front();
    }

    std::optional<KnownFile> root_journal() const {
        auto found =
            matching([](const auto &file) { return file.header.role == FileRole::root_journal; });
        if (found.size() != 1 || !find(found.front().header.file)) {
            return {};
        }
        const auto unit = found.front().header.unit;
        if (std::ranges::any_of(files_, [&](const auto &file) {
                return file.header.unit == unit && file.header.role == FileRole::unit_journal;
            })) {
            return {};
        }
        return found.front();
    }

    std::optional<KnownFile> root(UnitId unit) const {
        auto found = matching([&](const auto &file) {
            return file.header.unit == unit && file.header.role == FileRole::unit_root;
        });
        if (found.size() != 1 || !find(found.front().header.file)) {
            return {};
        }
        return found.front();
    }

    std::vector<KnownFile> journals(UnitId unit) const {
        return matching([&](const auto &file) {
            return file.header.unit == unit && (file.header.role == FileRole::root_journal ||
                                                file.header.role == FileRole::unit_journal);
        });
    }

    std::vector<KnownFile> segments(UnitId unit) const {
        return matching([&](const auto &file) {
            return file.header.unit == unit && file.header.role == FileRole::unit_segment;
        });
    }

    Completeness completeness() const noexcept {
        return std::ranges::all_of(problems_,
                                   [](const auto &problem) {
                                       return problem.kind == ProblemKind::name_mismatch ||
                                              problem.kind == ProblemKind::invalid_database_stem;
                                   })
                   ? Completeness::complete
                   : Completeness::incomplete;
    }
};
enum class SelectionState { selected, not_found, ambiguous, conflicted, invalid_entry_point };

struct Selection {
    SelectionState state;
    std::optional<DatabaseId> database;
    std::vector<Problem> problems;
};

class DatabaseSelector {
  public:
    enum class Mode { only_database, by_id, by_stem, by_root_journal };

  private:
    Mode mode_;
    std::optional<DatabaseId> id_;
    std::optional<DatabaseStem> stem_;
    std::optional<files::FileName> name_;

    DatabaseSelector(Mode mode, std::optional<DatabaseId> id, std::optional<DatabaseStem> stem,
                     std::optional<files::FileName> name)
        : mode_(mode), id_(id), stem_(std::move(stem)), name_(std::move(name)) {}
    friend class Inventory;

  public:
    static DatabaseSelector only_database() {
        return {Mode::only_database, {}, {}, {}};
    }

    static DatabaseSelector by_id(DatabaseId id) {
        return {Mode::by_id, id, {}, {}};
    }

    static DatabaseSelector by_stem(DatabaseStem stem) {
        return {Mode::by_stem, {}, std::move(stem), {}};
    }

    static DatabaseSelector by_root_journal(files::FileName name) {
        return {Mode::by_root_journal, {}, {}, std::move(name)};
    }
};

class Inventory {
    template <class> friend class Catalog;
    friend struct detail::InventoryBuilder;
    std::shared_ptr<const detail::ObservationScope> scope_;
    std::vector<DatabaseFiles> databases_;
    std::vector<Problem> unassigned_;

    explicit Inventory(std::shared_ptr<const detail::ObservationScope> scope)
        : scope_(std::move(scope)) {}

  public:
    std::span<const DatabaseFiles> databases() const noexcept {
        return databases_;
    }

    std::span<const Problem> unassigned() const noexcept {
        return unassigned_;
    }

    const DatabaseFiles *database(DatabaseId id) const noexcept {
        for (const auto &item : databases_) {
            if (item.database() == id) {
                return &item;
            }
        }
        return nullptr;
    }

    Selection select(const DatabaseSelector &selector) const {
        using Mode = DatabaseSelector::Mode;
        std::vector<Problem> diagnostics = unassigned_;
        for (const auto &item : databases_) {
            diagnostics.insert(diagnostics.end(), item.problems().begin(), item.problems().end());
        }
        std::ranges::sort(diagnostics, detail::problem_less);
        std::vector<const DatabaseFiles *> candidates;
        for (const auto &item : databases_) {
            bool matches = selector.mode_ == Mode::only_database;
            if (selector.mode_ == Mode::by_id) {
                matches = item.database() == *selector.id_;
            }
            if (selector.mode_ == Mode::by_stem) {
                matches = item.info().stem == selector.stem_;
            }
            if (selector.mode_ == Mode::by_root_journal) {
                matches = std::ranges::any_of(item.files(), [&](const auto &file) {
                    return file.name == *selector.name_ &&
                           file.header.role == FileRole::root_journal;
                });
            }
            if (matches) {
                candidates.push_back(&item);
            }
        }
        if (candidates.empty()) {
            auto state = SelectionState::not_found;
            if (selector.mode_ == Mode::by_root_journal) {
                const auto has_name = [&](const auto &problem) {
                    return std::ranges::find(problem.names, *selector.name_) != problem.names.end();
                };
                if (std::ranges::any_of(unassigned_, has_name) ||
                    std::ranges::any_of(databases_, [&](const auto &item) {
                        return std::ranges::any_of(item.files(), [&](const auto &file) {
                            return file.name == *selector.name_;
                        });
                    })) {
                    state = SelectionState::invalid_entry_point;
                }
            }
            if (selector.mode_ == Mode::only_database && !unassigned_.empty()) {
                state = SelectionState::conflicted;
            }
            return {state, {}, std::move(diagnostics)};
        }
        if (candidates.size() > 1) {
            return {SelectionState::ambiguous, {}, std::move(diagnostics)};
        }
        const auto &selected = *candidates.front();
        const auto conflicting = std::ranges::any_of(selected.problems(), [](const auto &problem) {
            return problem.kind == ProblemKind::role_conflict ||
                   problem.kind == ProblemKind::coordinate_conflict ||
                   problem.kind == ProblemKind::duplicate_file_id ||
                   problem.kind == ProblemKind::role_owner_mismatch;
        });
        if (!selected.root_journal() || conflicting ||
            (selector.mode_ == Mode::only_database && !unassigned_.empty())) {
            return {SelectionState::conflicted, {}, std::move(diagnostics)};
        }
        return {SelectionState::selected, selected.database(), std::move(diagnostics)};
    }
};

struct ScanSelection {
    Inventory inventory;
    Selection selection;
};

namespace detail {
struct InventoryBuilder {
    static void add_problem(DatabaseFiles &database, Problem problem) {
        database.problems_.push_back(std::move(problem));
    }

    static void sort_problems(DatabaseFiles &database) {
        std::ranges::sort(database.problems_, problem_less);
    }

    static void add(Inventory &inventory, KnownFile file) {
        auto found = std::ranges::find_if(inventory.databases_, [&](const auto &item) {
            return item.database_ == file.header.database;
        });
        if (found == inventory.databases_.end()) {
            inventory.databases_.push_back(DatabaseFiles(file.header.database));
            found = inventory.databases_.end() - 1;
        }
        found->files_.push_back(std::move(file));
    }

    static void finish(Inventory &inventory) {
        for (auto &database : inventory.databases_) {
            std::ranges::sort(database.files_, [](const auto &a, const auto &b) {
                if (a.header.unit != b.header.unit) {
                    return a.header.unit < b.header.unit;
                }
                if (a.header.file != b.header.file) {
                    return a.header.file < b.header.file;
                }
                return name_less(a.name, b.name);
            });
            for (const auto &file : database.files_) {
                database.units_.push_back(file.header.unit);
            }
            database.units_ = normalized(std::move(database.units_));
        }
        for (auto &database : inventory.databases_) {
            validate(database, inventory.databases_);
        }
        std::ranges::sort(inventory.databases_,
                          [](const auto &a, const auto &b) { return a.database_ < b.database_; });
        std::ranges::sort(inventory.unassigned_, problem_less);
    }

    static void validate(DatabaseFiles &database, const std::vector<DatabaseFiles> &all) {
        auto &problems = database.problems_;
        auto report = [&](ProblemKind kind, const std::vector<const KnownFile *> &participants) {
            problems.push_back(problem(kind, participants));
        };
        std::map<FileId, std::vector<const KnownFile *>> ids;
        std::map<UnitId, std::vector<const KnownFile *>> units;
        std::vector<const KnownFile *> root_journals;
        for (const auto &file : database.files_) {
            ids[file.header.file].push_back(&file);
            units[file.header.unit].push_back(&file);
            if (file.header.role == FileRole::root_journal) {
                root_journals.push_back(&file);
            }
            if ((file.header.role == FileRole::root_journal && !file.header.parents.empty()) ||
                (file.header.role == FileRole::unit_journal && file.header.parents.empty())) {
                report(ProblemKind::role_owner_mismatch, {&file});
            }
            if (file.metadata.check != KindCheck::good) {
                const auto kind = file.metadata.problem &&
                                          file.metadata.problem->issue == KindIssue::missing_reader
                                      ? ProblemKind::missing_kind_reader
                                      : (file.metadata.check == KindCheck::damaged
                                             ? ProblemKind::kind_metadata_damaged
                                             : ProblemKind::kind_metadata_unsupported);
                auto diagnostic = problem(kind, std::array{&file});
                diagnostic.kind_detail = file.metadata.problem;
                problems.push_back(std::move(diagnostic));
            }
            if (file.header.parents.size() > 1) {
                report(ProblemKind::unsupported_parent_count, {&file});
            }
            auto ordered = file.header.parents;
            std::ranges::sort(ordered);
            if (std::adjacent_find(ordered.begin(), ordered.end()) != ordered.end()) {
                report(ProblemKind::repeated_parent, {&file});
            }
            if (!std::ranges::is_sorted(file.header.parents)) {
                report(ProblemKind::noncanonical_parent_order, {&file});
            }
        }
        for (const auto &[id, items] : ids) {
            static_cast<void>(id);
            if (items.size() > 1) {
                report(ProblemKind::duplicate_file_id, items);
            }
        }
        if (root_journals.empty()) {
            report(ProblemKind::missing_root_journal, {});
        }
        if (root_journals.size() > 1) {
            report(ProblemKind::role_conflict, root_journals);
        }
        if (root_journals.size() == 1) {
            auto text = NativeNames::ascii_name(root_journals.front()->name);
            if (text && text->ends_with(".jrnl")) {
                try {
                    database.stem_ = DatabaseStem::from_text(
                        std::string_view(*text).substr(0, text->size() - 5));
                } catch (const InvalidName &) {
                    report(ProblemKind::invalid_database_stem, root_journals);
                }
            } else {
                report(ProblemKind::invalid_database_stem, root_journals);
            }
        }
        std::map<UnitId, std::vector<UnitId>> edges;
        for (const auto &[unit, items] : units) {
            std::map<WorkingSetId, std::vector<const KnownFile *>> roots;
            std::vector<const KnownFile *> journals;
            const auto parents = normalized(items.front()->header.parents);
            bool disagreement = false;
            for (const auto *file : items) {
                if (file->header.role == FileRole::unit_root) {
                    roots[*file->header.coordinates.working_set()].push_back(file);
                }
                if (file->header.role == FileRole::unit_journal ||
                    file->header.role == FileRole::root_journal) {
                    journals.push_back(file);
                }
                if (normalized(file->header.parents) != parents) {
                    disagreement = true;
                }
                const bool is_root_unit =
                    root_journals.size() == 1 && unit == root_journals.front()->header.unit;
                if ((is_root_unit && (!file->header.parents.empty() ||
                                      file->header.role == FileRole::unit_journal)) ||
                    (!is_root_unit && root_journals.size() == 1 && file->header.parents.empty())) {
                    report(ProblemKind::role_owner_mismatch, {file});
                }
                for (auto parent : normalized(file->header.parents)) {
                    edges[unit].push_back(parent);
                    if (parent == unit) {
                        report(ProblemKind::self_parent, {file});
                    }
                    if (!units.contains(parent)) {
                        auto missing =
                            problem(ProblemKind::missing_parent_handle, std::array{file});
                        for (const auto &other : all) {
                            if (other.database_ != database.database_ &&
                                std::ranges::find(other.units_, parent) != other.units_.end()) {
                                missing.kind = ProblemKind::foreign_parent_handle;
                            }
                        }
                        missing.units.push_back(parent);
                        std::ranges::sort(missing.units);
                        missing.units.erase(std::unique(missing.units.begin(), missing.units.end()),
                                            missing.units.end());
                        problems.push_back(std::move(missing));
                    }
                }
            }
            if (disagreement) {
                report(ProblemKind::parent_list_conflict, items);
            }
            for (const auto &[working_set, candidates] : roots) {
                static_cast<void>(working_set);
                if (candidates.size() > 1) {
                    report(ProblemKind::role_conflict, candidates);
                }
            }
            if (journals.size() > 1) {
                report(ProblemKind::role_conflict, journals);
            }
            std::map<std::pair<WorkingSetId, SegmentNumber>, std::vector<const KnownFile *>>
                segments;
            for (const auto *file : items) {
                if (file->header.role == FileRole::unit_segment) {
                    segments[{*file->header.coordinates.working_set(),
                              *file->header.coordinates.segment_number()}]
                        .push_back(file);
                }
            }
            for (const auto &[coordinate, files] : segments) {
                static_cast<void>(coordinate);
                if (files.size() > 1) {
                    report(ProblemKind::coordinate_conflict, files);
                }
            }
        }
        // Iterative traversal: hostile chains must not exhaust the C++ stack.
        // Starting from each unit reports all members of an observed cycle,
        // without making a conflicting parent observation look agreed.
        std::set<UnitId> cyclic;
        for (const auto &[start, items] : units) {
            static_cast<void>(items);
            std::vector<UnitId> pending;
            if (auto found = edges.find(start); found != edges.end()) {
                pending = found->second;
            }
            std::set<UnitId> visited;
            while (!pending.empty()) {
                auto at = pending.back();
                pending.pop_back();
                if (at == start) {
                    cyclic.insert(start);
                    break;
                }
                if (!visited.insert(at).second) {
                    continue;
                }
                if (auto found = edges.find(at); found != edges.end()) {
                    pending.insert(pending.end(), found->second.begin(), found->second.end());
                }
            }
        }
        if (!cyclic.empty()) {
            std::vector<const KnownFile *> participants;
            for (const auto &file : database.files_) {
                if (cyclic.contains(file.header.unit)) {
                    participants.push_back(&file);
                }
            }
            report(ProblemKind::parent_cycle, participants);
        }
        if (database.stem_) {
            for (const auto &file : database.files_) {
                const auto expected =
                    NativeNames::name_from_ascii(name_of(*database.stem_, file.header).text());
                if (expected != file.name) {
                    report(ProblemKind::name_mismatch, {&file});
                }
            }
        }
        std::ranges::sort(problems, problem_less);
    }
};
} // namespace detail
} // namespace gyldan::catalog
