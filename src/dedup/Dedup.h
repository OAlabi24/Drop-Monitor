#pragma once
#include <string>
#include <cstddef>

// "Have we already alerted on this drop?" Baseline: HashSetDedup. Advanced: BloomFilter.
class Dedup {
public:
    virtual ~Dedup() = default;
    virtual void insert(const std::string& key) = 0;
    virtual bool mightContain(const std::string& key) const = 0;
    virtual size_t memoryBytes() const = 0;   // for the memory comparison
};
