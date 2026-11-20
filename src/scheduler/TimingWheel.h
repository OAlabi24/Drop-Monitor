#pragma once
#include "Scheduler.h"
#include <vector>
#include <list>
#include <unordered_map>

// Advanced structure: hierarchical timing wheel.
// Circular arrays of time buckets; far-future events sit in coarser wheels
// and cascade down as time advances. O(1) schedule / cancel / expire.
class TimingWheel : public Scheduler {
public:
    // tickMs: width of one bucket. slotsPerLevel: buckets per wheel. levels: number of wheels.
    TimingWheel(uint64_t tickMs = 1, size_t slotsPerLevel = 256, size_t levels = 4);

    void schedule(const CheckEvent& e) override;
    bool cancel(uint64_t itemId) override;
    bool popDue(uint64_t nowMs, CheckEvent& out) override;
    size_t size() const override { return count_; }

private:
    using Bucket = std::list<CheckEvent>;
    struct Handle { size_t level; size_t slot; Bucket::iterator it; };

    uint64_t tickMs_;
    size_t slots_;
    size_t levels_;
    uint64_t currentTick_ = 0;
    size_t count_ = 0;

    std::vector<std::vector<Bucket>> wheels_;     // wheels_[level][slot]
    std::unordered_map<uint64_t, Handle> index_;  // itemId -> where it lives (for O(1) cancel)
    Bucket ready_;                                // events that have expired, waiting to be popped

    void advanceTo(uint64_t nowMs);   // move currentTick_ forward, expiring buckets
    void cascade(size_t level);       // pull a coarse bucket down into finer wheels
    void place(const CheckEvent& e);  // pick level + slot for an event
};
