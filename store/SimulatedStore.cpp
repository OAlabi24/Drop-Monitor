#include "SimulatedStore.h"

SimulatedStore::SimulatedStore(size_t numItems, uint32_t seed) : rng_(seed) {
    items_.reserve(numItems);
    for (size_t i = 0; i < numItems; ++i)
        items_.push_back({i, "Item " + std::to_string(i)});
}

void SimulatedStore::tick(uint64_t nowMs) {
    // TODO: randomly flip some items to in-stock, record lastDropTimeMs
    (void)nowMs;
}

const Item& SimulatedStore::check(uint64_t itemId) {
    ++requests_;
    return items_.at(itemId);
}
