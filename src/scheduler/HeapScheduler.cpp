#include "HeapScheduler.h"

// Array-backed binary min-heap: children of i are 2i+1 and 2i+2, parent is (i-1)/2.
// pos_ remembers where each item sits so we can update or cancel it in O(log n).

void HeapScheduler::swapNodes(size_t a, size_t b) {
    std::swap(heap_[a], heap_[b]);
    pos_[heap_[a].itemId] = a;
    pos_[heap_[b].itemId] = b;
}

void HeapScheduler::siftUp(size_t i) {
    while (i > 0) {
        size_t parent = (i - 1) / 2;
        ++opCount;
        if (heap_[parent].dueTimeMs <= heap_[i].dueTimeMs) break;
        swapNodes(i, parent);
        i = parent;
    }
}

void HeapScheduler::siftDown(size_t i) {
    const size_t n = heap_.size();
    while (true) {
        size_t smallest = i, l = 2 * i + 1, r = 2 * i + 2;
        if (l < n) { ++opCount; if (heap_[l].dueTimeMs < heap_[smallest].dueTimeMs) smallest = l; }
        if (r < n) { ++opCount; if (heap_[r].dueTimeMs < heap_[smallest].dueTimeMs) smallest = r; }
        if (smallest == i) break;
        swapNodes(i, smallest);
        i = smallest;
    }
}

void HeapScheduler::schedule(const CheckEvent& e) {
    auto it = pos_.find(e.itemId);
    if (it != pos_.end()) {                  // update existing key, then fix the heap
        size_t i = it->second;
        uint64_t old = heap_[i].dueTimeMs;
        heap_[i].dueTimeMs = e.dueTimeMs;
        if (e.dueTimeMs < old) siftUp(i); else siftDown(i);
        return;
    }
    heap_.push_back(e);
    pos_[e.itemId] = heap_.size() - 1;
    siftUp(heap_.size() - 1);
}

bool HeapScheduler::cancel(uint64_t itemId) {
    auto it = pos_.find(itemId);
    if (it == pos_.end()) return false;
    size_t i = it->second;
    size_t last = heap_.size() - 1;
    if (i != last) swapNodes(i, last);
    pos_.erase(itemId);
    heap_.pop_back();
    if (i < heap_.size()) { siftUp(i); siftDown(i); }
    return true;
}

bool HeapScheduler::popDue(uint64_t nowMs, CheckEvent& out) {
    ++opCount;
    if (heap_.empty() || heap_[0].dueTimeMs > nowMs) return false;
    out = heap_[0];
    cancel(out.itemId);                      // remove the root
    return true;
}
