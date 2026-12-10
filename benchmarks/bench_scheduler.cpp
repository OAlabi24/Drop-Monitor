// Scheduler benchmark: round-robin vs binary heap vs timing wheel.
//
// Workload (what a real monitor does): N items are watched. Each simulated
// millisecond, every item that is due gets popped and rescheduled for a random
// time in the next 60 s. We run 60 simulated seconds, so every item fires about
// once, and time how long the data structure takes.
//
// Run from the repo root so the CSV lands in benchmarks/results/:
//     ./build/bench_scheduler            (or bench_scheduler.exe on Windows)
// Output: benchmarks/results/scheduler.csv   impl,N,run,ms,events,ns_per_event,ops,bytes
#include "scheduler/RoundRobinScheduler.h"
#include "scheduler/HeapScheduler.h"
#include "scheduler/TimingWheel.h"
#include <chrono>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <vector>

struct RunResult { double ms; uint64_t events; uint64_t ops; size_t bytes; };

static RunResult runWorkload(Scheduler& s, size_t n, uint32_t seed,
                             const std::function<size_t()>& memory) {
    const uint64_t PERIOD = 60'000, DURATION = 60'000;
    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<uint64_t> first(0, PERIOD - 1), again(1, PERIOD);

    auto t0 = std::chrono::steady_clock::now();
    for (uint64_t id = 0; id < n; ++id) s.schedule({id, first(rng)});
    size_t bytes = memory();
    uint64_t events = 0;
    CheckEvent e;
    for (uint64_t now = 0; now < DURATION; ++now) {
        while (s.popDue(now, e)) {
            ++events;
            s.schedule({e.itemId, now + again(rng)});
        }
    }
    auto t1 = std::chrono::steady_clock::now();
    return {std::chrono::duration<double, std::milli>(t1 - t0).count(), events, s.opCount, bytes};
}

int main() {
    std::ofstream csv("benchmarks/results/scheduler.csv");
    if (!csv) { std::cerr << "Run this from the repo root (benchmarks/results/ must exist).\n"; return 1; }
    csv << "impl,N,run,ms,events,ns_per_event,ops,bytes\n";

    const size_t sizes[] = {1'000, 10'000, 100'000, 1'000'000};
    const int RUNS = 3;
    const size_t ROUND_ROBIN_MAX = 10'000;   // beyond this round-robin takes minutes

    std::cout << std::left << std::setw(8) << "impl" << std::setw(10) << "N"
              << std::setw(12) << "avg ms" << "ns/event\n";

    for (size_t n : sizes) {
        for (const char* name : {"rr", "heap", "wheel"}) {
            if (std::string(name) == "rr" && n > ROUND_ROBIN_MAX) continue;
            double totalMs = 0, totalNs = 0;
            for (int run = 0; run < RUNS; ++run) {
                std::unique_ptr<Scheduler> s;
                std::function<size_t()> mem = [] { return size_t(0); };
                if (std::string(name) == "rr") {
                    s = std::make_unique<RoundRobinScheduler>();
                    auto* p = static_cast<RoundRobinScheduler*>(s.get());
                    mem = [p] { return p->size() * (sizeof(CheckEvent) + 48); };
                } else if (std::string(name) == "heap") {
                    s = std::make_unique<HeapScheduler>();
                    auto* p = static_cast<HeapScheduler*>(s.get());
                    mem = [p] { return p->memoryBytes(); };
                } else {
                    s = std::make_unique<TimingWheel>();
                    auto* p = static_cast<TimingWheel*>(s.get());
                    mem = [p] { return p->memoryBytes(); };
                }
                RunResult r = runWorkload(*s, n, 1000 + run, mem);
                double ns = r.events ? r.ms * 1e6 / double(r.events) : 0;
                csv << name << ',' << n << ',' << run << ',' << r.ms << ',' << r.events << ','
                    << ns << ',' << r.ops << ',' << r.bytes << '\n';
                totalMs += r.ms; totalNs += ns;
            }
            std::cout << std::left << std::setw(8) << name << std::setw(10) << n
                      << std::setw(12) << std::fixed << std::setprecision(1) << totalMs / RUNS
                      << totalNs / RUNS << "\n";
        }
    }
    std::cout << "\nwrote benchmarks/results/scheduler.csv\n";
}
