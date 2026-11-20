#include "BloomFilter.h"
#include <cmath>

BloomFilter::BloomFilter(size_t numBits, size_t numHashes)
    : bits_((numBits + 63) / 64, 0), m_(numBits), k_(numHashes) {}

BloomFilter BloomFilter::withTarget(size_t n, double p) {
    // m = -n ln p / (ln 2)^2,  k = (m/n) ln 2
    double ln2 = std::log(2.0);
    size_t m = static_cast<size_t>(std::ceil(-double(n) * std::log(p) / (ln2 * ln2)));
    size_t k = static_cast<size_t>(std::round(double(m) / double(n) * ln2));
    return BloomFilter(m, k < 1 ? 1 : k);
}

void BloomFilter::insert(const std::string& key) {
    // TODO: set bit hashI(key, i) % m_ for i in [0, k_)
    (void)key;
}

bool BloomFilter::mightContain(const std::string& key) const {
    // TODO: return false if any of the k bits is 0
    (void)key;
    return false;
}

size_t BloomFilter::memoryBytes() const { return bits_.size() * sizeof(uint64_t); }

double BloomFilter::expectedFalsePositiveRate(size_t n) const {
    return std::pow(1.0 - std::exp(-double(k_) * double(n) / double(m_)), double(k_));
}

uint64_t BloomFilter::hashI(const std::string& key, size_t i) const {
    // TODO: replace with two independent hashes (e.g. FNV-1a + std::hash)
    (void)key; (void)i;
    return 0;
}
