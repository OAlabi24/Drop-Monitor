// Runtime vs N for RoundRobin vs Heap vs TimingWheel.
// Output: benchmarks/results/scheduler.csv  (impl,N,run,ms,ops)
#include "scheduler/RoundRobinScheduler.h"
#include "scheduler/HeapScheduler.h"
#include "scheduler/TimingWheel.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <random>
#include <vector>

static std::vector<CheckEvent> makeEvents(size_t n, uint32_t seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<uint64_t> due(0, 60'000);
    std::vector<CheckEvent> v(n);
    for (size_t i = 0; i < n; ++i) v[i] = {i, due(rng)};
    return v;
}

int main() {
    std::ofstream csv("benchmarks/results/scheduler.csv");
    csv << "impl,N,run,ms,ops\n";

    const size_t sizes[] = {1'000, 10'000, 100'000, 1'000'000};
    const int RUNS = 5;

    for (size_t n : sizes) {
        for (int run = 0; run < RUNS; ++run) {
            auto events = makeEvents(n, 1000 + run);
            // TODO: add RoundRobinScheduler (skip 1M if too slow)
            std::unique_ptr<Scheduler> impls[] = {
                std::make_unique<HeapScheduler>(),
                std::make_unique<TimingWheel>(),
            };
            const char* names[] = {"heap", "wheel"};

            for (int i = 0; i < 2; ++i) {
                auto& s = *impls[i];
                auto t0 = std::chrono::high_resolution_clock::now();
                for (auto& e : events) s.schedule(e);
                CheckEvent out;
                for (uint64_t now = 0; now <= 60'000 && !s.empty(); ++now)
                    while (s.popDue(now, out)) {}
                auto t1 = std::chrono::high_resolution_clock::now();
                double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
                csv << names[i] << ',' << n << ',' << run << ',' << ms << ',' << s.opCount << '\n';
            }
        }
        std::cout << "done N=" << n << "\n";
    }
}
