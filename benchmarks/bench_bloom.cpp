// Dedup benchmark: Bloom filter vs hash set -- memory, false-positive rate, lookup speed.
// Run from the repo root.  Output: benchmarks/results/bloom.csv
//   n,target_fp,bits,hashes,bloom_bytes,hashset_bytes,measured_fp,expected_fp,bloom_ns,hashset_ns
#include "dedup/BloomFilter.h"
#include "dedup/HashSetDedup.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

int main() {
    std::ofstream csv("benchmarks/results/bloom.csv");
    if (!csv) { std::cerr << "Run this from the repo root (benchmarks/results/ must exist).\n"; return 1; }
    csv << "n,target_fp,bits,hashes,bloom_bytes,hashset_bytes,measured_fp,expected_fp,bloom_ns,hashset_ns\n";

    const size_t n = 100'000, tests = 200'000;
    const double targets[] = {0.2, 0.1, 0.05, 0.02, 0.01, 0.005, 0.001, 0.0001};

    // Keys look like the monitor's: "<itemId>#<dropId>"
    std::vector<std::string> inserted, absent;
    for (size_t i = 0; i < n; ++i) inserted.push_back(std::to_string(i) + "#" + std::to_string(i % 7 + 1));
    for (size_t i = 0; i < tests; ++i) absent.push_back(std::to_string(n + i) + "#" + std::to_string(i % 7 + 1));

    HashSetDedup hs;
    for (auto& k : inserted) hs.insert(k);
    auto h0 = std::chrono::steady_clock::now();
    size_t sink = 0;
    for (auto& k : absent) sink += hs.mightContain(k);
    double hashNs = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - h0).count() / tests;

    std::cout << std::left << std::setw(10) << "target" << std::setw(12) << "bloom KB"
              << std::setw(14) << "hashset KB" << std::setw(12) << "measured" << "formula\n";

    for (double p : targets) {
        BloomFilter bloom = BloomFilter::withTarget(n, p);
        for (auto& k : inserted) bloom.insert(k);

        size_t fp = 0;
        auto t0 = std::chrono::steady_clock::now();
        for (auto& k : absent) fp += bloom.mightContain(k);
        double bloomNs = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / tests;
        double measured = double(fp) / tests;

        csv << n << ',' << p << ',' << bloom.numBits() << ',' << bloom.numHashes() << ','
            << bloom.memoryBytes() << ',' << hs.memoryBytes() << ',' << measured << ','
            << bloom.expectedFalsePositiveRate(n) << ',' << bloomNs << ',' << hashNs << '\n';

        std::cout << std::left << std::setw(10) << p << std::setw(12) << std::fixed << std::setprecision(1)
                  << bloom.memoryBytes() / 1024.0 << std::setw(14) << hs.memoryBytes() / 1024.0
                  << std::setw(12) << std::setprecision(4) << measured
                  << bloom.expectedFalsePositiveRate(n) << "\n";
    }
    std::cout << "\nwrote benchmarks/results/bloom.csv" << (sink == 0 ? "" : " ") << "\n";
}
