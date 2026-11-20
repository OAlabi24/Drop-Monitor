#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <random>

struct Item {
    uint64_t id;
    std::string name;          // e.g. "Jordan 4 Bred - Size 10"
    bool inStock = false;
    double price = 0.0;
    uint64_t lastDropTimeMs = 0;
};

// Fake store: items go in and out of stock at random times.
// Fixed seed -> every scheduler version sees the exact same drops.
class SimulatedStore {
public:
    SimulatedStore(size_t numItems, uint32_t seed);

    void tick(uint64_t nowMs);              // advance simulation, trigger random drops
    const Item& check(uint64_t itemId);     // one "request" -- counted against the budget
    size_t numItems() const { return items_.size(); }
    uint64_t requestCount() const { return requests_; }

private:
    std::vector<Item> items_;
    std::mt19937 rng_;
    uint64_t requests_ = 0;
};
