#include "RoundRobinScheduler.h"

void RoundRobinScheduler::schedule(const CheckEvent& e) {
    // TODO: if itemId already present, update its dueTime instead of pushing
    items_.push_back(e);
}

bool RoundRobinScheduler::cancel(uint64_t itemId) {
    // TODO: linear search + erase
    (void)itemId;
    return false;
}

bool RoundRobinScheduler::popDue(uint64_t nowMs, CheckEvent& out) {
    // TODO: scan from cursor_, wrap around, return first item with dueTime <= now
    (void)nowMs; (void)out;
    return false;
}
