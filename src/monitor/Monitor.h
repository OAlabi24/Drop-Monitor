#pragma once
#include "scheduler/Scheduler.h"
#include "dedup/Dedup.h"
#include "SimulatedStore.h"
#include <memory>

struct MonitorStats {
    uint64_t checksMade = 0;
    uint64_t dropsCaught = 0;
    uint64_t dropsMissed = 0;
    double totalDetectionLatencyMs = 0;
};

// Ties it together: pulls due checks from the scheduler, asks the store,
// dedups, prints alerts, and reschedules each item (hot items sooner, cold later).
class Monitor {
public:
    Monitor(SimulatedStore& store, std::unique_ptr<Scheduler> sched,
            std::unique_ptr<Dedup> dedup, int checksPerSecond);

    void watchAll();               // schedule every item in the store
    void runFor(uint64_t durationMs);
    const MonitorStats& stats() const { return stats_; }

private:
    SimulatedStore& store_;
    std::unique_ptr<Scheduler> sched_;
    std::unique_ptr<Dedup> dedup_;
    int budget_;                   // max checks per second (same for every version)
    MonitorStats stats_;

    uint64_t nextInterval(uint64_t itemId) const;   // adaptive backoff policy
};
