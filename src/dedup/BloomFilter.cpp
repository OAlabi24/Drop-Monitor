#include "BloomFilter.h"
#include <cmath>

BloomFilter::BloomFilter(size_t numBits, size_t numHashes)
    : bits_((numBits + 63) / 64, 0), m_(numBits ? numBits : 64), k_(numHashes ? numHashes : 1) {}

BloomFilter BloomFilter::withTarget(size_t n, double p) {
    // Optimal sizing: m = -n ln p / (ln 2)^2,  k = (m/n) ln 2
    double ln2 = std::log(2.0);
    size_t m = static_cast<size_t>(std::ceil(-double(n) * std::log(p) / (ln2 * ln2)));
    size_t k = static_cast<size_t>(std::round(double(m) / double(n) * ln2));
    return BloomFilter(m, k < 1 ? 1 : k);
}

// FNV-1a: a simple, fast string hash.
static uint64_t fnv1a(const std::string& s, uint64_t seed) {
    uint64_t h = 1469598103934665603ULL ^ seed;
    for (unsigned char c : s) { h ^= c; h *= 1099511628211ULL; }
    return h;
}

// Final mixing step (from SplitMix64) so similar keys spread out across the bits.
static uint64_t mix(uint64_t x) {
    x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27; x *= 0x94d049bb133111ebULL;
    x ^= x >> 31;
    return x;
}

// Double hashing (Kirsch & Mitzenmacher): k hashes from two, h_i = h1 + i*h2.
uint64_t BloomFilter::hashI(const std::string& key, size_t i) const {
    uint64_t h1 = mix(fnv1a(key, 0));
    uint64_t h2 = mix(fnv1a(key, 0x9e3779b97f4a7c15ULL)) | 1;   // odd so it never repeats early
    return (h1 + i * h2) % m_;
}

void BloomFilter::insert(const std::string& key) {
    for (size_t i = 0; i < k_; ++i) {
        uint64_t bit = hashI(key, i);
        bits_[bit / 64] |= (uint64_t(1) << (bit % 64));
    }
}

bool BloomFilter::mightContain(const std::string& key) const {
    for (size_t i = 0; i < k_; ++i) {
        uint64_t bit = hashI(key, i);
        if ((bits_[bit / 64] & (uint64_t(1) << (bit % 64))) == 0) return false;   // definitely not seen
    }
    return true;   // probably seen
}

size_t BloomFilter::memoryBytes() const { return bits_.size() * sizeof(uint64_t); }

double BloomFilter::expectedFalsePositiveRate(size_t n) const {
    return std::pow(1.0 - std::exp(-double(k_) * double(n) / double(m_)), double(k_));
}
