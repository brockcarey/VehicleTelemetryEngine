// Benchmark: Min-Heap vs. Unsorted Event Queue (baseline).
// For each of 500,000 faults: insert one fault, then remove the most critical one.
// "depth" = how many faults are already waiting in the queue.
#include <chrono>
#include <cstdlib>
#include <iostream>

#include "vte/faults/fault_dispatcher.hpp"

using namespace std;
using vte::FaultEvent;
using vte::faults::FaultDispatcher;

const int N = 500000;   // number of faults

// ---------- Baseline: Unsorted Event Queue ----------
// Insert: O(1)   Remove most critical: O(n) linear search
struct UnsortedQueue
{
    FaultEvent items[FaultDispatcher::kCapacity + 1];
    int n = 0;

    void Push(const FaultEvent& e)
    {
        items[n] = e;
        n++;
    }

    FaultEvent Pop()
    {
        int best = 0;
        for (int i = 1; i < n; i++)
        {
            bool morePriority = items[i].priority < items[best].priority;
            bool sameButOlder = items[i].priority == items[best].priority &&
                                items[i].timestamp < items[best].timestamp;
            if (morePriority || sameButOlder)
                best = i;
        }
        FaultEvent x = items[best];
        items[best] = items[n - 1];   // fill the hole with the last fault
        n--;
        return x;
    }
};

// 1% P0, 4% P1, 10% P2, 25% P3, 60% P4
int RandomPriority()
{
    int r = rand() % 100;
    if (r < 1) return 0;
    if (r < 5) return 1;
    if (r < 15) return 2;
    if (r < 40) return 3;
    return 4;
}

FaultEvent faults[N];
UnsortedQueue list;   // global because it is large

int main()
{
    srand(42);
    for (int i = 0; i < N; i++)
    {
        faults[i].code = rand() % 0xFFFF;
        faults[i].priority = RandomPriority();
        faults[i].timestamp = i;
    }

    cout << "Faults: " << N << endl << endl;
    cout << "Depth\tMin-Heap (ms)\tUnsorted Queue (ms)\tSpeedup" << endl;

    int depths[] = {64, 256, 1024, 4000};
    for (int d = 0; d < 4; d++)
    {
        int depth = depths[d];

        // ----- Min-Heap -----
        FaultDispatcher heap;
        for (int i = 0; i < depth; i++)
            heap.Push(faults[i]);

        auto t0 = chrono::steady_clock::now();
        long long sum1 = 0;
        for (int i = 0; i < N; i++)
        {
            heap.Push(faults[i]);
            sum1 += heap.PopHighestPriority()->code;
        }
        auto t1 = chrono::steady_clock::now();

        // ----- Unsorted Event Queue -----
        list.n = 0;
        for (int i = 0; i < depth; i++)
            list.Push(faults[i]);

        auto t2 = chrono::steady_clock::now();
        long long sum2 = 0;
        for (int i = 0; i < N; i++)
        {
            list.Push(faults[i]);
            sum2 += list.Pop().code;
        }
        auto t3 = chrono::steady_clock::now();

        double heapMs = chrono::duration<double, milli>(t1 - t0).count();
        double listMs = chrono::duration<double, milli>(t3 - t2).count();

        cout << depth << "\t" << heapMs << "\t\t" << listMs << "\t\t" << listMs / heapMs << "x";
        if (sum1 != sum2)
            cout << "   (MISMATCH!)";   // both must remove the same faults
        cout << endl;
    }
    return 0;
}
