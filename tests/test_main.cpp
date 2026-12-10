// Correctness tests. Run from anywhere:  ./run_tests
#include "scheduler/RoundRobinScheduler.h"
#include "scheduler/HeapScheduler.h"
#include "scheduler/TimingWheel.h"
#include "dedup/BloomFilter.h"
#include "dedup/HashSetDedup.h"
#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { ++failures; std::cout << "  FAIL: " << msg << "\n"; } } while (0)

// Pop everything by stepping time forward 1 ms at a time; record (time popped, event).
static std::vector<std::pair<uint64_t, CheckEvent>> drain(Scheduler& s, uint64_t untilMs) {
    std::vector<std::pair<uint64_t, CheckEvent>> out;
    CheckEvent e;
    for (uint64_t now = 0; now <= untilMs; ++now)
        while (s.popDue(now, e)) out.push_back({now, e});
    return out;
}

static void testBasicOrder(Scheduler& s, const char* name) {
    s.schedule({1, 30}); s.schedule({2, 10}); s.schedule({3, 20});
    auto got = drain(s, 50);
    CHECK(got.size() == 3, name << ": expected 3 events, got " << got.size());
    if (got.size() == 3) {
        CHECK(got[0].second.itemId == 2 && got[1].second.itemId == 3 && got[2].second.itemId == 1,
              name << ": wrong order");
        CHECK(got[0].first == 10 && got[1].first == 20 && got[2].first == 30,
              name << ": fired at the wrong time");
    }
    CHECK(s.empty(), name << ": should be empty after draining");
}

static void testCancelAndReschedule(Scheduler& s, const char* name) {
    s.schedule({1, 100}); s.schedule({2, 200}); s.schedule({3, 300});
    CHECK(s.cancel(2), name << ": cancel existing should return true");
    CHECK(!s.cancel(99), name << ": cancel missing should return false");
    s.schedule({3, 50});                       // move item 3 earlier
    auto got = drain(s, 400);
    CHECK(got.size() == 2, name << ": expected 2 events after cancel, got " << got.size());
    if (got.size() == 2) {
        CHECK(got[0].second.itemId == 3 && got[0].first == 50, name << ": reschedule failed");
        CHECK(got[1].second.itemId == 1 && got[1].first == 100, name << ": item 1 wrong");
    }
}

// Random events, including far-future ones that force the wheel to cascade
// between levels. Every event must fire exactly at its due time.
static void testRandomExactTiming(std::unique_ptr<Scheduler> s, const char* name,
                                  size_t n, uint64_t horizon) {
    std::mt19937_64 rng(7);
    std::uniform_int_distribution<uint64_t> due(0, horizon);
    std::map<uint64_t, uint64_t> expected;
    for (uint64_t id = 0; id < n; ++id) { uint64_t d = due(rng); expected[id] = d; s->schedule({id, d}); }
    auto got = drain(*s, horizon + 1);
    CHECK(got.size() == n, name << ": lost or duplicated events (" << got.size() << "/" << n << ")");
    size_t wrong = 0;
    for (auto& p : got) if (p.first != expected[p.second.itemId]) ++wrong;
    CHECK(wrong == 0, name << ": " << wrong << " events fired at the wrong time");
}

static void testBloom() {
    BloomFilter b = BloomFilter::withTarget(10000, 0.01);
    for (int i = 0; i < 10000; ++i) b.insert("drop-" + std::to_string(i));
    int falseNeg = 0;
    for (int i = 0; i < 10000; ++i) if (!b.mightContain("drop-" + std::to_string(i))) ++falseNeg;
    CHECK(falseNeg == 0, "bloom: " << falseNeg << " false negatives (must be 0)");

    int fp = 0;
    for (int i = 0; i < 10000; ++i) if (b.mightContain("other-" + std::to_string(i))) ++fp;
    double rate = fp / 10000.0;
    CHECK(rate < 0.02, "bloom: false-positive rate " << rate << " is way above the 1% target");

    HashSetDedup h;
    for (int i = 0; i < 10000; ++i) h.insert("drop-" + std::to_string(i));
    CHECK(b.memoryBytes() < h.memoryBytes(), "bloom should use less memory than the hash set");
}

int main() {
    std::cout << "Running tests...\n";
    { RoundRobinScheduler s; testBasicOrder(s, "round-robin"); }
    { HeapScheduler s;       testBasicOrder(s, "heap"); }
    { TimingWheel s;         testBasicOrder(s, "timing wheel"); }
    { RoundRobinScheduler s; testCancelAndReschedule(s, "round-robin"); }
    { HeapScheduler s;       testCancelAndReschedule(s, "heap"); }
    { TimingWheel s;         testCancelAndReschedule(s, "timing wheel"); }

    testRandomExactTiming(std::make_unique<HeapScheduler>(), "heap random", 20000, 200000);
    testRandomExactTiming(std::make_unique<TimingWheel>(),   "wheel random", 20000, 200000);
    // tiny wheel (4 slots x 3 levels = 64 ticks) forces constant cascading + overflow
    testRandomExactTiming(std::make_unique<TimingWheel>(1, 4, 3), "small wheel random", 2000, 5000);
    // 10 ms ticks: events fire within the tick they fall in
    {
        TimingWheel w(10);
        w.schedule({1, 25});
        auto got = drain(w, 40);
        CHECK(got.size() == 1 && got[0].first == 20, "10ms wheel: should fire at start of its 10ms tick");
    }
    testBloom();

    if (failures == 0) std::cout << "All tests passed.\n";
    else std::cout << failures << " test(s) FAILED.\n";
    return failures == 0 ? 0 : 1;
}
