#include "monitor/Monitor.h"

Monitor::Monitor(SimulatedStore& store, std::unique_ptr<Scheduler> sched,
                 std::unique_ptr<Dedup> dedup, int checksPerSecond)
    : store_(store), sched_(std::move(sched)), dedup_(std::move(dedup)),
      budget_(checksPerSecond) {}

void Monitor::watchAll() {
    // TODO: for each item in store_, sched_->schedule({id, now + initial interval})
}

void Monitor::runFor(uint64_t durationMs) {
    // TODO: loop: respect budget_, popDue, store_.check(id), dedup, alert, reschedule
    (void)durationMs;
}

uint64_t Monitor::nextInterval(uint64_t itemId) const {
    // TODO: shorter if item changed recently / near release, longer otherwise
    (void)itemId;
    return 1000;
}
