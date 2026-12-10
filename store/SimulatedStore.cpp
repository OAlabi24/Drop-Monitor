#include "SimulatedStore.h"

static const char* kCategories[] = {"Sneaker", "Concert ticket", "Game console", "Hoodie",
                                    "Graphics card", "Trading card box", "Watch", "Jacket"};

SimulatedStore::SimulatedStore(const Config& cfg) : cfg_(cfg) { init(); }

SimulatedStore::SimulatedStore(size_t numItems, uint32_t seed) {
    cfg_.numItems = numItems;
    cfg_.seed = seed;
    init();
}

void SimulatedStore::init() {
    rng_.seed(cfg_.seed);
    gap_ = std::exponential_distribution<double>(cfg_.dropsPerSecond / 1000.0);  // rate per ms
    std::uniform_real_distribution<double> price(40.0, 600.0);
    std::bernoulli_distribution isHot(cfg_.hotFraction);

    items_.resize(cfg_.numItems);
    for (size_t i = 0; i < cfg_.numItems; ++i) {
        Item& it = items_[i];
        it.id = i;
        it.name = std::string(kCategories[i % 8]) + " #" + std::to_string(i);
        it.price = price(rng_);
        it.hot = isHot(rng_);
        (it.hot ? hotIds_ : coldIds_).push_back(i);
    }
    if (hotIds_.empty() && !coldIds_.empty()) { hotIds_.push_back(coldIds_.back()); coldIds_.pop_back(); }
    nextDropMs_ = gap_(rng_);
}

void SimulatedStore::startDrop(uint64_t itemId, uint64_t nowMs) {
    Item& it = items_[itemId];
    if (it.inStock) return;              // already in stock -- not a new drop
    it.inStock = true;
    it.lastDropTimeMs = nowMs;
    it.dropId++;
    it.seenThisDrop = false;
    totalDrops_++;
    std::uniform_int_distribution<uint64_t> dur(cfg_.minStockMs, cfg_.maxStockMs);
    sellOuts_.push({nowMs + dur(rng_), itemId, it.dropId});
}

void SimulatedStore::tick(uint64_t nowMs) {
    // New drops that should have happened by now.
    std::bernoulli_distribution pickHot(cfg_.hotShare);
    while (nextDropMs_ <= double(nowMs)) {
        const auto& pool = (pickHot(rng_) || coldIds_.empty()) ? hotIds_ : coldIds_;
        std::uniform_int_distribution<size_t> pick(0, pool.size() - 1);
        startDrop(pool[pick(rng_)], uint64_t(nextDropMs_));
        nextDropMs_ += gap_(rng_);
    }
    // Sell-outs that should have happened by now.
    while (!sellOuts_.empty() && sellOuts_.top().timeMs <= nowMs) {
        SellOut s = sellOuts_.top(); sellOuts_.pop();
        Item& it = items_[s.itemId];
        if (it.dropId != s.dropId || !it.inStock) continue;
        it.inStock = false;
        if (!it.seenThisDrop) missed_++;  // nobody checked during the whole drop
    }
}

const Item& SimulatedStore::check(uint64_t itemId) {
    ++requests_;
    Item& it = items_.at(itemId);
    if (it.inStock) it.seenThisDrop = true;
    return it;
}

void SimulatedStore::finish() {
    for (auto& it : items_)
        if (it.inStock && !it.seenThisDrop) { missed_++; it.seenThisDrop = true; }
}
