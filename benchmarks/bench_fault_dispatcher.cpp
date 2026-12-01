// Benchmark: Min-Heap fault dispatcher vs. Unsorted Event Queue (baseline).
// P0 is the most critical priority.
//
// The queue is kept at a fixed number of pending faults ("depth").
// For each of 500,000 events: insert one fault, then remove the most urgent one.
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "vte/faults/fault_dispatcher.hpp"

using vte::FaultEvent;
using vte::faults::FaultDispatcher;
using Clock = std::chrono::steady_clock;

// ---------- Baseline: Unsorted Event Queue ----------
// insert: O(1)    remove most urgent: O(n) linear search
struct UnsortedQueue
{
    std::vector<FaultEvent> items;

    explicit UnsortedQueue(std::size_t capacity) { items.reserve(capacity); }

    void Push(const FaultEvent& e) { items.push_back(e); }

    FaultEvent PopHighestPriority()
    {
        std::size_t best = 0;
        for (std::size_t i = 1; i < items.size(); i++)
        {
            const FaultEvent& a = items[i];
            const FaultEvent& b = items[best];
            if (a.priority < b.priority || (a.priority == b.priority && a.timestamp < b.timestamp))
                best = i;
        }
        FaultEvent x = items[best];
        items[best] = items.back();
        items.pop_back();
        return x;
    }
};

// 1% P0 Critical, 4% P1 High, 10% P2 Medium, 25% P3 Low, 60% P4 Info
static std::uint8_t RandomPriority()
{
    int r = std::rand() % 100;
    if (r < 1) return 0;
    if (r < 5) return 1;
    if (r < 15) return 2;
    if (r < 40) return 3;
    return 4;
}

int main(int argc, char** argv)
{
    const std::size_t kEvents = (argc > 1) ? std::strtoul(argv[1], nullptr, 10) : 500000;

    std::srand(42);
    std::vector<FaultEvent> events(kEvents);
    for (std::size_t i = 0; i < kEvents; i++)
    {
        events[i].code = static_cast<std::uint32_t>(std::rand() % 0xFFFF);
        events[i].priority = RandomPriority();
        events[i].timestamp = i;
    }

    std::cout << "Events: " << kEvents << "\n\n";
    std::cout << "Depth    Min-Heap (ms)   Unsorted Queue (ms)   Speedup\n";

    const std::size_t depths[] = {64, 256, 1024, 4000};
    for (std::size_t depth : depths)
    {
        // Min-Heap
        FaultDispatcher heap;
        for (std::size_t i = 0; i < depth; i++)
            heap.Push(events[i]);
        auto t0 = Clock::now();
        std::uint64_t check1 = 0;
        for (std::size_t i = 0; i < kEvents; i++)
        {
            heap.Push(events[i]);
            check1 += heap.PopHighestPriority()->code;
        }
        auto t1 = Clock::now();

        // Unsorted Event Queue
        UnsortedQueue list(depth + 1);
        for (std::size_t i = 0; i < depth; i++)
            list.Push(events[i]);
        auto t2 = Clock::now();
        std::uint64_t check2 = 0;
        for (std::size_t i = 0; i < kEvents; i++)
        {
            list.Push(events[i]);
            check2 += list.PopHighestPriority().code;
        }
        auto t3 = Clock::now();

        double heapMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        double listMs = std::chrono::duration<double, std::milli>(t3 - t2).count();
        std::cout << depth << "\t " << heapMs << "\t\t " << listMs << "\t\t" << listMs / heapMs << "x"
                  << (check1 == check2 ? "" : "   (MISMATCH!)") << "\n";
    }
    return 0;
}
