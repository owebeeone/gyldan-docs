// Model-only provider seam; copies of a handle share provider state.
#pragma once
#include <gyldan/base/tree_layout.h>
#include <cstddef>
#include <map>
#include <memory>
#include <set>
#include <string_view>
#include <utility>
#include "gyldan/core/condition.h"
#include "gyldan/core/cursor.h"
#include "gyldan/core/history.h"
#include "gyldan/core/migration.h"
#include "gyldan/core/query_order.h"

namespace gyldan::core {
struct ModelTraits : FoundationTraits {
    using value_type = Value;
    using key_type = Key;
    using condition_type = Condition;
    using version_type = Version;
    using database_identity_type = DatabaseIdentity;
    using initial_property_type = InitialProperty;
    using property_reading_type = PropertyReading;
    using property_definition_type = PropertyDefinition;
    using cursor_type = InstanceCursor;
    using history_cursor_type = HistoryCursor;
    using layer_change_type = LayerChange;
    using property_ref_type = PropertyRef;
    using view_identity_type = ViewIdentity;
};
template <class Traits = ModelTraits> class BasicHandle;

namespace detail {
struct ReadCapture;
}

template <class Traits = ModelTraits> class HandleProvider {
  public:
    using value_type = typename Traits::value_type;
    using key_type = typename Traits::key_type;
    using condition_type = typename Traits::condition_type;
    using Uuid = typename Traits::uuid_type;
    using Version = typename Traits::version_type;
    using DatabaseIdentity = typename Traits::database_identity_type;
    using InitialProperty = typename Traits::initial_property_type;
    using PropertyReading = typename Traits::property_reading_type;
    using PropertyDefinition = typename Traits::property_definition_type;
    using InstanceCursor = typename Traits::cursor_type;
    using HistoryCursor = typename Traits::history_cursor_type;
    using LayerChange = typename Traits::layer_change_type;
    using PropertyRef = typename Traits::property_ref_type;
    using ViewIdentity = typename Traits::view_identity_type;
    using handle_type = BasicHandle<Traits>;
    virtual ~HandleProvider() = default;
    virtual Uuid uuid() const = 0;
    virtual Uuid database_uuid() const = 0;
    virtual DatabaseIdentity database() const = 0;
    virtual std::string label() const = 0;
    virtual Version version() const = 0;
    virtual Pinning pinning() const = 0;
    virtual ClosureState closure() const = 0;
    virtual ViewIdentity view_identity() const = 0;
    virtual handle_type at(ChangeNumber change) const = 0;
    virtual handle_type at(const Version &view) const = 0;
    virtual handle_type fixed() const = 0;
    virtual handle_type snapshot(SnapshotState state) const = 0;
    virtual handle_type ancestor(const Uuid &handle) const = 0;
    virtual handle_type ancestor(const std::vector<Uuid> &path) const = 0;
    virtual handle_type create_handle(const std::vector<std::pair<handle_type, HandleMode>> &links,
                                      base::TreeLayout layout) = 0;
    virtual handle_type create_handle(HandleMode mode, base::TreeLayout layout) = 0;

    virtual handle_type child_by_id(const Uuid &id) const {
        for (const auto &child : children()) {
            if (child.uuid() == id) {
                return child;
            }
        }
        throw KeyError(KeyFault::unknown_instance);
    }

    virtual std::vector<handle_type> children() const = 0;
    virtual void close() = 0;
    virtual InTransaction in_transaction() const = 0;
    virtual std::optional<TransactionInfo> transaction_info() const = 0;
    virtual void set_migration_runner(std::shared_ptr<MigrationRunner> runner) = 0;
    virtual void install_migrations() = 0;
    virtual bool ensure_migrated(const Uuid &instance) = 0;
    virtual std::size_t run_migrations(const Uuid &concept_id) = 0;
    virtual PreparedMigration prepare_schema_change(const MigrationProposal &proposal) const = 0;
    virtual MigrationAssessment check_migrations(const PreparedMigration &prepared,
                                                  const MigrationReportSink &sink) const = 0;
    virtual void stage_schema_change(Uuid, const PreparedMigration &,
                                     const MigrationAssessment &) {
        require_outside_migration_callback();
        throw StateError(StateFault::migration_token_stale);
    }
    virtual void start_transaction() = 0;
    virtual ChangeNumber commit() = 0;
    virtual void rollback() = 0;
    virtual Uuid concept_of(const Uuid &instance) const = 0;
    virtual std::optional<Uuid> try_find_concept(std::string_view name) const = 0;
    virtual std::string concept_name(const Uuid &concept_id) const = 0;
    virtual Uuid create_instance(const Uuid &concept_id, std::string_view name,
                                 const std::vector<InitialProperty> &initial) = 0;
    virtual Uuid create_property_definition(const Uuid &owner, std::string_view name,
                                            const std::vector<InitialProperty> &initial) = 0;
    virtual bool concept_is_a(const Uuid &concept_id, const Uuid &ancestor) const = 0;
    virtual std::optional<value_type> try_get(const Uuid &instance, std::string_view property,
                                              const key_type &key) const = 0;
    virtual PropertyReading reading(const Uuid &instance, std::string_view property) const = 0;
    virtual void set(const Uuid &instance, std::string_view property, const key_type &key,
                     const value_type &value) = 0;
    virtual void move_map_entry(const Uuid &, std::string_view, const key_type &,
                                const value_type &) {
        throw StateError(StateFault::no_provider);
    }
    virtual void remove(const Uuid &instance, std::string_view property, const key_type &key) = 0;
    virtual std::vector<key_type> keys(const Uuid &instance, std::string_view property) const = 0;
    virtual std::vector<key_type> ordered_map_keys(const Uuid &, std::string_view) const {
        throw StateError(StateFault::no_provider);
    }
    virtual std::vector<PropertyDefinition>
    own_property_definitions(const Uuid &concept_id) const = 0;
    virtual std::vector<PropertyDefinition>
    all_property_definitions(const Uuid &concept_id) const = 0;
    virtual std::optional<PropertyDefinition>
    property_definition(const Uuid &concept_id, std::string_view property) const = 0;
    virtual std::optional<value_type> try_get_store(std::string_view property,
                                                    const key_type &key) const = 0;
    virtual void set_store(std::string_view property, const key_type &key,
                           const value_type &value) = 0;
    virtual InstanceCursor instances_of(const Uuid &concept_id) const = 0;
    virtual InstanceCursor find(const Uuid &concept_id, const condition_type &condition,
                                QueryOrder order = {}) const = 0;
    // The identities instances_of and find return, in the same order, without
    // the cursor's schema metadata. A provider may answer them more cheaply;
    // the defaults read the cursors.
    virtual std::vector<Uuid> instance_ids(const Uuid &concept_id) const {
        return identities(instances_of(concept_id));
    }
    virtual std::vector<Uuid> find_ids(const Uuid &concept_id,
                                       const condition_type &condition) const {
        return identities(find(concept_id, condition));
    }
    virtual std::optional<LayerChange> previous_transaction(ChangeNumber before) const = 0;
    virtual std::optional<LayerChange> next_transaction(ChangeNumber after) const = 0;
    virtual HistoryCursor instance_history(const Uuid &instance) const = 0;
    virtual HistoryCursor instance_history(const Uuid &instance, const Uuid &layer) const = 0;
    virtual HistoryCursor instance_history(const Uuid &instance, const std::vector<Uuid> &path) const = 0;
    virtual HistoryCursor property_history(const PropertyRef &property) const = 0;
    virtual HistoryCursor property_history(const PropertyRef &property, const Uuid &layer) const = 0;
    virtual HistoryCursor property_history(const PropertyRef &property, const std::vector<Uuid> &path) const = 0;
    virtual LayerChange last_change(const Uuid &instance) const = 0;
    virtual std::optional<LayerChange> change_before(const Uuid &instance,
                                                     const LayerChange &before) const = 0;
    virtual std::vector<LayerChange>
    changes_touching(const std::vector<PropertyRef> &selection) const = 0;
    virtual std::vector<PropertyRef> changed_properties(const LayerChange &change) const = 0;
    // Instances created by one change, including any created with no slot set.
    virtual std::vector<Uuid> created_instances(const LayerChange &change) const = 0;
    virtual ChangeNumber merge_to_parent(const std::vector<PropertyRef> &selection) = 0;
    virtual ChangeNumber merge_all_to_parent() = 0;
    virtual ChangeNumber merge_to_parent(const std::vector<PropertyRef> &selection,
                                         const handle_type &destination) = 0;
    virtual ChangeNumber merge_all_to_parent(const handle_type &destination) = 0;

  private:
    friend struct detail::ReadCapture;
    // First local history coordinate at one captured path, for each
    // requested identity present there. Providers may batch the lookup.
    virtual std::map<Uuid, LayerChange>
    local_changes(const std::set<Uuid> &instances, const std::vector<Uuid> &path) const {
        std::map<Uuid, LayerChange> result;
        for (const auto &instance : instances) {
            try {
                auto cursor = instance_history(instance, path);
                if (const auto entry = cursor.current()) {
                    result.emplace(instance, entry->source);
                }
            } catch (const KeyError &error) {
                if (error.reason() != KeyFault::unknown_instance) {
                    throw;
                }
            }
        }
        return result;
    }

    virtual handle_type capture_for_read(SnapshotState state) const = 0;
    virtual handle_type capture_schema_for_read(const Uuid &) const {
        return capture_for_read(SnapshotState::committed);
    }
    virtual void materialize_for_read(const Uuid &instance) const = 0;

    static std::vector<Uuid> identities(InstanceCursor cursor) {
        std::vector<Uuid> found;
        while (const auto row = cursor.next()) {
            found.push_back(row->instance_uuid());
        }
        return found;
    }
};

template <class Traits> class BasicHandle {
  public:
    using value_type = typename Traits::value_type;
    using key_type = typename Traits::key_type;
    using condition_type = typename Traits::condition_type;
    using Uuid = typename Traits::uuid_type;
    using Version = typename Traits::version_type;
    using DatabaseIdentity = typename Traits::database_identity_type;
    using InitialProperty = typename Traits::initial_property_type;
    using PropertyReading = typename Traits::property_reading_type;
    using PropertyDefinition = typename Traits::property_definition_type;
    using InstanceCursor = typename Traits::cursor_type;
    using HistoryCursor = typename Traits::history_cursor_type;
    using LayerChange = typename Traits::layer_change_type;
    using PropertyRef = typename Traits::property_ref_type;
    using ViewIdentity = typename Traits::view_identity_type;
    using handle_type = BasicHandle;

    explicit BasicHandle(std::shared_ptr<HandleProvider<Traits>> provider)
        : provider_(std::move(provider)) {
        if (!provider_) {
            throw StateError(StateFault::no_provider);
        }
    }

    Uuid uuid() const {
        return provider().uuid();
    }

    Uuid database_uuid() const {
        return provider().database_uuid();
    }

    DatabaseIdentity database() const {
        return provider().database();
    }

    std::string label() const {
        return provider().label();
    }

    Version version() const {
        return provider().version();
    }

    Pinning pinning() const {
        return provider().pinning();
    }

    ClosureState closure() const {
        return provider().closure();
    }

    ViewIdentity view_identity() const {
        return provider().view_identity();
    }

    handle_type at(ChangeNumber change) const {
        return provider().at(change);
    }

    handle_type at(const Version &view) const {
        return provider().at(view);
    }

    handle_type fixed() const {
        return provider().fixed();
    }

    handle_type snapshot(SnapshotState state = SnapshotState::visible) const {
        return provider().snapshot(state);
    }

    handle_type ancestor(const Uuid &handle) const {
        return provider().ancestor(handle);
    }

    handle_type ancestor(const std::vector<Uuid> &path) const {
        return provider().ancestor(path);
    }

    std::vector<Branch> branches() const {
        return version().branches();
    }

    handle_type create_handle(const std::vector<std::pair<handle_type, HandleMode>> &links,
                              base::TreeLayout layout = {}) {
        return provider().create_handle(links, layout);
    }

    handle_type create_handle(HandleMode mode, base::TreeLayout layout = {}) {
        return provider().create_handle(mode, layout);
    }

    handle_type child_by_id(const Uuid &id) const {
        return provider().child_by_id(id);
    }

    std::vector<handle_type> children() const {
        return provider().children();
    }

    void close() {
        return provider().close();
    }

    InTransaction in_transaction() const {
        return provider().in_transaction();
    }

    std::optional<TransactionInfo> transaction_info() const {
        return provider().transaction_info();
    }

    void install_migrations() {
        provider().install_migrations();
    }

    bool ensure_migrated(const Uuid &instance) {
        return provider().ensure_migrated(instance);
    }

    std::size_t run_migrations(const Uuid &concept_id) {
        return provider().run_migrations(concept_id);
    }

    void set_migration_runner(std::shared_ptr<MigrationRunner> runner) {
        provider().set_migration_runner(std::move(runner));
    }

    PreparedMigration prepare_schema_change(const MigrationProposal &proposal) const {
        return provider().prepare_schema_change(proposal);
    }

    MigrationAssessment check_migrations(const PreparedMigration &prepared,
                                         const MigrationReportSink &sink = {}) const {
        return provider().check_migrations(prepared, sink);
    }

    void stage_schema_change(Uuid expected_attempt, const PreparedMigration &prepared,
                             const MigrationAssessment &assessment) {
        provider().stage_schema_change(expected_attempt, prepared, assessment);
    }

    void start_transaction() {
        return provider().start_transaction();
    }

    ChangeNumber commit() {
        return provider().commit();
    }

    void rollback() {
        return provider().rollback();
    }

    Uuid concept_of(const Uuid &instance) const {
        return provider().concept_of(instance);
    }

    std::optional<Uuid> try_find_concept(std::string_view name) const {
        return provider().try_find_concept(name);
    }

    std::string concept_name(const Uuid &concept_id) const {
        return provider().concept_name(concept_id);
    }

    Uuid create_instance(const Uuid &concept_id, std::string_view name,
                         const std::vector<InitialProperty> &initial = {}) {
        return provider().create_instance(concept_id, name, initial);
    }

    Uuid create_property_definition(const Uuid &owner, std::string_view name,
                                    const std::vector<InitialProperty> &initial) {
        return provider().create_property_definition(owner, name, initial);
    }

    bool concept_is_a(const Uuid &concept_id, const Uuid &ancestor) const {
        return provider().concept_is_a(concept_id, ancestor);
    }

    std::optional<value_type> try_get(const Uuid &instance, std::string_view property,
                                      const key_type &key = key_type::none()) const {
        return provider().try_get(instance, property, key);
    }

    PropertyReading reading(const Uuid &instance, std::string_view property) const {
        return provider().reading(instance, property);
    }

    void set(const Uuid &instance, std::string_view property, const key_type &key,
             const value_type &value) {
        return provider().set(instance, property, key, value);
    }

    void move_map_entry(const Uuid &instance, std::string_view property, const key_type &key,
                        const value_type &value) {
        provider().move_map_entry(instance, property, key, value);
    }

    void remove(const Uuid &instance, std::string_view property,
                const key_type &key = key_type::none()) {
        return provider().remove(instance, property, key);
    }

    std::vector<key_type> keys(const Uuid &instance, std::string_view property) const {
        return provider().keys(instance, property);
    }

    std::vector<key_type> ordered_map_keys(const Uuid &instance, std::string_view property) const {
        return provider().ordered_map_keys(instance, property);
    }

    std::vector<PropertyDefinition> own_property_definitions(const Uuid &concept_id) const {
        return provider().own_property_definitions(concept_id);
    }

    std::vector<PropertyDefinition> all_property_definitions(const Uuid &concept_id) const {
        return provider().all_property_definitions(concept_id);
    }

    std::optional<PropertyDefinition> property_definition(const Uuid &concept_id,
                                                          std::string_view property) const {
        return provider().property_definition(concept_id, property);
    }

    std::optional<value_type> try_get_store(std::string_view property,
                                            const key_type &key = key_type::none()) const {
        return provider().try_get_store(property, key);
    }

    void set_store(std::string_view property, const key_type &key, const value_type &value) {
        return provider().set_store(property, key, value);
    }

    InstanceCursor instances_of(const Uuid &concept_id) const {
        return provider().instances_of(concept_id);
    }

    InstanceCursor find(const Uuid &concept_id, const condition_type &condition,
                        QueryOrder order = {}) const {
        return provider().find(concept_id, condition, std::move(order));
    }

    std::vector<Uuid> instance_ids(const Uuid &concept_id) const {
        return provider().instance_ids(concept_id);
    }

    std::vector<Uuid> find_ids(const Uuid &concept_id, const condition_type &condition) const {
        return provider().find_ids(concept_id, condition);
    }

    std::optional<LayerChange> previous_transaction(ChangeNumber before) const {
        return provider().previous_transaction(before);
    }

    std::optional<LayerChange> next_transaction(ChangeNumber after) const {
        return provider().next_transaction(after);
    }

    HistoryCursor instance_history(const Uuid &instance, const Uuid &layer) const {
        return provider().instance_history(instance, layer);
    }

    HistoryCursor instance_history(const Uuid &instance, const std::vector<Uuid> &path) const {
        return provider().instance_history(instance, path);
    }

    HistoryCursor instance_history(const Uuid &instance) const {
        return provider().instance_history(instance);
    }

    HistoryCursor property_history(const PropertyRef &property, const Uuid &layer) const {
        return provider().property_history(property, layer);
    }

    HistoryCursor property_history(const PropertyRef &property, const std::vector<Uuid> &path) const {
        return provider().property_history(property, path);
    }

    HistoryCursor property_history(const PropertyRef &property) const {
        return provider().property_history(property);
    }

    LayerChange last_change(const Uuid &instance) const {
        return provider().last_change(instance);
    }

    std::optional<LayerChange> change_before(const Uuid &instance,
                                             const LayerChange &before) const {
        return provider().change_before(instance, before);
    }

    std::vector<LayerChange> changes_touching(const std::vector<PropertyRef> &selection) const {
        return provider().changes_touching(selection);
    }

    std::vector<PropertyRef> changed_properties(const LayerChange &change) const {
        return provider().changed_properties(change);
    }

    std::vector<Uuid> created_instances(const LayerChange &change) const {
        return provider().created_instances(change);
    }

    ChangeNumber merge_to_parent(const std::vector<PropertyRef> &selection) {
        return provider().merge_to_parent(selection);
    }

    ChangeNumber merge_to_parent(const std::vector<PropertyRef> &selection,
                                 const handle_type &destination) {
        return provider().merge_to_parent(selection, destination);
    }

    ChangeNumber merge_all_to_parent(const handle_type &destination) {
        return provider().merge_all_to_parent(destination);
    }

    ChangeNumber merge_all_to_parent() {
        return provider().merge_all_to_parent();
    }

    value_type get(const Uuid &instance, std::string_view property,
                   const key_type &key = key_type::none()) const {
        auto value = try_get(instance, property, key);
        if (!value) {
            throw KeyError(KeyFault::missing_value);
        }
        return std::move(*value);
    }

    Uuid find_concept(std::string_view name) const {
        auto value = try_find_concept(name);
        if (!value) {
            throw KeyError(KeyFault::unknown_concept);
        }
        return *value;
    }

    friend bool operator==(const BasicHandle &a, const BasicHandle &b) {
        // Even self-comparison traverses provider guards (closed session/fork).
        if (a.database() != b.database() || a.uuid() != b.uuid() || a.pinning() != b.pinning()) {
            return false;
        }
        return a.pinning() == Pinning::live || a.version() == b.version();
    }

  private:
    friend struct detail::ReadCapture;

    HandleProvider<Traits> &provider() const {
        if (!provider_) {
            throw StateError(StateFault::no_provider);
        }
        return *provider_;
    }

    std::shared_ptr<HandleProvider<Traits>> provider_;
};

namespace detail {
// Pin one coherent view for a read on an existing handle, including retained state.
struct ReadCapture {
    template <class Traits>
    static BasicHandle<Traits> from(const BasicHandle<Traits> &handle,
                                   SnapshotState state = SnapshotState::visible) {
        return handle.provider().capture_for_read(state);
    }

    template <class Traits>
    static BasicHandle<Traits> schema(const BasicHandle<Traits> &handle,
                                     const typename BasicHandle<Traits>::Uuid &concept_id) {
        return handle.provider().capture_schema_for_read(concept_id);
    }

    template <class Traits>
    static std::map<Uuid, LayerChange> local_changes(const BasicHandle<Traits> &handle,
                                                     const std::set<Uuid> &instances,
                                                     const std::vector<Uuid> &path) {
        return handle.provider().local_changes(instances, path);
    }

    template <class Traits>
    static void materialize(const BasicHandle<Traits> &handle, const Uuid &instance) {
        handle.provider().materialize_for_read(instance);
    }
};
} // namespace detail

using Handle = BasicHandle<>;
} // namespace gyldan::core
