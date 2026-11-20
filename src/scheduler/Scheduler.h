#pragma once
#include <cstdint>
#include <cstddef>

// One "check this item at time T" event.
struct CheckEvent {
    uint64_t itemId;
    uint64_t dueTimeMs;   // when the item should next be checked
};

// Common interface so the monitor and benchmarks can swap implementations.
// Baselines: RoundRobinScheduler, HeapScheduler. Advanced: TimingWheel.
class Scheduler {
public:
    virtual ~Scheduler() = default;

    virtual void schedule(const CheckEvent& e) = 0;   // add / reschedule an item
    virtual bool cancel(uint64_t itemId) = 0;         // stop watching an item
    virtual bool popDue(uint64_t nowMs, CheckEvent& out) = 0; // next event due at or before now
    virtual size_t size() const = 0;
    bool empty() const { return size() == 0; }

    // Operation counter for op-count benchmarks (comparisons / element touches).
    uint64_t opCount = 0;
};
