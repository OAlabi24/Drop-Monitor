#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <random>
#include <queue>

struct Item {
    uint64_t id = 0;
    std::string name;            // e.g. "Sneaker #42 (size 10)"
    bool inStock = false;
    double price = 0.0;
    uint64_t lastDropTimeMs = 0; // when the current/most recent drop started
    uint64_t dropId = 0;         // increases every time this item drops
    bool hot = false;            // hot items drop far more often (like hyped releases)
    bool seenThisDrop = false;   // ground truth: has anyone checked it during this drop?
};

// A fake online store. Items randomly come in stock ("drop") and sell out a little
// later. A fixed seed means every version of the monitor sees the exact same drops,
// so the comparison is fair and repeatable.
//
// Drop popularity is skewed: a small set of "hot" items gets most of the drops,
// the way a few hyped releases get most of the restocks in real life.
class SimulatedStore {
public:
    struct Config {
        size_t numItems = 10000;
        uint32_t seed = 42;
        double dropsPerSecond = 5.0;   // across the whole store
        double hotFraction = 0.05;     // 5% of items are hot...
        double hotShare = 0.80;        // ...and receive 80% of the drops
        uint64_t minStockMs = 2000;    // how long a drop stays in stock (random in range)
        uint64_t maxStockMs = 8000;
    };

    explicit SimulatedStore(const Config& cfg);
    SimulatedStore(size_t numItems, uint32_t seed);   // defaults for everything else

    void tick(uint64_t nowMs);             // advance the simulation to nowMs
    const Item& check(uint64_t itemId);    // one "request" -- counts against the budget
    void finish();                         // count drops still running as missed if never seen

    size_t numItems() const { return items_.size(); }
    uint64_t requestCount() const { return requests_; }
    uint64_t totalDrops() const { return totalDrops_; }
    uint64_t missedDrops() const { return missed_; }   // sold out before anyone checked

private:
    struct SellOut { uint64_t timeMs; uint64_t itemId; uint64_t dropId;
                     bool operator>(const SellOut& o) const { return timeMs > o.timeMs; } };

    Config cfg_;
    std::vector<Item> items_;
    std::vector<uint64_t> hotIds_, coldIds_;
    std::mt19937_64 rng_;
    std::exponential_distribution<double> gap_;  // time between drops (Poisson process)
    double nextDropMs_ = 0;
    std::priority_queue<SellOut, std::vector<SellOut>, std::greater<SellOut>> sellOuts_;

    uint64_t requests_ = 0, totalDrops_ = 0, missed_ = 0;

    void startDrop(uint64_t itemId, uint64_t nowMs);
    void init();
};
