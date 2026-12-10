#pragma once
#include "scheduler/Scheduler.h"
#include "dedup/Dedup.h"
#include "SimulatedStore.h"
#include <memory>
#include <vector>
#include <string>

struct MonitorStats {
    uint64_t checksMade = 0;
    uint64_t alertsSent = 0;          // drops we caught and alerted on
    uint64_t suppressedAlerts = 0;    // drop was new but dedup said "seen" (Bloom false positive)
    double totalDetectionLatencyMs = 0;
    double cpuMs = 0;                 // real time spent inside the monitor loop

    double avgLatencyMs() const { return alertsSent ? totalDetectionLatencyMs / alertsSent : 0; }
};

// The bot itself. Every simulated millisecond:
//   1. ask the scheduler which items are due (limited by the request budget),
//   2. check each one in the store,
//   3. if it's in stock, ask the dedup filter whether we already alerted,
//   4. alert if new, then reschedule the item.
//
// Adaptive mode: every check also reveals the item's drop history (a real product
// page says "Sold out" instead of "Coming soon"). Items that keep dropping are hot
// -- like hyped releases that restock -- so the monitor spends most of the request
// budget re-checking them, while the rest are swept more slowly to find new hot items.
// Fixed mode checks everything at the same steady interval (classic round-robin).
class Monitor {
public:
    struct Options {
        int checksPerSecond = 200;    // request budget -- the same for every version
        bool adaptive = true;
        bool printAlerts = false;
        bool realtime = false;        // slow down to wall-clock speed for the live demo
        std::string label = "monitor";
    };

    Monitor(SimulatedStore& store, std::unique_ptr<Scheduler> sched,
            std::unique_ptr<Dedup> dedup, const Options& opt);

    void watchAll();                  // start watching every item in the store
    void runFor(uint64_t durationMs);
    const MonitorStats& stats() const { return stats_; }
    Scheduler& scheduler() { return *sched_; }
    Dedup& dedup() { return *dedup_; }

private:
    SimulatedStore& store_;
    std::unique_ptr<Scheduler> sched_;
    std::unique_ptr<Dedup> dedup_;
    Options opt_;
    MonitorStats stats_;
    uint64_t now_ = 0;

    uint64_t baseIntervalMs_;          // N items / budget: how long one full pass takes
    std::vector<uint64_t> knownDrops_; // drops we know each item has had (adaptive)
    uint64_t hotCount_ = 0;            // items known to have dropped >= kHotDrops times

    uint64_t nextInterval(const Item& item);
};
