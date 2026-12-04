#pragma once
#include <algorithm>
#include <optional>
#include <span>
#include <tuple>
#include <utility>
#include <vector>
#include <gyldan/bplus_tree/fixed_keys.h>
#include <gyldan/bplus_tree/nodes.h>

namespace gyldan::bplus_tree {
template <class Binding, class KeyPolicy, class Value, class Capacity = StandardCapacity>
    requires store::HeldValue<Value, typename Binding::Store>
class BPlusTree {
  public:
    using B = Binding;
    using S = typename B::Store;
    static_assert(base::StoreObject<store::Held<S, Value>> && alignof(store::Held<S, Value>) <= 8);
    using Ref = typename B::Ref;
    using Node = detail::Node<S>;
    static_assert(base::StoreObject<Node> && std::is_standard_layout_v<Node> &&
                  std::is_trivially_destructible_v<Node>);
    using NodeRef = typename S::template fixed_ref<Node>;
    using Probe = typename KeyPolicy::Probe;
    using InsertKey = typename KeyPolicy::InsertKey;
    using ValueType = Value;
    using Key = typename KeyPolicy::View;
    using Mutation = typename B::Mutation;

  private:
    struct Capacities {
        std::uint64_t leaf;
        std::uint64_t branch;

        constexpr auto positions() const noexcept {
            return 2 + 2 * std::max(leaf, branch);
        }
    };

    template <class Context> static Capacities capacities(const Context &context) {
        if constexpr (std::same_as<Capacity, RuntimeCapacity>) {
            const auto options = context.node_options();
            if (!options.valid()) {
                throw InvalidTreeUse(TreeFault::invalid_capacity);
            }
            return {options.node_size, options.node_size + 1};
        } else {
            static_cast<void>(context);
            constexpr Capacities fixed{base::NumberAccess::raw(Capacity::leaf),
                                       base::NumberAccess::raw(Capacity::branch)};
            static_assert(fixed.leaf >= 2 && fixed.branch >= 3);
            static_assert(std::max(fixed.leaf, fixed.branch) <=
                          (std::numeric_limits<std::uint64_t>::max() - 2) / 2);
            return fixed;
        }
    }

    static Capacities capacities(const Node &node) noexcept {
        return {node.leaf_capacity.value(), node.branch_capacity.value()};
    }

    static auto capacity(const Node &node) noexcept {
        return node.level.value() == 0 ? node.leaf_capacity.value()
                                       : node.branch_capacity.value();
    }

    struct Entry {
        Ref key;
        Ref value;
    };

    struct Image {
        NodeRef ref;
        const Node *descriptor;
        detail::Buffer<Entry> entries{};
        detail::Buffer<NodeRef> children{};
        detail::Buffer<Ref> fences{};
        NodeRef next{};
        // Key and data slot contents as last read from or written to storage. Positions past
        // the end of each list hold null.
        detail::Buffer<Ref> stored_keys{};
        detail::Buffer<Ref> stored_data{};

        bool leaf() const noexcept {
            return descriptor->level.value() == 0;
        }

        std::size_t count() const noexcept {
            return leaf() ? entries.size() : children.size();
        }
    };

  public:
    class StoredRoot;

    class Root {
        friend class BPlusTree;
        friend class StoredRoot;
        NodeRef top_{};
        Height height_ = Height::of(0);
        EntryCount count_ = EntryCount::of(0);

        Root(NodeRef top, Height height, EntryCount count)
            : top_(std::move(top)), height_(height), count_(count) {}

      public:
        Root() = default;

        ~Root() {}

        bool is_empty() const noexcept {
            return top_.is_null();
        }

        Height height() const noexcept {
            return height_;
        }

        EntryCount size() const noexcept {
            return count_;
        }

        friend bool operator==(const Root &, const Root &) = default;
    };

    class StoredRoot {
        friend struct store::LayoutAccess;
        typename S::template stored_fixed_ref<Node> top_{};
        detail::Word height_{};
        detail::Word count_{};

        void clone_word(const StoredRoot &source) noexcept {
            store::LayoutAccess::clone_field(top_, source.top_);
            height_ = source.height_;
            count_ = source.count_;
        }

      public:
        StoredRoot() = default;
        StoredRoot(const StoredRoot &) = delete;
        StoredRoot &operator=(const StoredRoot &) = delete;

        template <class Context> Root load(const Context &context) const {
            Root result(top_.load(context.storage()), Height::of(height_.value()),
                        EntryCount::of(count_.value()));
            validate(context, result);
            return result;
        }

        struct Prepared {
            store::PreparedWrite<S, typename S::template stored_fixed_ref<Node>> top;
            store::PreparedWrite<S, detail::Word> height;
            store::PreparedWrite<S, detail::Word> count;

            void install() && noexcept {
                std::move(top).install();
                std::move(height).install();
                std::move(count).install();
            }
        };

        template <class Context>
        static Prepared prepare(const Context &context, store::FieldSlot<S, StoredRoot> field,
                                const Root &root) {
            validate(context, root);
            return {field.member(&StoredRoot::top_).prepare(root.top_),
                    field.member(&StoredRoot::height_)
                        .prepare(detail::Word(base::NumberAccess::raw(root.height_))),
                    field.member(&StoredRoot::count_)
                        .prepare(detail::Word(base::NumberAccess::raw(root.count_)))};
        }
    };

    struct Inserted {
        Root root;
        Insertion outcome;
    };

    struct Erased {
        Root root;
        Erasure outcome;
    };

    static Root empty() {
        return {};
    }

    static EntryCount size(const Root &root) noexcept {
        return root.size();
    }

  private:
    static SlotId position(const Node &node, std::uint64_t offset) {
        if (offset >= capacities(node).positions()) {
            detail::damaged();
        }
        return SlotId::at(detail::checked_add(node.first.value(), offset));
    }

    static SlotId key_position(const Node &node, std::size_t index) {
        return position(node, 2 + index);
    }

    static SlotId data_position(const Node &node, std::size_t index) {
        const auto counts = capacities(node);
        return position(node, 2 + std::max(counts.leaf, counts.branch) + index);
    }

    template <class Context>
    static const Node *open(const Context &context, NodeRef ref, TreeId owner,
                            std::uint64_t level) {
        if (ref.is_null() || level > 63) {
            detail::damaged();
        }
        const auto *node = detail::checked_target([&] { return ref.read(context.storage()); });
        if (node->domain.load(context.storage()) != context.domain_reference()) {
            throw InvalidTreeUse(TreeFault::foreign_domain);
        }
        const auto counts = capacities(context);
        if (node->policy.value() != KeyPolicy::tag || node->level.value() != level ||
            node->leaf_capacity.value() != counts.leaf ||
            node->branch_capacity.value() != counts.branch ||
            node->value_size.value() != sizeof(store::Held<S, Value>) ||
            node->owner.value() != base::NumberAccess::raw(owner) || node->first.value() == 0 ||
            node->first.value() > std::numeric_limits<std::uint64_t>::max() - counts.positions()) {
            detail::damaged();
        }
        return node;
    }

    template <class Context>
    static std::size_t occupancy(const Context &context, const Node &node) {
        const auto count =
            B::template load<detail::Word>(context, context.get(position(node, 0))).value();
        if (count > capacity(node) || count > std::numeric_limits<std::size_t>::max()) {
            detail::damaged();
        }
        return static_cast<std::size_t>(count);
    }

    template <class Context> static Ref required(const Context &context, SlotId slot) {
        auto value = context.get(slot);
        if (value.is_null()) {
            detail::damaged();
        }
        return value;
    }

    template <class Context> static void validate(const Context &context, const Root &root) {
        context.validate();
        const auto height = base::NumberAccess::raw(root.height_);
        const auto count = base::NumberAccess::raw(root.count_);
        if (root.is_empty()) {
            if (height != 0 || count != 0) {
                detail::damaged();
            }
        } else {
            if (height == 0 || height > 64 || count == 0) {
                detail::damaged();
            }
            const auto *node = open(context, root.top_, context.owner(), height - 1);
            const auto occupied = occupancy(context, *node);
            if (occupied == 0 || (height > 1 && occupied < 2)) {
                detail::damaged();
            }
            if ((height == 1 && occupied != count) || occupied > count) {
                detail::damaged();
            }
        }
    }

    template <class Context>
    static Image image(const Context &context, NodeRef ref, TreeId owner, std::uint64_t level) {
        Image result{ref, open(context, ref, owner, level)};
        const auto count = occupancy(context, *result.descriptor);
        if (level == 0) {
            result.next = context.get(position(*result.descriptor, 1)).template as<Node>();
            for (std::size_t i = 0; i < count; ++i) {
                result.entries.push_back({required(context, key_position(*result.descriptor, i)),
                                          required(context, data_position(*result.descriptor, i))});
                result.stored_keys.push_back(result.entries.back().key);
                result.stored_data.push_back(result.entries.back().value);
            }
        } else {
            for (std::size_t i = 0; i < count; ++i) {
                result.stored_data.push_back(
                    required(context, data_position(*result.descriptor, i)));
                result.children.push_back(result.stored_data.back().template as<Node>());
                if (i != 0) {
                    result.fences.push_back(
                        required(context, key_position(*result.descriptor, i - 1)));
                    result.stored_keys.push_back(result.fences.back());
                }
            }
        }
        return result;
    }

    static Image create(Mutation &operation, TreeId owner, std::uint64_t level) {
        const auto counts = capacities(operation);
        const auto domain = operation.ensure_domain();
        const auto first = operation.reserve(ReservationCount::of(counts.positions()));
        auto made = S::template fixed_ref<Node>::create(operation.storage(), [&](Node &node) {
            node.policy = KeyPolicy::tag;
            node.level = level;
            node.leaf_capacity = counts.leaf;
            node.branch_capacity = counts.branch;
            node.value_size = sizeof(store::Held<S, Value>);
            node.owner = base::NumberAccess::raw(owner);
            node.first = base::NumberAccess::raw(first);
        });
        made.object.slot(&Node::domain).store(domain);
        return {made.ref, made.ref.read(operation.storage())};
    }

    static void set_if_changed(Mutation &operation, SlotId slot, Ref ref) {
        if (operation.get(slot) != ref) {
            operation.set(slot, std::move(ref));
        }
    }

    static void set_if_differs(Mutation &operation, SlotId slot, Ref &stored, Ref wanted) {
        if (stored != wanted) {
            stored = wanted;
            operation.set(slot, std::move(wanted));
        }
    }

    // Compares against the slot contents the image last read or wrote, so only positions that
    // change are resolved through the binding. Positions past both the stored and the new
    // occupancy are null before and after and are not visited.
    static void write(Mutation &operation, Image &node) {
        const auto &descriptor = *node.descriptor;
        const auto old = operation.get(position(descriptor, 0));
        if (old.is_null() ||
            B::template load<detail::Word>(operation, old).value() != node.count()) {
            operation.set(position(descriptor, 0),
                          B::capture(operation.storage(), detail::Word(node.count())));
        }
        set_if_changed(operation, position(descriptor, 1), node.next.template as<std::byte>());
        const auto leaf = node.leaf();
        const auto keys = leaf ? node.entries.size() : node.fences.size();
        const auto data = leaf ? node.entries.size() : node.children.size();
        const auto used = std::max({keys, data, node.stored_keys.size(), node.stored_data.size()});
        node.stored_keys.resize(used);
        node.stored_data.resize(used);
        for (std::size_t i = 0; i < used; ++i) {
            set_if_differs(operation, key_position(descriptor, i), node.stored_keys[i],
                           i < keys ? (leaf ? node.entries[i].key : node.fences[i]) : Ref{});
            set_if_differs(operation, data_position(descriptor, i), node.stored_data[i],
                           i < data ? (leaf ? node.entries[i].value
                                            : node.children[i].template as<std::byte>())
                                    : Ref{});
        }
        node.stored_keys.resize(keys);
        node.stored_data.resize(data);
    }

    static void retire(Mutation &operation, const Image &node) {
        // Unused suffix positions have no binding. Retire only the occupied
        // positions so a large sparse node does not require a capacity scan.
        const auto &descriptor = *node.descriptor;
        set_if_changed(operation, position(descriptor, 0), Ref{});
        set_if_changed(operation, position(descriptor, 1), Ref{});
        for (std::size_t i = 0; i < node.stored_keys.size(); ++i) {
            operation.set(key_position(descriptor, i), Ref{});
        }
        for (std::size_t i = 0; i < node.stored_data.size(); ++i) {
            operation.set(data_position(descriptor, i), Ref{});
        }
    }

    template <class Context>
    static std::size_t lower(const Context &context, const Node &node, std::size_t count,
                             const Probe &probe, bool branch) {
        std::size_t first = 0;
        while (first < count) {
            const auto middle = first + (count - first) / 2;
            const auto ordering =
                KeyPolicy::order(context, probe, required(context, key_position(node, middle)));
            if (ordering > 0 || (branch && ordering == 0)) {
                first = middle + 1;
            } else {
                count = middle;
            }
        }
        return first;
    }

    struct Split {
        NodeRef left;
        NodeRef right;
        Ref fence;
    };

    static Split finish_insert(Mutation &operation, TreeId owner, Image &node) {
        const auto level = node.descriptor->level.value();
        if (node.count() <= capacity(*node.descriptor)) {
            write(operation, node);
            return {node.ref, {}, {}};
        }
        auto right = create(operation, owner, level);
        const auto pivot = (node.count() + 1) / 2;
        Ref fence;
        if (level == 0) {
            right.entries.assign(node.entries.begin() + static_cast<std::ptrdiff_t>(pivot),
                                 node.entries.end());
            node.entries.resize(pivot);
            fence = right.entries.front().key;
            right.next = node.next;
            node.next = right.ref;
        } else {
            fence = node.fences[pivot - 1];
            right.children.assign(node.children.begin() + static_cast<std::ptrdiff_t>(pivot),
                                  node.children.end());
            right.fences.assign(node.fences.begin() + static_cast<std::ptrdiff_t>(pivot),
                                node.fences.end());
            node.children.resize(pivot);
            node.fences.resize(pivot - 1);
        }
        write(operation, node);
        write(operation, right);
        return {node.ref, right.ref, fence};
    }

    struct PathEntry {
        Image node;
        std::size_t child;
    };

    static detail::Buffer<PathEntry> path(Mutation &operation, TreeId owner, const Root &root,
                                          const Probe &probe, Image &leaf) {
        detail::Buffer<PathEntry> result;
        auto at = root.top_;
        auto level = base::NumberAccess::raw(root.height_) - 1;
        while (level != 0) {
            auto node = image(operation, at, owner, level);
            if (node.children.empty()) {
                detail::damaged();
            }
            const auto index = lower(operation, *node.descriptor, node.fences.size(), probe, true);
            at = node.children[index];
            result.push_back({std::move(node), index});
            --level;
        }
        leaf = image(operation, at, owner, 0);
        return result;
    }

    static void predecessor_link(Mutation &operation, TreeId owner,
                                 const detail::Buffer<PathEntry> &ancestors, NodeRef next) {
        for (auto step = ancestors.rbegin(); step != ancestors.rend(); ++step) {
            if (step->child == 0) {
                continue;
            }
            auto at = step->node.children[step->child - 1];
            auto level = step->node.descriptor->level.value() - 1;
            auto node = image(operation, at, owner, level);
            while (level != 0) {
                if (node.children.empty()) {
                    detail::damaged();
                }
                at = node.children.back();
                node = image(operation, at, owner, --level);
            }
            node.next = next;
            write(operation, node);
            return;
        }
    }

    static void remove_child(Image &parent, std::size_t index) {
        parent.children.erase(parent.children.begin() + static_cast<std::ptrdiff_t>(index));
        if (!parent.fences.empty()) {
            parent.fences.erase(parent.fences.begin() +
                                static_cast<std::ptrdiff_t>(index == 0 ? 0 : index - 1));
        }
    }

    static void merge(Mutation &operation, Image &left, const Image &right, Ref fence) {
        if (left.leaf()) {
            left.entries.insert(left.entries.end(), right.entries.begin(), right.entries.end());
            left.next = right.next;
        } else {
            left.fences.push_back(fence);
            left.fences.insert(left.fences.end(), right.fences.begin(), right.fences.end());
            left.children.insert(left.children.end(), right.children.begin(), right.children.end());
        }
        write(operation, left);
        retire(operation, right);
    }

  public:
    template <class Context> class Cursor {
        friend class BPlusTree;
        const Context *context_;
        NodeRef leaf_;
        std::size_t index_;
        std::uint64_t epoch_;
        std::uint64_t limit_;
        bool exact_;

        Cursor(const Context &context, NodeRef leaf, std::size_t index, std::uint64_t limit,
               bool exact = false)
            : context_(&context), leaf_(std::move(leaf)), index_(index), epoch_(context.epoch()),
              limit_(limit), exact_(exact) {}

        void check() const {
            context_->validate();
            if (context_->epoch() != epoch_) {
                throw InvalidTreeUse(TreeFault::invalidated);
            }
        }

        const Node *current() const {
            check();
            if (leaf_.is_null()) {
                throw InvalidTreeUse(TreeFault::at_end);
            }
            const auto *node = open(*context_, leaf_, context_->owner(), 0);
            if (index_ >= occupancy(*context_, *node)) {
                detail::damaged();
            }
            return node;
        }

      public:
        ~Cursor() {}

        bool at_end() const {
            check();
            return leaf_.is_null();
        }

        Key key() const {
            return KeyPolicy::view(*context_,
                                   required(*context_, key_position(*current(), index_)));
        }

        Value value() const {
            return B::template load<Value>(*context_,
                                           required(*context_, data_position(*current(), index_)));
        }

        Ref key_reference() const {
            return required(*context_, key_position(*current(), index_));
        }

        void next() {
            const auto *node = current();
            if (limit_ == 0) {
                detail::damaged();
            }
            --limit_;
            ++index_;
            if (index_ == occupancy(*context_, *node)) {
                leaf_ = context_->get(position(*node, 1)).template as<Node>();
                index_ = 0;
                if (!leaf_.is_null()) {
                    if (limit_ == 0 ||
                        occupancy(*context_, *open(*context_, leaf_, context_->owner(), 0)) == 0) {
                        detail::damaged();
                    }
                } else if (exact_ && limit_ != 0) {
                    detail::damaged();
                }
            }
        }
    };

    template <class Context>
    static Cursor<Context> lower_bound(const Context &context, const Root &root,
                                       const Probe &probe) {
        validate(context, root);
        if (root.is_empty()) {
            return Cursor<Context>(context, {}, 0, 0);
        }
        auto at = root.top_;
        auto level = base::NumberAccess::raw(root.height_) - 1;
        while (level != 0) {
            const auto *node = open(context, at, context.owner(), level);
            const auto count = occupancy(context, *node);
            if (count == 0) {
                detail::damaged();
            }
            const auto index = lower(context, *node, count - 1, probe, true);
            at = required(context, data_position(*node, index)).template as<Node>();
            --level;
        }
        const auto *node = open(context, at, context.owner(), 0);
        const auto count = occupancy(context, *node);
        if (count == 0) {
            detail::damaged();
        }
        auto index = lower(context, *node, count, probe, false);
        if (index == count) {
            at = context.get(position(*node, 1)).template as<Node>();
            index = 0;
        }
        return Cursor<Context>(context, at, index, base::NumberAccess::raw(root.count_));
    }

    template <class Context>
    static Cursor<Context> begin(const Context &context, const Root &root) {
        validate(context, root);
        auto at = root.top_;
        auto level = base::NumberAccess::raw(root.height_);
        while (level > 1) {
            const auto *node = open(context, at, context.owner(), level - 1);
            if (occupancy(context, *node) == 0) {
                detail::damaged();
            }
            at = required(context, data_position(*node, 0)).template as<Node>();
            --level;
        }
        return Cursor<Context>(context, at, 0, base::NumberAccess::raw(root.count_), true);
    }
    template <class Context>
    static auto begin(Context &&, const Root &)
        requires(!std::is_lvalue_reference_v<Context>)
    = delete;
    template <class Context>
    static auto lower_bound(Context &&, const Root &, const Probe &)
        requires(!std::is_lvalue_reference_v<Context>)
    = delete;

    template <class Context>
    static std::optional<Value> find(const Context &context, const Root &root, const Probe &probe) {
        const auto cursor = lower_bound(context, root, probe);
        if (!cursor.at_end() && KeyPolicy::order(context, probe, cursor.key_reference()) == 0) {
            return cursor.value();
        }
        return std::nullopt;
    }

    template <class Context, class Visit>
    static void for_each(const Context &context, const Root &root, Visit &&visit) {
        auto cursor = begin(context, root);
        while (!cursor.at_end()) {
            visit(cursor.key(), cursor.value());
            cursor.next();
        }
    }

    template <class Context> class NodeView {
        friend class BPlusTree;
        const Context *context_;
        NodeRef ref_;
        std::uint64_t level_;

        NodeView(const Context &context, NodeRef ref, std::uint64_t level)
            : context_(&context), ref_(ref), level_(level) {}

        const Node *descriptor() const {
            return open(*context_, ref_, context_->owner(), level_);
        }

      public:
        ~NodeView() {}

        NodeRef reference() const {
            return ref_;
        }

        Height level() const {
            return Height::of(level_);
        }

        EntryCount count() const {
            return EntryCount::of(occupancy(*context_, *descriptor()));
        }

        SlotId first_slot() const {
            return SlotId::at(descriptor()->first.value());
        }

        Key key(SlotPosition index) const {
            const auto i = base::NumberAccess::raw(index);
            const auto count = base::NumberAccess::raw(this->count());
            if (i >= count || (level_ != 0 && i + 1 >= count)) {
                detail::damaged();
            }
            return KeyPolicy::view(
                *context_,
                required(*context_, key_position(*descriptor(), static_cast<std::size_t>(i))));
        }

        NodeRef child(SlotPosition index) const {
            const auto i = base::NumberAccess::raw(index);
            if (level_ == 0 || i >= base::NumberAccess::raw(count())) {
                detail::damaged();
            }
            return required(*context_, data_position(*descriptor(), static_cast<std::size_t>(i)))
                .template as<Node>();
        }
    };

    template <class Context, class Visit>
    static void for_each_node(const Context &context, const Root &root, Visit &&visit) {
        validate(context, root);
        const auto walk = [&](auto &&self, NodeRef at, std::uint64_t level) -> void {
            NodeView<Context> view(context, at, level);
            if (level == 0) {
                visit(view);
                return;
            }
            const auto child_count = view.count();
            if (child_count == EntryCount::of(0)) {
                detail::damaged();
            }
            visit(view);
            for (std::uint64_t i = 0; i < base::NumberAccess::raw(child_count); ++i) {
                self(self, view.child(SlotPosition::of(i)), level - 1);
            }
        };
        if (!root.is_empty()) {
            walk(walk, root.top_, base::NumberAccess::raw(root.height_) - 1);
        }
    }

    template <class Context>
    static detail::Buffer<NodeView<Context>> path_to(const Context &context, const Root &root,
                                                     const Probe &probe) {
        validate(context, root);
        detail::Buffer<NodeView<Context>> result;
        if (root.is_empty()) {
            return result;
        }
        auto at = root.top_;
        auto level = base::NumberAccess::raw(root.height_) - 1;
        while (true) {
            const auto *node = open(context, at, context.owner(), level);
            result.push_back(NodeView<Context>(context, at, level));
            if (level == 0) {
                break;
            }
            const auto count = occupancy(context, *node);
            if (count == 0) {
                detail::damaged();
            }
            at = required(context,
                          data_position(*node, lower(context, *node, count - 1, probe, true)))
                     .template as<Node>();
            --level;
        }
        return result;
    }

    template <class Context>
    static auto path_to(Context &&, const Root &, const Probe &)
        requires(!std::is_lvalue_reference_v<Context>)
    = delete;

  private:
    static Root finish_new_entry(Mutation &operation, TreeId owner, const Root &root,
                                 Image &leaf, detail::Buffer<PathEntry> &ancestors,
                                 std::size_t index, Entry entry, std::uint64_t count) {
        operation.touch(owner);
        if (root.is_empty()) {
            auto first = create(operation, owner, 0);
            first.entries.push_back(entry);
            write(operation, first);
            return Root(first.ref, Height::of(1), EntryCount::of(count));
        }
        leaf.entries.insert(leaf.entries.begin() + static_cast<std::ptrdiff_t>(index), entry);
        auto split = finish_insert(operation, owner, leaf);
        for (auto step = ancestors.rbegin(); step != ancestors.rend(); ++step) {
            auto &node = step->node;
            if (!split.right.is_null()) {
                node.children.insert(node.children.begin() +
                                         static_cast<std::ptrdiff_t>(step->child + 1),
                                     split.right);
                node.fences.insert(node.fences.begin() +
                                       static_cast<std::ptrdiff_t>(step->child),
                                   split.fence);
            }
            split = finish_insert(operation, owner, node);
        }
        if (split.right.is_null()) {
            return Root(root.top_, root.height_, EntryCount::of(count));
        }
        auto top = create(operation, owner, base::NumberAccess::raw(root.height_));
        top.children = {split.left, split.right};
        top.fences = {split.fence};
        write(operation, top);
        return Root(top.ref, Height::of(base::NumberAccess::raw(root.height_) + 1),
                    EntryCount::of(count));
    }

    template <class PrepareKey>
    static Inserted prepare_with(Mutation &operation, TreeId owner, const Root &root,
                                 const Probe &probe, PrepareKey &&new_key, const Value &value) {
        try {
            // Scope supplies tree identity while all reads go through the shared staged session.
            Scope scoped(operation, owner);
            validate(scoped, root);
            Image leaf{{}, nullptr};
            detail::Buffer<PathEntry> ancestors;
            std::size_t index = 0;
            if (!root.is_empty()) {
                ancestors = path(operation, owner, root, probe, leaf);
                index = lower(operation, *leaf.descriptor, leaf.entries.size(), probe, false);
                if (index < leaf.entries.size() &&
                    KeyPolicy::order(operation, probe, leaf.entries[index].key) == 0) {
                    leaf.entries[index].value = B::capture(operation.storage(), value);
                    operation.touch(owner);
                    write(operation, leaf);
                    return {root, Insertion::assigned};
                }
            }
            const auto count = detail::checked_add(base::NumberAccess::raw(root.count_), 1);
            const auto key = new_key();
            const auto held_value = B::capture(operation.storage(), value);
            return {finish_new_entry(operation, owner, root, leaf, ancestors, index,
                                     {key, held_value}, count),
                    Insertion::inserted};
        } catch (...) {
            operation.fail();
            throw;
        }
    }

    using SortedEntries = std::span<const std::pair<InsertKey, Value>>;

    static std::pair<Root, std::size_t> prepare_sorted_prefix(Mutation &operation, TreeId owner,
                                                              const Root &root,
                                                              SortedEntries entries)
        requires requires(const Probe &left, const Probe &right) {
            KeyPolicy::order_probes(left, right);
        }
    {
        Scope scoped(operation, owner);
        validate(scoped, root);
        Image leaf{{}, nullptr};
        const auto first_probe = KeyPolicy::probe(operation, entries.front().first);
        auto ancestors = path(operation, owner, root, first_probe, leaf);
        auto index = lower(operation, *leaf.descriptor, leaf.entries.size(), first_probe, false);
        const auto matches = [&](const Probe &key) {
            return index < leaf.entries.size() &&
                   KeyPolicy::order(operation, key, leaf.entries[index].key) == 0;
        };
        if (matches(first_probe)) {
            leaf.entries[index].value = B::capture(operation.storage(), entries.front().second);
            operation.touch(owner);
            write(operation, leaf);
            return {root, 1};
        }

        auto count = base::NumberAccess::raw(root.count_);
        const auto limit = capacity(*leaf.descriptor);
        const auto prepare_entry = [&](const auto &entry) {
            count = detail::checked_add(count, 1);
            return Entry{KeyPolicy::prepare(operation, entry.first),
                         B::capture(operation.storage(), entry.second)};
        };
        if (leaf.entries.size() == limit) {
            const auto entry = prepare_entry(entries.front());
            return {finish_new_entry(operation, owner, root, leaf, ancestors, index, entry, count),
                    1};
        }

        // The nearest ancestor with a right sibling defines the same exclusive
        // boundary as a new descent. The next leaf's first key need not be its fence.
        Ref upper;
        for (auto step = ancestors.rbegin(); step != ancestors.rend(); ++step) {
            if (step->child < step->node.fences.size()) {
                upper = step->node.fences[step->child];
                break;
            }
        }
        auto prev_probe = first_probe;
        std::size_t used = 0;
        for (;;) {
            leaf.entries.insert(leaf.entries.begin() + static_cast<std::ptrdiff_t>(index),
                                prepare_entry(entries[used]));
            ++index;
            ++used;
            if (used == entries.size() || leaf.entries.size() == limit) {
                break;
            }
            const auto key = KeyPolicy::probe(operation, entries[used].first);
            if (KeyPolicy::order_probes(prev_probe, key) >= 0 ||
                (!upper.is_null() && KeyPolicy::order(operation, key, upper) >= 0)) {
                break;
            }
            while (index < leaf.entries.size() &&
                   KeyPolicy::order(operation, key, leaf.entries[index].key) > 0) {
                ++index;
            }
            if (matches(key)) {
                break;
            }
            prev_probe = key;
        }
        operation.touch(owner);
        write(operation, leaf);
        return {Root(root.top_, root.height_, EntryCount::of(count)), used};
    }

  public:
    static Inserted prepare_insert(Mutation &operation, TreeId owner, const Root &root,
                                   const InsertKey &input, const Value &value) {
        try {
            const auto &probe = KeyPolicy::probe(operation, input);
            return prepare_with(
                operation, owner, root, probe, [&] { return KeyPolicy::prepare(operation, input); },
                value);
        } catch (...) {
            operation.fail();
            throw;
        }
    }

    // Direct adoption is the nonrecursive pool admission path. Validate the
    // supplied allocation against the probe before admitting it to this policy.
    static Inserted prepare_insert_reference(Mutation &operation, TreeId owner, const Root &root,
                                             const Probe &probe, Ref key, const Value &value) {
        try {
            if (KeyPolicy::order(operation, probe, key) != 0) {
                detail::damaged();
            }
            return prepare_with(operation, owner, root, probe, [&] { return key; }, value);
        } catch (...) {
            operation.fail();
            throw;
        }
    }

    static Erased prepare_erase(Mutation &operation, TreeId owner, const Root &root,
                                const Probe &probe) {
        try {
            Scope scoped(operation, owner);
            validate(scoped, root);
            if (root.is_empty()) {
                return {root, Erasure::absent};
            }
            Image node{{}, nullptr};
            auto ancestors = path(operation, owner, root, probe, node);
            const auto index =
                lower(operation, *node.descriptor, node.entries.size(), probe, false);
            if (index == node.entries.size() ||
                KeyPolicy::order(operation, probe, node.entries[index].key) != 0) {
                return {root, Erasure::absent};
            }
            operation.touch(owner);
            node.entries.erase(node.entries.begin() + static_cast<std::ptrdiff_t>(index));
            if (node.entries.empty() && !ancestors.empty() &&
                ancestors.back().node.children.size() == 1) {
                predecessor_link(operation, owner, ancestors, node.next);
            }
            write(operation, node);
            while (!ancestors.empty()) {
                auto step = std::move(ancestors.back());
                ancestors.pop_back();
                auto &parent = step.node;
                auto child = step.child;
                if (node.count() == 0 && (!node.leaf() || parent.children.size() == 1)) {
                    retire(operation, node);
                    remove_child(parent, child);
                } else {
                    while (true) {
                        const auto node_capacity = capacity(*node.descriptor);
                        if (child > 0) {
                            auto left = image(operation, parent.children[child - 1], owner,
                                              node.descriptor->level.value());
                            if (left.count() + node.count() <= node_capacity) {
                                merge(operation, left, node, parent.fences[child - 1]);
                                remove_child(parent, child);
                                --child;
                                node = std::move(left);
                                continue;
                            }
                        }
                        if (child + 1 < parent.children.size()) {
                            auto right = image(operation, parent.children[child + 1], owner,
                                               node.descriptor->level.value());
                            if (node.count() + right.count() <= node_capacity) {
                                merge(operation, node, right, parent.fences[child]);
                                remove_child(parent, child + 1);
                                continue;
                            }
                        }
                        break;
                    }
                }
                write(operation, parent);
                node = std::move(parent);
            }
            const auto count = base::NumberAccess::raw(root.count_) - 1;
            if (count == 0) {
                retire(operation, node);
                return {empty(), Erasure::erased};
            }
            auto height = base::NumberAccess::raw(root.height_);
            while (!node.leaf() && node.children.size() == 1) {
                const auto child = node.children.front();
                retire(operation, node);
                --height;
                node = image(operation, child, owner, height - 1);
            }
            return {Root(node.ref, Height::of(height), EntryCount::of(count)), Erasure::erased};
        } catch (...) {
            operation.fail();
            throw;
        }
    }

    static Insertion insert_or_assign(typename B::Writer &writer, TreeId owner, Root &root,
                                      const InsertKey &key, const Value &value) {
        Mutation operation(writer);
        const auto prepared = prepare_insert(operation, owner, root, key, value);
        std::move(operation).commit();
        root = prepared.root;
        return prepared.outcome;
    }

    // Group consecutive ascending inserts that fit in one leaf within an active
    // caller-owned Mutation. Assignments and splits retain sequential semantics.
    static Root prepare_sorted_batch(Mutation &operation, TreeId owner, const Root &root,
                                     std::span<const std::pair<InsertKey, Value>> entries)
        requires requires(const Probe &left, const Probe &right) {
            KeyPolicy::order_probes(left, right);
        }
    {
        if (entries.empty()) {
            return root;
        }
        try {
            auto next = root;
            while (!entries.empty()) {
                if (next.is_empty() || entries.size() == 1) {
                    next = prepare_insert(operation, owner, next, entries.front().first,
                                          entries.front().second)
                               .root;
                    entries = entries.subspan(1);
                    continue;
                }
                const auto [staged, consumed] =
                    prepare_sorted_prefix(operation, owner, next, entries);
                next = staged;
                entries = entries.subspan(consumed);
            }
            return next;
        } catch (...) {
            operation.fail();
            throw;
        }
    }

    // Group consecutive ascending key inserts that fit in one leaf.
    // Assignments and splits retain sequential insert_or_assign semantics.
    // All groups become visible together to the writer's subsequent operations.
    static void insert_sorted(typename B::Writer &writer, TreeId owner, Root &root,
                              std::span<const std::pair<InsertKey, Value>> entries)
        requires requires(const Probe &left, const Probe &right) {
            KeyPolicy::order_probes(left, right);
        }
    {
        if (entries.empty()) {
            return;
        }
        Mutation operation(writer);
        const auto next = prepare_sorted_batch(operation, owner, root, entries);
        std::move(operation).commit();
        root = next;
    }

    static Erasure erase(typename B::Writer &writer, TreeId owner, Root &root, const Probe &key) {
        Mutation operation(writer);
        const auto prepared = prepare_erase(operation, owner, root, key);
        std::move(operation).commit();
        root = prepared.root;
        return prepared.outcome;
    }

  private:
    struct Scope {
        Mutation *operation;
        TreeId owner_;

        Scope(Mutation &op, TreeId owner) : operation(&op), owner_(owner) {}

        void validate() const {
            static_cast<void>(operation->storage().number());
        }

        auto &storage() const {
            return operation->storage();
        }

        NodeOptions node_options() const noexcept {
            return operation->node_options();
        }

        TreeId owner() const {
            return owner_;
        }

        Ref get(SlotId id) const {
            return operation->get(id);
        }

        Ref domain_reference() const {
            return operation->domain_reference();
        }
    };

  public:
    static auto staged(Mutation &operation, TreeId owner) {
        return Scope(operation, owner);
    }
};
} // namespace gyldan::bplus_tree
