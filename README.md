# BotSniper

CSC 212 Data Structures project (URI, Fall 2026).

/// Problem and Motivation ///

Limited drops and timed releases have been plagued by bots for the longest time. Customers try to buy concert tickets to their favorite artist or buy a new shoe release of anticipated shoes, these things have become incredibly difficult or impossible with the influence of sniping bots that can beat any human speed. Additionally these bots are extremely useful at getting news, data and prices the secondf they are released or hit the internet. This project auims at creating an open source template for such a bot that can track items and data across simulated internet websites.

/// Data and Structures ///

// Group 1: Scheduling //
1. Round-robin array 
Every item sits in a plain list. To find what's due, you walk down the list one item at a time and wrap back to the start when you hit the end. It's like a teacher calling roll every few minutes to see who has a question. It's simple, but finding the next due item can mean looking at all N items, so it's O(n). With 1 million items it falls far behind.

2. Binary heap 
This is the priority queue you've seen in class. Items are arranged as a tree where every parent is due sooner than its children, so the soonest item is always at the top. Grabbing the top is instant. Adding or removing an item means it "bubbles" up or down the tree to its correct spot, which takes about log n steps (around 20 steps for a million items). This is the standard textbook answer.

3. Timing wheel (advanced structure)
Picture a clock face with, say, 256 slots, where each slot is one millisecond. To schedule an item due 37 ms from now, you drop it into the slot 37 positions ahead of the clock hand. As time passes, the hand moves forward one slot per tick, and everything in that slot is due, so you fire all of it. There's no sorting or comparing, just "compute the slot, drop it in." That makes adding, cancelling, and firing all O(1), the same speed whether you have 1,000 items or 1 million.

// Group 2: Deduplication //

4. Hash set (baseline)
This is the std::unordered_set you know. It stores every drop ID you've seen, and lookup is O(1). It's always 100% correct, but it stores the whole key for every item, so memory grows quickly.

5. Bloom filter (advanced structure)
This is a long row of bits, all starting at 0. To add an item, you run it through k different hash functions (say 7). Each gives you a position, and you flip those 7 bits to 1. To check an item, you hash it the same 7 ways and look at those bits:
- If any bit is 0: definitely never seen. That answer is always correct.
- If all bits are 1: probably seen. Other items may have happened to set those same bits.

/// Benchmark ///

Additionally\, this project compares the runtime and speeds of using different data structures in fufilling the bots purpose for a learning and technical standpoint. For different cases and data numbers one structure can be comparatively faster at times than another and the results from our runs are shown below.

/// Results ///

All numbers below come from running the programs in this repo (Release build). Benchmark times change a little between runs and computers, but the trends stay the same.

// Tests (run_tests) //

All tests passed. The tests check that all three schedulers fire items in the right order at exactly the right millisecond, that cancelling and rescheduling work, that 20,000 random items all fire on time in both the heap and the timing wheel, that a tiny wheel (4 slots x 3 levels) stays correct while constantly cascading, and that the Bloom filter never gives a false negative.

// The race (botsniper) //

Both bots watch the same simulated store: 10,000 items, 10 simulated minutes, 200 checks per second, random seed 42, so both see the same 2,985 drops.

| | Naive (round-robin + fixed interval + hash set) | Smart (timing wheel + adaptive checking + Bloom filter) |
|---|---|---|
| Drops caught | 299 of 2,985 (10.0%) | 1,143 of 2,985 (38.3%) |
| Average time from drop to alert | 2.71 s | 1.46 s |
| Requests used | 120,000 | 107,785 |

The smart bot catches 3.8x as many drops with fewer requests. Most of that gain comes from the checking strategy (re-checking items that keep dropping). The data structures are what keep that strategy cheap as the number of items grows, which the two benchmarks below measure.

// Scheduler benchmark (bench_scheduler) //

Average time per check (pop the next due item and reschedule it), 3 runs each:

| Items watched | Round-robin | Binary heap | Timing wheel |
|---|---|---|---|
| 1,000 | 23,715 ns | 239 ns | 304 ns |
| 10,000 | 29,056 ns | 235 ns | 120 ns |
| 100,000 | not run (too slow) | 477 ns | 180 ns |
| 1,000,000 | not run (too slow) | 1,453 ns | 570 ns |

- At 1 million items the timing wheel is about 2.5x faster than the heap.
- Round-robin is about 100x slower than the heap even at 1,000 items, because every lookup scans the list.
- At 1,000 items the heap is slightly faster: the wheel has a fixed cost for ticking through its slots, which only pays off with more items.
- The wheel uses more memory: about 84 bytes per item vs 60 for the heap at 1 million items.

![Scheduler runtime vs number of items](plots/scheduler_runtime.png)

// Deduplication benchmark (bench_bloom) //

100,000 alerts stored, then 200,000 keys that were never added are checked. Any "probably seen" on those is a false positive.

| Target error rate | Bloom filter memory | Measured false positives | Formula prediction |
|---|---|---|---|
| 10% | 58.5 KB | 10.1% | 10.1% |
| 1% | 117 KB | 1.01% | 1.00% |
| 0.1% | 175.5 KB | 0.11% | 0.10% |
| 0.01% | 234 KB | 0.009% | 0.010% |

- The hash set needs about 5.9 MB (6,038 KB) for the same 100,000 alerts, with no errors.
- At a 1% error rate the Bloom filter uses about 2% of the hash set's memory, and lookups were faster (50 ns vs 85 ns).
- The measured error rates match the formula (1 - e^(-kn/m))^k.
- A false positive means one new drop gets no alert, so the live bot uses the 0.1% setting.

![Bloom filter false-positive rate vs memory](plots/bloom_fp.png)

/// Build and Run ///

Remove-Item -Recurse -Force build -ErrorAction SilentlyContinue
cmake -B build
cmake --build build --config Release

.\build\Release\run_tests.exe

.\build\Release\botsniper.exe
.\build\Release\botsniper.exe --mode smart --live --seconds 60

/// Team ///

Creators: Olaniyi Alabi and Kyle Simmons

- For ethical and legal reasons this bot runs only against simulated store items




