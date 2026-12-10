#include "TimingWheel.h"
#include <stdexcept>

TimingWheel::TimingWheel(uint64_t tickMs, size_t slotsPerLevel, size_t levels)
    : tickMs_(tickMs ? tickMs : 1), slots_(slotsPerLevel), levels_(levels),
      wheels_(levels, std::vector<Bucket>(slotsPerLevel)) {
    if (slots_ < 2 || (slots_ & (slots_ - 1)) != 0)
        throw std::invalid_argument("slotsPerLevel must be a power of two");
    bits_ = 0;
    while ((size_t(1) << bits_) < slots_) ++bits_;
    mask_ = slots_ - 1;
}

// An event belongs on the lowest level whose *higher* digits match the clock.
// Example with 256 slots: if it's due within the current 256-tick window it goes on
// level 0; within the current 65,536-tick window, level 1; and so on.
TimingWheel::Bucket* TimingWheel::bucketFor(uint64_t tick) {
    if (tick < currentTick_) return &ready_;               // already overdue
    for (size_t level = 0; level < levels_; ++level) {
        size_t shiftUp = bits_ * (level + 1);
        bool sameWindow = (shiftUp >= 64) || ((tick >> shiftUp) == (currentTick_ >> shiftUp));
        if (sameWindow) {
            size_t slot = (tick >> (bits_ * level)) & mask_;
            return &wheels_[level][slot];
        }
    }
    return &overflow_;
}

void TimingWheel::move(Bucket& from, Bucket::iterator it, Bucket& to) {
    // splice moves the list node itself, so the iterator stored in index_ stays valid.
    to.splice(to.end(), from, it);
    index_[it->itemId].list = &to;
    ++opCount;
}

void TimingWheel::schedule(const CheckEvent& e) {
    ++opCount;
    cancel(e.itemId);                          // re-scheduling replaces the old entry
    uint64_t tick = e.dueTimeMs / tickMs_;
    Bucket* b = bucketFor(tick);
    b->push_back(e);
    index_[e.itemId] = Handle{b, std::prev(b->end())};
    ++count_;
}

bool TimingWheel::cancel(uint64_t itemId) {
    auto it = index_.find(itemId);
    if (it == index_.end()) return false;
    it->second.list->erase(it->second.it);     // O(1) list erase
    index_.erase(it);
    --count_;
    ++opCount;
    return true;
}

void TimingWheel::processTick() {
    const uint64_t t = currentTick_;

    // 1) Cascade, highest level first. A level-L bucket is due to be split up when
    //    all the lower digits of the clock are zero (the lower wheels just wrapped).
    for (size_t level = levels_ - 1; level >= 1; --level) {
        uint64_t lowerSpan = uint64_t(1) << (bits_ * level);
        if (t % lowerSpan == 0) {
            Bucket& b = wheels_[level][(t >> (bits_ * level)) & mask_];
            ++opCount;
            while (!b.empty()) {
                auto node = b.begin();
                Bucket* dest = bucketFor(node->dueTimeMs / tickMs_);
                move(b, node, *dest);
            }
        }
    }
    // Every time the top wheel wraps, events from overflow may now fit.
    uint64_t topSpan = (bits_ * levels_ >= 64) ? 0 : (uint64_t(1) << (bits_ * levels_));
    if (topSpan && t % topSpan == 0) {
        Bucket tmp; tmp.splice(tmp.end(), overflow_);
        for (auto& e : tmp) index_[e.itemId].list = &tmp;
        while (!tmp.empty()) move(tmp, tmp.begin(), *bucketFor(tmp.front().dueTimeMs / tickMs_));
    }

    // 2) Everything in the level-0 bucket under the hand is due now.
    Bucket& due = wheels_[0][t & mask_];
    ++opCount;
    while (!due.empty()) move(due, due.begin(), ready_);

    ++currentTick_;
}

void TimingWheel::advanceTo(uint64_t nowMs) {
    uint64_t target = nowMs / tickMs_;
    if (count_ == ready_.size()) {             // wheels are empty: jump the hand forward
        if (currentTick_ <= target) currentTick_ = target + 1;
        return;
    }
    while (currentTick_ <= target) processTick();
}

bool TimingWheel::popDue(uint64_t nowMs, CheckEvent& out) {
    advanceTo(nowMs);
    if (ready_.empty()) return false;
    out = ready_.front();
    cancel(out.itemId);
    return true;
}

size_t TimingWheel::memoryBytes() const {
    // Bucket headers + one list node and one index entry per event (estimate).
    size_t perEvent = sizeof(CheckEvent) + 2 * sizeof(void*)                 // list node
                    + sizeof(uint64_t) + sizeof(Handle) + 2 * sizeof(void*);  // hash node
    return levels_ * slots_ * sizeof(Bucket) + count_ * perEvent
         + index_.bucket_count() * sizeof(void*);
}
