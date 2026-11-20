#pragma once
#include "Dedup.h"
#include <unordered_set>

// Baseline: exact dedup with std::unordered_set. No false positives, more memory.
class HashSetDedup : public Dedup {
public:
    void insert(const std::string& key) override { set_.insert(key); }
    bool mightContain(const std::string& key) const override { return set_.count(key) > 0; }
    size_t memoryBytes() const override;

private:
    std::unordered_set<std::string> set_;
};
