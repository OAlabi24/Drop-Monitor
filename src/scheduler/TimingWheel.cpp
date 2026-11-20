#include "TimingWheel.h"

TimingWheel::TimingWheel(uint64_t tickMs, size_t slotsPerLevel, size_t levels)
    : tickMs_(tickMs), slots_(slotsPerLevel), levels_(levels),
      wheels_(levels, std::vector<Bucket>(slotsPerLevel)) {}

void TimingWheel::schedule(const CheckEvent& e) {
    // TODO: cancel existing entry for this item, then place()
    (void)e;
}

bool TimingWheel::cancel(uint64_t itemId) {
    // TODO: look up Handle in index_, erase from its bucket
    (void)itemId;
    return false;
}

bool TimingWheel::popDue(uint64_t nowMs, CheckEvent& out) {
    // TODO: advanceTo(nowMs); if ready_ not empty, pop front into out
    (void)nowMs; (void)out;
    return false;
}

void TimingWheel::advanceTo(uint64_t nowMs) { (void)nowMs; /* TODO */ }
void TimingWheel::cascade(size_t level)      { (void)level; /* TODO */ }
void TimingWheel::place(const CheckEvent& e) { (void)e;     /* TODO */ }
