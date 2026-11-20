#include "HeapScheduler.h"

void HeapScheduler::schedule(const CheckEvent& e) {
    // TODO: if item exists, update key and sift; else push_back + siftUp
    (void)e;
}

bool HeapScheduler::cancel(uint64_t itemId) {
    // TODO: swap with last, pop, re-sift
    (void)itemId;
    return false;
}

bool HeapScheduler::popDue(uint64_t nowMs, CheckEvent& out) {
    // TODO: if heap_[0].dueTimeMs <= now, remove root and return it
    (void)nowMs; (void)out;
    return false;
}

void HeapScheduler::siftUp(size_t i)   { (void)i; /* TODO */ }
void HeapScheduler::siftDown(size_t i) { (void)i; /* TODO */ }
void HeapScheduler::swapNodes(size_t a, size_t b) { (void)a; (void)b; /* TODO */ }
