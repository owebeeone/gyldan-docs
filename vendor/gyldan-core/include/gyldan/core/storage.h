#pragma once
#include "gyldan/core/handle.h"

namespace gyldan::core {
template <class Traits = ModelTraits> class StorageProvider {
  public:
    using Uuid = typename Traits::uuid_type;
    virtual ~StorageProvider() = default;
    virtual BasicHandle<Traits> get_handle(std::string_view name) = 0;
    virtual TransactionOutcome transaction_outcome(const Uuid &handle,
                                                   const Uuid &transaction) const = 0;
};

template <class Traits = ModelTraits> class BasicStorage {
  public:
    using Uuid = typename Traits::uuid_type;

    explicit BasicStorage(std::shared_ptr<StorageProvider<Traits>> provider)
        : provider_(std::move(provider)) {
        if (!provider_) {
            throw StateError(StateFault::no_provider);
        }
    }

    BasicHandle<Traits> get_handle(std::string_view name) {
        if (!provider_) {
            throw StateError(StateFault::no_provider);
        }
        return provider_->get_handle(name);
    }

    TransactionOutcome transaction_outcome(const Uuid &handle, const Uuid &transaction) const {
        if (!provider_) {
            throw StateError(StateFault::no_provider);
        }
        return provider_->transaction_outcome(handle, transaction);
    }

  private:
    std::shared_ptr<StorageProvider<Traits>> provider_;
};

using Storage = BasicStorage<>;
} // namespace gyldan::core
