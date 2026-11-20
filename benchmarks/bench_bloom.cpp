// Memory + false-positive rate: BloomFilter vs HashSetDedup.
// Output: benchmarks/results/bloom.csv  (n,target_fp,bloom_bytes,hashset_bytes,measured_fp,expected_fp)
#include "dedup/BloomFilter.h"
#include "dedup/HashSetDedup.h"
#include <fstream>
#include <iostream>
#include <string>

int main() {
    std::ofstream csv("benchmarks/results/bloom.csv");
    csv << "n,target_fp,bloom_bytes,hashset_bytes,measured_fp,expected_fp\n";

    const size_t n = 100'000;
    const double targets[] = {0.1, 0.05, 0.01, 0.001};

    for (double p : targets) {
        BloomFilter bloom = BloomFilter::withTarget(n, p);
        HashSetDedup hs;
        for (size_t i = 0; i < n; ++i) {
            std::string key = "drop-" + std::to_string(i);
            bloom.insert(key);
            hs.insert(key);
        }
        // Query keys that were never inserted -> any "yes" is a false positive.
        size_t fp = 0, tests = 100'000;
        for (size_t i = 0; i < tests; ++i)
            if (bloom.mightContain("other-" + std::to_string(i))) ++fp;

        csv << n << ',' << p << ',' << bloom.memoryBytes() << ',' << hs.memoryBytes() << ','
            << double(fp) / tests << ',' << bloom.expectedFalsePositiveRate(n) << '\n';
    }
    std::cout << "wrote benchmarks/results/bloom.csv\n";
}
