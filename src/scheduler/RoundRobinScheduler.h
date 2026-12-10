#pragma once
#include "Scheduler.h"
#include <vector>
#include <unordered_map>

// Baseline 1: unsorted array, scanned in order from a rotating cursor.
// Finding a due item can mean looking at all n items -> O(n) per pop.
// (A small id->index map keeps schedule/cancel cheap so the benchmark measures
//  the cost of the *scan*, which is the real weakness of this approach.)
class RoundRobinScheduler : public Scheduler {
public:
    void schedule(const CheckEvent& e) override;
    bool cancel(uint64_t itemId) override;
    bool popDue(uint64_t nowMs, CheckEvent& out) override;
    size_t size() const override { return items_.size(); }

private:
    std::vector<CheckEvent> items_;
    std::unordered_map<uint64_t, size_t> index_;   // itemId -> position in items_
    size_t cursor_ = 0;

    void removeAt(size_t i);
};
