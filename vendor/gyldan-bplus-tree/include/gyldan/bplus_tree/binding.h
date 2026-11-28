#pragma once
#include <bit>
#include <map>
#include <memory>
#include <optional>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>
#include <gyldan/bplus_tree/types.h>

namespace gyldan::bplus_tree::detail {
// Preparation-only container. MSVC's checked vector allocates an iterator proxy
// in its noexcept default/move constructors. Use fallible range construction
// and swap so injected allocation failures propagate instead of terminating.
template <class T> class Buffer : public std::vector<T> {
    using Base = std::vector<T>;

  public:
    Buffer() : Base(std::initializer_list<T>{}) {}

    Buffer(const Buffer &source) : Base(source.begin(), source.end()) {}

    Buffer(Buffer &&source) : Buffer() {
        this->swap(source);
    }

    Buffer &operator=(Buffer &&source) noexcept {
        this->swap(source);
        return *this;
    }

    Buffer &operator=(const Buffer &source) {
        Base::operator=(source);
        return *this;
    }

    using Base::operator=;
};

template <class S, class V> struct Box {
    static constexpr auto store_type = store::ObjectType::named("bptfield");
    Word size{};
    store::Held<S, V> value;
};

template <class V> V zero_plain() {
    return std::bit_cast<V>(std::array<std::byte, sizeof(V)>{});
}

template <class Read> auto checked_target(Read &&read) {
    try {
        return read();
    } catch (const store::InvalidReference &error) {
        switch (error.fault()) {
        case store::ReferenceFault::null_reference:
        case store::ReferenceFault::no_object:
        case store::ReferenceFault::other_type:
        case store::ReferenceFault::other_size:
        case store::ReferenceFault::other_alignment:
            damaged();
        default:
            throw;
        }
        throw;
    }
}

// Finds through the directory, through its Finger when it offers one. A finger remembers
// nodes, so keep a lookup only while the directory root and its nodes stay unchanged, as for
// one Mutation.
template <class Directory> class DirectoryLookup {
  public:
    template <class View, class Root> auto find(const View &view, const Root &root, SlotId id) {
        return Directory::find(view, root, id);
    }
};

template <class Directory>
    requires requires { typename Directory::Finger; }
class DirectoryLookup<Directory> {
    typename Directory::Finger finger_{};

  public:
    template <class View, class Root> auto find(const View &view, const Root &root, SlotId id) {
        return finger_.find(view, root, id);
    }
};
} // namespace gyldan::bplus_tree::detail

namespace gyldan::store {
template <class S, class V> struct ObjectLayout<bplus_tree::detail::Box<S, V>, S> {
    using Box = bplus_tree::detail::Box<S, V>;

    static void construct(ObjectMemory<Box> memory) {
        if constexpr (std::same_as<Held<S, V>, V>) {
            ::new (static_cast<void *>(LayoutAccess::address(memory)))
                Box{{}, bplus_tree::detail::zero_plain<Held<S, V>>()};
        } else {
            std::construct_at(LayoutAccess::address(memory));
        }
    }

    static void clone(ObjectMemory<Box> memory, const Box &source) {
        construct(memory);
        LayoutAccess::clone_field(LayoutAccess::address(memory)->size, source.size);
        LayoutAccess::clone_field(LayoutAccess::address(memory)->value, source.value);
    }
};
} // namespace gyldan::store

namespace gyldan::bplus_tree {
// Directory is a replaceable persistent slot map. State/root installation is
// owner-controlled; no hidden current transaction and no copied-object table.
template <class S, class Directory> class SlotBinding {
    static NodeOptions checked(NodeOptions options) {
        if (!options.valid()) {
            throw InvalidTreeUse(TreeFault::invalid_capacity);
        }
        return options;
    }

  public:
    using Store = S;
    using Ref = typename S::template fixed_ref<std::byte>;

    struct Identity {};
    enum class AdmissionState { preparing, committed, failed };

    struct Admission {
        AdmissionState state = AdmissionState::preparing;
    };

    struct State {
        typename Directory::Root directory{};
        SlotId next = SlotId::at(1);
        std::shared_ptr<Identity> identity = std::make_shared<Identity>();
        Ref marker{};
    };
    class Mutation;

    template <class View> class Reader {
        static_assert(std::same_as<View, typename S::published>,
                      "Writer reads must use writer.tree(owner), with epoch checks");
        const View *view_;
        State state_;
        TreeId owner_;
        NodeOptions options_;

      public:
        Reader(const View &view, const State &state, TreeId owner, NodeOptions options = {})
            : view_(&view), state_(state), owner_(owner), options_(checked(options)) {
            validate();
        }

        Reader(View &&, const State &, TreeId, NodeOptions = {}) = delete;

        void validate() const {
            static_cast<void>(view_->number());
        }

        const View &storage() const {
            validate();
            return *view_;
        }

        TreeId owner() const noexcept {
            return owner_;
        }

        NodeOptions node_options() const noexcept {
            return options_;
        }

        const Identity *domain() const noexcept {
            return state_.identity.get();
        }

        Ref domain_reference() const {
            return state_.marker;
        }

        Ref get(SlotId id) const {
            validate();
            return Directory::find(*view_, state_.directory, id).value_or(Ref{});
        }

        std::uint64_t epoch() const {
            validate();
            return 0;
        }
    };

    class Writer {
        friend class Mutation;

        // Directory values this writer's mutations have read, valid for the directory root they
        // were read under. Only Mutation::commit changes the directory through this writer, and it drops
        // the slots it wrote before installing the new root. Any other root found in the state
        // does not match, and the memo starts again. A remembered Ref is a stored value; it is
        // still checked wherever it is dereferenced.
        struct Memo {
            static constexpr std::size_t limit = std::size_t{1} << 16;
            typename Directory::Root root{};
            std::unordered_map<std::uint64_t, Ref> values;
        };

        typename S::transaction *tx_;
        State *state_;
        NodeOptions options_;
        std::map<TreeId, std::uint64_t> epochs_;
        std::unique_ptr<Memo> memo_;
        bool preparing_ = false;

        const Ref *remembered(SlotId id) const {
            if (!memo_ || !(memo_->root == state_->directory)) {
                return nullptr;
            }
            const auto at = memo_->values.find(base::NumberAccess::raw(id));
            return at == memo_->values.end() ? nullptr : &at->second;
        }

        // The memo is optional: failing to grow it only drops it.
        void remember(SlotId id, const Ref &value) noexcept {
            try {
                if (!memo_) {
                    memo_ = std::make_unique<Memo>();
                }
                if (!(memo_->root == state_->directory)) {
                    memo_->values.clear();
                    memo_->root = state_->directory;
                }
                if (memo_->values.size() >= Memo::limit) {
                    memo_->values.clear();
                }
                memo_->values.insert_or_assign(base::NumberAccess::raw(id), value);
            } catch (...) {
                memo_.reset();
            }
        }

        // Ordinary reads allocate nothing (API.md), so they use the memo but never grow it.
        Ref find(SlotId id) const {
            if (const auto *known = remembered(id)) {
                return *known;
            }
            return Directory::find(storage(), state_->directory, id).value_or(Ref{});
        }

        // Called by Mutation::commit before it installs `next`, the directory with `written`
        // applied. Every other slot keeps its value.
        void committing(const std::map<SlotId, Ref> &written,
                        const typename Directory::Root &next) noexcept {
            if (!memo_) {
                return;
            }
            if (!(memo_->root == state_->directory)) {
                memo_.reset();
                return;
            }
            for (const auto &[id, value] : written) {
                static_cast<void>(value);
                memo_->values.erase(base::NumberAccess::raw(id));
            }
            memo_->root = next;
        }

      public:
        Writer(typename S::transaction &tx, State &state, NodeOptions options = {})
            : tx_(&tx), state_(&state), options_(checked(options)) {
            validate();
        }

        Writer(const Writer &) = delete;
        Writer &operator=(const Writer &) = delete;

        void validate() const {
            static_cast<void>(tx_->number());
        }

        typename S::transaction &storage() const {
            validate();
            return *tx_;
        }

        NodeOptions node_options() const noexcept {
            return options_;
        }

        const Identity *domain() const noexcept {
            return state_->identity.get();
        }

        auto identity() const {
            return state_->identity;
        }

        Ref domain_reference() const {
            return state_->marker;
        }

        State snapshot() const {
            validate();
            return *state_;
        }

        class View {
            Writer *writer_;
            TreeId owner_;

          public:
            View(Writer &writer, TreeId owner) : writer_(&writer), owner_(owner) {
                writer.validate();
                writer.epochs_.try_emplace(owner, 0);
            }

            void validate() const {
                writer_->validate();
            }

            auto &storage() const {
                return writer_->storage();
            }

            TreeId owner() const noexcept {
                return owner_;
            }

            NodeOptions node_options() const noexcept {
                return writer_->node_options();
            }

            const Identity *domain() const noexcept {
                return writer_->domain();
            }

            Ref domain_reference() const {
                return writer_->domain_reference();
            }

            Ref get(SlotId id) const {
                validate();
                return writer_->find(id);
            }

            std::uint64_t epoch() const {
                validate();
                return writer_->epochs_.at(owner_);
            }
        };

        View tree(TreeId owner) {
            return View(*this, owner);
        }
    };

    class Mutation {
        Writer *writer_;
        typename Directory::Batch batch_;
        std::map<SlotId, Ref> pending_;
        // The batch changes no stored directory node before commit, so lookups made during
        // preparation may remember the nodes they reach.
        mutable detail::DirectoryLookup<Directory> lookup_;
        std::map<TreeId, std::uint64_t *> touched_;
        std::uint64_t next_;
        Ref marker_;
        std::shared_ptr<Admission> admission_ = std::make_shared<Admission>();
        bool failed_ = false;
        bool committed_ = false;

        void ready() const {
            writer_->validate();
            if (failed_ || committed_) {
                throw InvalidTreeUse(TreeFault::failed_operation);
            }
        }

      public:
        explicit Mutation(Writer &writer)
            : writer_(&writer), batch_(writer.storage(), writer.state_->directory),
              next_(base::NumberAccess::raw(writer.state_->next)), marker_(writer.state_->marker) {
            if (writer.preparing_) {
                throw InvalidTreeUse(TreeFault::interleaved_operation);
            }
            writer.preparing_ = true;
        }

        Mutation(const Mutation &) = delete;
        Mutation &operator=(const Mutation &) = delete;

        ~Mutation() {
            if (!committed_) {
                admission_->state = AdmissionState::failed;
            }
            writer_->preparing_ = false;
        }

        void fail() noexcept {
            failed_ = true;
            admission_->state = AdmissionState::failed;
        }

        auto admission() const {
            return admission_;
        }

        void validate() const {
            ready();
        }

        auto &storage() const {
            ready();
            return writer_->storage();
        }

        NodeOptions node_options() const noexcept {
            return writer_->node_options();
        }

        const Identity *domain() const noexcept {
            return writer_->domain();
        }

        auto identity() const {
            return writer_->identity();
        }

        Ref domain_reference() const {
            return marker_;
        }

        Ref ensure_domain() {
            ready();
            if (marker_.is_null()) {
                marker_ = SlotBinding::capture(storage(), detail::Word(std::uint64_t{1}));
            }
            return marker_;
        }

        SlotId reserve(ReservationCount count) {
            ready();
            const auto amount = base::NumberAccess::raw(count);
            if (amount == 0) {
                throw InvalidTreeUse(TreeFault::exhausted);
            }
            const auto start = next_;
            next_ = detail::checked_add(next_, amount);
            return SlotId::at(start);
        }

        void touch(TreeId owner) {
            ready();
            auto [at, inserted] = writer_->epochs_.try_emplace(owner, 0);
            static_cast<void>(inserted);
            if (at->second == std::numeric_limits<std::uint64_t>::max()) {
                throw InvalidTreeUse(TreeFault::exhausted);
            }
            touched_.try_emplace(owner, &at->second);
        }

        Ref get(SlotId id) const {
            ready();
            const auto at = pending_.find(id);
            if (at != pending_.end()) {
                return at->second;
            }
            if (const auto *known = writer_->remembered(id)) {
                return *known;
            }
            auto value = lookup_.find(storage(), writer_->state_->directory, id).value_or(Ref{});
            writer_->remember(id, value);
            return value;
        }

        void set(SlotId id, Ref value) {
            ready();
            try {
                pending_.insert_or_assign(id, value);
                batch_.set(id, value);
            } catch (...) {
                fail();
                throw;
            }
        }

        void clear(SlotId id) {
            set(id, Ref{});
        }

        State prepared_state() const {
            ready();
            return {batch_.prepared_root(), SlotId::at(next_), writer_->state_->identity, marker_};
        }

        void commit() && {
            ready();
            // All fallible work was completed by set/reserve/tree preparation.
            auto directory = std::move(batch_).commit();
            writer_->committing(pending_, directory);
            writer_->state_->directory = std::move(directory);
            writer_->state_->next = SlotId::at(next_);
            writer_->state_->marker = marker_;
            for (const auto &[id, epoch] : touched_) {
                static_cast<void>(id);
                ++*epoch;
            }
            committed_ = true;
            admission_->state = AdmissionState::committed;
        }
    };

    template <class V> static Ref capture(typename S::transaction &tx, const V &value) {
        using Box = detail::Box<S, V>;
        auto made = S::template fixed_ref<Box>::create(tx);
        made.object.slot(&Box::size).store(detail::Word(sizeof(store::Held<S, V>)));
        made.object.slot(&Box::value).store(value);
        return made.ref.template as<std::byte>();
    }

    template <class V, class Context> static V load(const Context &read, Ref ref) {
        if (ref.is_null()) {
            detail::damaged();
        }
        const auto *box = detail::checked_target(
            [&] { return ref.template as<detail::Box<S, V>>().read(read.storage()); });
        if (box->size.value() != sizeof(store::Held<S, V>)) {
            detail::damaged();
        }
        return store::read_held<S, V>(read.storage(), box->value);
    }
};
} // namespace gyldan::bplus_tree
