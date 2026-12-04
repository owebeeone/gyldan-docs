#pragma once
#include <gyldan/bplus_tree/bplus_tree.h>

namespace gyldan::bplus_tree {
template <class B, class Capacity = StandardCapacity> class InternPool {
  public:
    using Tree = BPlusTree<B, DirectByteKeys<B>, typename B::Ref, Capacity>;
    using Root = typename Tree::Root;
    using Handle = CanonicalKey<B>;

    struct Interned {
        Root root;
        Handle key;
        Insertion outcome;
    };

    static Interned prepare(typename B::Mutation &operation, TreeId owner, const Root &root,
                            KeyView bytes) {
        try {
            // The pool uses the same engine, but admission never calls intern
            // recursively: allocate once and insert this exact reference.
            PoolRead read{operation, owner};
            auto found = Tree::lower_bound(read, root, bytes);
            if (!found.at_end() && detail::byte_order(bytes, found.key()) == 0) {
                if (found.value() != found.key_reference()) {
                    detail::damaged();
                }
                return {root, Handle(found.value(), operation.identity(), operation.admission()),
                        Insertion::assigned};
            }
            const auto ref = detail::store_key<B>(operation.storage(), bytes, detail::byte_key_tag);
            // Adopt into the direct policy via a one-shot admission override:
            // prepare_insert_reference preserves its descriptor/key policy tag.
            const auto result =
                Tree::prepare_insert_reference(operation, owner, root, bytes, ref, ref);
            return {result.root, Handle(ref, operation.identity(), operation.admission()),
                    Insertion::inserted};
        } catch (...) {
            operation.fail();
            throw;
        }
    }

    // The caller supplies uniqueness and retains the key in an adopting tree.
    static Handle prepare_unpooled(typename B::Mutation &operation, KeyView bytes) {
        try {
            const auto ref = DirectByteKeys<B>::prepare(operation, bytes);
            return Handle(ref, operation.identity(), operation.admission());
        } catch (...) {
            operation.fail();
            throw;
        }
    }

    static Handle intern(typename B::Writer &writer, TreeId owner, Root &root, KeyView bytes) {
        typename B::Mutation operation(writer);
        auto result = prepare(operation, owner, root, bytes);
        std::move(operation).commit();
        root = result.root;
        return result.key;
    }

    template <class Target>
    static Insertion insert(typename B::Writer &writer, TreeId pool_owner, Root &pool,
                            TreeId target_owner, typename Target::Root &target, KeyView bytes,
                            const typename Target::ValueType &value) {
        if (pool_owner == target_owner) {
            throw InvalidTreeUse(TreeFault::foreign_domain);
        }
        typename B::Mutation operation(writer);
        auto interned = prepare(operation, pool_owner, pool, bytes);
        const auto inserted =
            Target::prepare_insert(operation, target_owner, target, interned.key, value);
        std::move(operation).commit();
        pool = interned.root;
        target = inserted.root;
        return inserted.outcome;
    }

  private:
    struct PoolRead {
        typename B::Mutation &operation;
        TreeId owner_;

        void validate() const {
            static_cast<void>(operation.storage().number());
        }

        auto &storage() const {
            return operation.storage();
        }

        NodeOptions node_options() const noexcept {
            return operation.node_options();
        }

        TreeId owner() const {
            return owner_;
        }

        auto domain() const {
            return operation.domain();
        }

        auto domain_reference() const {
            return operation.domain_reference();
        }

        auto get(SlotId slot) const {
            return operation.get(slot);
        }

        std::uint64_t epoch() const {
            return 0;
        }
    };
};
} // namespace gyldan::bplus_tree
