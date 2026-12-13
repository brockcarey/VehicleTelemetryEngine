// Benchmark: Min-Heap vs. Unsorted Queue
// We add 500,000 faults. After each add, we remove the most critical fault.
// We measure the time for both and compare them.
#include <chrono>
#include <cstdlib>
#include <iostream>

#include "vte/faults/fault_dispatcher.hpp"

using namespace std;
using vte::FaultEvent;
using vte::faults::FaultDispatcher;

const int N = 500000;          // number of faults
FaultEvent faults[N];          // test data

// Same rule as the heap: smaller priority first, if equal the older fault first
bool moreCritical(FaultEvent a, FaultEvent b)
{
    if (a.priority != b.priority)
        return a.priority < b.priority;
    return a.timestamp < b.timestamp;
}

// ---------- Baseline: unsorted queue ----------
// Add: put at the end, O(1)
// Remove: check every fault to find the most critical, O(n)
FaultEvent items[5000];
int qn = 0;

void queuePush(FaultEvent f)
{
    items[qn] = f;
    qn++;
}

FaultEvent queuePop()
{
    int best = 0;
    for (int i = 1; i < qn; i++)              // check every fault
        if (moreCritical(items[i], items[best]))
            best = i;
    FaultEvent x = items[best];
    items[best] = items[qn - 1];              // fill the hole with the last fault
    qn--;
    return x;
}

// Random priority like a real car: most faults are normal, few are critical
// 1% P0, 4% P1, 10% P2, 25% P3, 60% P4
int randomPriority()
{
    int r = rand() % 100;
    if (r < 1) return 0;
    if (r < 5) return 1;
    if (r < 15) return 2;
    if (r < 40) return 3;
    return 4;
}

// ---------- Timer ----------
double now()                                  // current time in milliseconds
{
    return chrono::duration<double, milli>(
        chrono::steady_clock::now().time_since_epoch()).count();
}

// ---------- One test ----------
// "waiting" = how many faults are already in the queue
void runTest(int waiting)
{
    // Min-heap
    FaultDispatcher heap;
    for (int i = 0; i < waiting; i++)
        heap.Push(faults[i]);

    double start = now();
    for (int i = 0; i < N; i++)
    {
        heap.Push(faults[i]);
        heap.PopHighestPriority();
    }
    double heapTime = now() - start;

    // Unsorted queue
    qn = 0;
    for (int i = 0; i < waiting; i++)
        queuePush(faults[i]);

    start = now();
    for (int i = 0; i < N; i++)
    {
        queuePush(faults[i]);
        queuePop();
    }
    double queueTime = now() - start;

    cout << waiting << "\t" << heapTime << " ms\t\t" << queueTime << " ms\t\t"
         << queueTime / heapTime << "x faster" << endl;
}

int main()
{
    // Make 500,000 random faults. Priority 0 (critical) to 4 (info).
    srand(42);
    for (int i = 0; i < N; i++)
    {
        faults[i].code = i;
        faults[i].priority = randomPriority();
        faults[i].timestamp = i;
    }

    cout << "Faults: " << N << endl;
    cout << "Waiting\tMin-Heap\t\tUnsorted Queue\t\tSpeedup" << endl;

    runTest(64);
    runTest(256);
    runTest(1024);
    runTest(4000);

    return 0;
}
