#pragma once
#include "Dedup.h"
#include <vector>
#include <cstdint>

// Advanced structure: Bloom filter. m bits, k hash functions.
// Expected false-positive rate ~ (1 - e^(-k n / m))^k
class BloomFilter : public Dedup {
public:
    BloomFilter(size_t numBits, size_t numHashes);

    // Pick m and k for an expected item count n and target false-positive rate p.
    static BloomFilter withTarget(size_t expectedItems, double falsePositiveRate);

    void insert(const std::string& key) override;
    bool mightContain(const std::string& key) const override;
    size_t memoryBytes() const override;

    double expectedFalsePositiveRate(size_t itemsInserted) const;
    size_t numBits() const { return m_; }
    size_t numHashes() const { return k_; }

private:
    std::vector<uint64_t> bits_;
    size_t m_;
    size_t k_;

    uint64_t hashI(const std::string& key, size_t i) const;  // double hashing: h1 + i*h2
};
