// BotSniper demo.
//
//   botsniper                       race: naive vs smart on identical stores (default)
//   botsniper --mode smart --live   live alert feed from the smart monitor in real time
//
// Options: --items N  --seconds S  --budget B (checks/sec)  --seed X
//          --mode race|smart|naive  --live (print alerts, run at real speed)  --alerts
#include "monitor/Monitor.h"
#include "scheduler/RoundRobinScheduler.h"
#include "scheduler/HeapScheduler.h"
#include "scheduler/TimingWheel.h"
#include "dedup/BloomFilter.h"
#include "dedup/HashSetDedup.h"
#include <cstring>
#include <iomanip>
#include <iostream>
#include <string>

struct Args {
    size_t items = 10000;
    uint64_t seconds = 600;
    int budget = 200;
    uint32_t seed = 42;
    std::string mode = "race";
    bool live = false, alerts = false;
};

static Args parse(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        std::string s = argv[i];
        auto next = [&]() { return (i + 1 < argc) ? std::string(argv[++i]) : std::string(); };
        if      (s == "--items")   a.items = std::stoull(next());
        else if (s == "--seconds") a.seconds = std::stoull(next());
        else if (s == "--budget")  a.budget = std::stoi(next());
        else if (s == "--seed")    a.seed = uint32_t(std::stoul(next()));
        else if (s == "--mode")    a.mode = next();
        else if (s == "--live")    a.live = true;
        else if (s == "--alerts")  a.alerts = true;
        else { std::cerr << "unknown option " << s << "\n"; std::exit(1); }
    }
    return a;
}

struct Result { std::string name; MonitorStats st; SimulatedStore::Config cfg;
                uint64_t drops, missed, requests; size_t dedupBytes; };

static Result run(const Args& a, bool smart) {
    SimulatedStore::Config cfg; cfg.numItems = a.items; cfg.seed = a.seed;
    SimulatedStore store(cfg);

    Monitor::Options opt;
    opt.checksPerSecond = a.budget;
    opt.adaptive = smart;
    opt.printAlerts = a.live || a.alerts;
    opt.realtime = a.live;
    opt.label = smart ? "[smart]" : "[naive]";

    std::unique_ptr<Scheduler> sched;
    std::unique_ptr<Dedup> dedup;
    if (smart) {
        sched = std::make_unique<TimingWheel>();
        dedup = std::make_unique<BloomFilter>(BloomFilter::withTarget(100000, 0.001));
    } else {
        sched = std::make_unique<RoundRobinScheduler>();
        dedup = std::make_unique<HashSetDedup>();
    }
    Monitor m(store, std::move(sched), std::move(dedup), opt);
    m.watchAll();
    m.runFor(a.seconds * 1000);
    return {smart ? "Smart (timing wheel + adaptive + Bloom)" : "Naive (round-robin + fixed + hash set)",
            m.stats(), cfg, store.totalDrops(), store.missedDrops(), store.requestCount(),
            m.dedup().memoryBytes()};
}

static void print(const Result& r) {
    double caughtPct = r.drops ? 100.0 * double(r.drops - r.missed) / double(r.drops) : 0;
    std::cout << std::fixed << std::setprecision(2)
              << "  " << r.name << "\n"
              << "    requests made      " << r.requests << "\n"
              << "    drops in store     " << r.drops << "\n"
              << "    drops caught       " << (r.drops - r.missed) << "  (" << caughtPct << "%)\n"
              << "    drops missed       " << r.missed << "\n"
              << "    avg detection      " << r.st.avgLatencyMs() / 1000.0 << " s\n"
              << "    dedup memory       " << r.dedupBytes / 1024.0 << " KB\n"
              << "    CPU time           " << r.st.cpuMs << " ms\n\n";
}

int main(int argc, char** argv) {
    Args a = parse(argc, argv);
    std::cout << "BotSniper -- " << a.items << " simulated items, " << a.seconds
              << " s, budget " << a.budget << " checks/s, seed " << a.seed << "\n\n";

    if (a.mode == "race") {
        Result naive = run(a, false);
        Result smart = run(a, true);
        print(naive);
        print(smart);
    } else if (a.mode == "smart" || a.mode == "naive") {
        print(run(a, a.mode == "smart"));
    } else {
        std::cerr << "mode must be race, smart or naive\n";
        return 1;
    }
    return 0;
}
