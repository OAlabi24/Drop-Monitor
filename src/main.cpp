#include "monitor/Monitor.h"
#include "scheduler/TimingWheel.h"
#include "dedup/BloomFilter.h"
#include <iostream>

int main() {
    // Demo entry point: simulated store + timing-wheel monitor with live alert feed.
    SimulatedStore store(/*numItems=*/10000, /*seed=*/42);

    Monitor monitor(store,
                    std::make_unique<TimingWheel>(),
                    std::make_unique<BloomFilter>(BloomFilter::withTarget(10000, 0.01)),
                    /*checksPerSecond=*/200);

    monitor.watchAll();
    monitor.runFor(60'000);

    const auto& s = monitor.stats();
    std::cout << "Checks: " << s.checksMade
              << "  Caught: " << s.dropsCaught
              << "  Missed: " << s.dropsMissed << "\n";
    return 0;
}
