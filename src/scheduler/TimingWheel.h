#pragma once
#include "Scheduler.h"
#include <vector>
#include <list>
#include <unordered_map>

// Advanced structure: hierarchical timing wheel.
//
// Think of an odometer. Each wheel ("level") is a circular array of `slots`
// buckets. Level 0 buckets are 1 tick wide, level 1 buckets are `slots` ticks
// wide, level 2 buckets are slots^2 ticks wide, and so on.
//
//  * schedule: compute which level/slot the due time falls in and push the
//    event onto that bucket's list                                    -> O(1)
//  * cancel:   an index remembers which list + node holds the item    -> O(1)
//  * advance:  each tick, empty the level-0 bucket under the "hand". When a
//    lower wheel wraps around, the next bucket of the wheel above is
//    "cascaded" down into finer buckets.                   -> O(1) amortized
//
// Used by the Linux kernel, Kafka and Netty to manage huge numbers of timers.
class TimingWheel : public Scheduler {
public:
    // tickMs: width of one level-0 bucket. slotsPerLevel must be a power of two.
    TimingWheel(uint64_t tickMs = 1, size_t slotsPerLevel = 256, size_t levels = 4);

    void schedule(const CheckEvent& e) override;
    bool cancel(uint64_t itemId) override;
    bool popDue(uint64_t nowMs, CheckEvent& out) override;
    size_t size() const override { return count_; }

    size_t memoryBytes() const;

private:
    using Bucket = std::list<CheckEvent>;
    struct Handle { Bucket* list; Bucket::iterator it; };

    uint64_t tickMs_;
    size_t slots_;
    size_t bits_;        // log2(slots_)
    uint64_t mask_;      // slots_ - 1
    size_t levels_;
    uint64_t currentTick_ = 0;   // next tick that has not been processed yet
    size_t count_ = 0;

    std::vector<std::vector<Bucket>> wheels_;     // wheels_[level][slot]
    std::unordered_map<uint64_t, Handle> index_;  // itemId -> where it lives
    Bucket ready_;                                // expired, waiting to be popped
    Bucket overflow_;                             // further out than the top wheel can see

    void advanceTo(uint64_t nowMs);
    void processTick();                           // handle exactly one tick
    Bucket* bucketFor(uint64_t tick);             // where an event due at `tick` belongs
    void move(Bucket& from, Bucket::iterator it, Bucket& to);
};
