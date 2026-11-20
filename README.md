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

5. Bloom filter (your advanced structure)
This is a long row of bits, all starting at 0. To add an item, you run it through k different hash functions (say 7). Each gives you a position, and you flip those 7 bits to 1. To check an item, you hash it the same 7 ways and look at those bits:
- If any bit is 0: definitely never seen. That answer is always correct.
- If all bits are 1: probably seen. Other items may have happened to set those same bits.

/// Benchmark ///

Additionally\, this project compares the runtime and speeds of using different data structures in fufilling the bots purpose for a learning and technical standpoint. For different cases and data numbers one structure can be comparatively faster at times than another but the results will be shown after this near the projects full completion

/// Build and Run ///



/// Team ///

Creators: Olaniyi Alabi and Kyle Simmons

- For ethical and legal reasons this bot runs only against simulated store items




