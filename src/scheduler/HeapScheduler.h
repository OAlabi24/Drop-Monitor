#pragma once
#include "Scheduler.h"
#include <vector>
#include <unordered_map>

// Baseline 2: binary min-heap keyed by dueTimeMs. O(log n) schedule / pop.
// Hand-written (not std::priority_queue) so cancel() and op counting are possible.
class HeapScheduler : public Scheduler {
public:
    void schedule(const CheckEvent& e) override;
    bool cancel(uint64_t itemId) override;
    bool popDue(uint64_t nowMs, CheckEvent& out) override;
    size_t size() const override { return heap_.size(); }

private:
    std::vector<CheckEvent> heap_;
    std::unordered_map<uint64_t, size_t> pos_;   // itemId -> index in heap_

    void siftUp(size_t i);
    void siftDown(size_t i);
    void swapNodes(size_t a, size_t b);
};
