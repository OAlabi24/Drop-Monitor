#include "monitor/Monitor.h"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <thread>

Monitor::Monitor(SimulatedStore& store, std::unique_ptr<Scheduler> sched,
                 std::unique_ptr<Dedup> dedup, const Options& opt)
    : store_(store), sched_(std::move(sched)), dedup_(std::move(dedup)), opt_(opt) {
    // With N items and B checks/sec, checking everyone once takes N/B seconds.
    baseIntervalMs_ = std::max<uint64_t>(1, store_.numItems() * 1000 / std::max(1, opt_.checksPerSecond));
    knownDrops_.assign(store_.numItems(), 0);
}

void Monitor::watchAll() {
    // Spread first checks evenly over one pass so we don't start with a burst.
    for (uint64_t id = 0; id < store_.numItems(); ++id)
        sched_->schedule({id, now_ + (id * baseIntervalMs_) / store_.numItems()});
}

// An item counts as hot once it has dropped this many times.
static const uint64_t kHotDrops = 2;

uint64_t Monitor::nextInterval(const Item& item) {
    if (!opt_.adaptive) return baseIntervalMs_;      // round-robin: same interval forever

    uint64_t& known = knownDrops_[item.id];
    if (known < kHotDrops && item.dropId >= kHotDrops) ++hotCount_;   // just became hot
    known = item.dropId;
    const bool hot = known >= kHotDrops;

    // Split the budget (checks per second) between the two groups so total demand
    // matches the budget -- no requests wasted, none over the limit:
    //   hot items  get up to 75% of the budget (each at most 4 checks/sec)
    //   cold items share the rest, so we keep discovering new hot items.
    const double budget = opt_.checksPerSecond;
    const uint64_t coldCount = store_.numItems() - hotCount_;
    double hotRate  = std::min(0.75 * budget, hotCount_ * 4.0);
    double coldRate = budget - hotRate;

    if (hot) return std::max<uint64_t>(250, uint64_t(hotCount_ * 1000.0 / hotRate));
    return std::max<uint64_t>(1, uint64_t(coldCount * 1000.0 / coldRate));
}

void Monitor::runFor(uint64_t durationMs) {
    auto cpuStart = std::chrono::steady_clock::now();
    auto wallStart = cpuStart;
    const double perMs = opt_.checksPerSecond / 1000.0;
    double allowance = 0;                // token bucket for the request budget
    const uint64_t end = now_ + durationMs;

    for (; now_ < end; ++now_) {
        store_.tick(now_);
        allowance = std::min(allowance + perMs, std::max(1.0, perMs * 50));

        CheckEvent ev;
        while (allowance >= 1.0 && sched_->popDue(now_, ev)) {
            allowance -= 1.0;
            const Item& item = store_.check(ev.itemId);
            stats_.checksMade++;

            if (item.inStock) {
                std::string key = std::to_string(item.id) + "#" + std::to_string(item.dropId);
                if (!dedup_->mightContain(key)) {
                    dedup_->insert(key);
                    stats_.alertsSent++;
                    double latency = double(now_ - item.lastDropTimeMs);
                    stats_.totalDetectionLatencyMs += latency;
                    if (opt_.printAlerts) {
                        std::cout << "[" << std::setw(7) << std::fixed << std::setprecision(1)
                                  << now_ / 1000.0 << "s] " << opt_.label << "  RESTOCK: "
                                  << std::left << std::setw(24) << item.name << std::right
                                  << " $" << std::setprecision(2) << item.price
                                  << "  detected in " << std::setprecision(2) << latency / 1000.0 << "s\n";
                    }
                }
            }
            sched_->schedule({ev.itemId, now_ + nextInterval(item)});
        }

        if (opt_.realtime && now_ % 50 == 0) {   // pace the demo to real time
            std::this_thread::sleep_until(wallStart + std::chrono::milliseconds(now_ - (end - durationMs)));
        }
    }
    store_.finish();
    stats_.cpuMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - cpuStart).count();
}
