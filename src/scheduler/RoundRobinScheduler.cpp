#include "RoundRobinScheduler.h"

void RoundRobinScheduler::schedule(const CheckEvent& e) {
    ++opCount;
    auto it = index_.find(e.itemId);
    if (it != index_.end()) {            // already watched: just update its time
        items_[it->second].dueTimeMs = e.dueTimeMs;
        return;
    }
    index_[e.itemId] = items_.size();
    items_.push_back(e);
}

void RoundRobinScheduler::removeAt(size_t i) {
    // Swap with the last element and pop -> O(1) removal from an unsorted array.
    index_.erase(items_[i].itemId);
    if (i != items_.size() - 1) {
        items_[i] = items_.back();
        index_[items_[i].itemId] = i;
    }
    items_.pop_back();
}

bool RoundRobinScheduler::cancel(uint64_t itemId) {
    ++opCount;
    auto it = index_.find(itemId);
    if (it == index_.end()) return false;
    removeAt(it->second);
    return true;
}

bool RoundRobinScheduler::popDue(uint64_t nowMs, CheckEvent& out) {
    const size_t n = items_.size();
    for (size_t step = 0; step < n; ++step) {      // walk the whole list at most once
        if (cursor_ >= items_.size()) cursor_ = 0;  // wrap around
        ++opCount;
        if (items_[cursor_].dueTimeMs <= nowMs) {
            out = items_[cursor_];
            removeAt(cursor_);                      // cursor_ now holds the swapped-in item
            return true;
        }
        ++cursor_;
    }
    return false;
}
