#pragma once
#include "Scheduler.h"
#include <vector>

// Baseline 1: plain array, scanned in order. O(n) to find what's due.
class RoundRobinScheduler : public Scheduler {
public:
    void schedule(const CheckEvent& e) override;
    bool cancel(uint64_t itemId) override;
    bool popDue(uint64_t nowMs, CheckEvent& out) override;
    size_t size() const override { return items_.size(); }

private:
    std::vector<CheckEvent> items_;
    size_t cursor_ = 0;
};
