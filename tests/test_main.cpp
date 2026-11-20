// Minimal tests -- every scheduler must return events in due-time order.
#include "scheduler/RoundRobinScheduler.h"
#include "scheduler/HeapScheduler.h"
#include "scheduler/TimingWheel.h"
#include "dedup/BloomFilter.h"
#include <cassert>
#include <iostream>

static void testOrdering(Scheduler& s, const char* name) {
    s.schedule({1, 30});
    s.schedule({2, 10});
    s.schedule({3, 20});
    // TODO: popDue at increasing times and assert order is 2, 3, 1
    std::cout << "[todo] ordering test for " << name << "\n";
}

static void testBloomNoFalseNegatives() {
    BloomFilter b = BloomFilter::withTarget(1000, 0.01);
    b.insert("jordan-4-bred");
    // TODO: enable once insert/mightContain are implemented
    // assert(b.mightContain("jordan-4-bred"));
    std::cout << "[todo] bloom no-false-negatives test\n";
}

int main() {
    RoundRobinScheduler rr; HeapScheduler heap; TimingWheel wheel;
    testOrdering(rr, "round-robin");
    testOrdering(heap, "heap");
    testOrdering(wheel, "timing wheel");
    testBloomNoFalseNegatives();
    std::cout << "tests finished\n";
}
