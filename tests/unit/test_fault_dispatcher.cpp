// Unit tests for the fault dispatcher (min-heap, P0 = most critical).
#include <cstdlib>
#include <iostream>

#include "vte/faults/fault_dispatcher.hpp"

using namespace std;
using vte::FaultEvent;
using vte::faults::FaultDispatcher;

int failures = 0;

void Check(bool ok, const char* what)
{
    if (ok)
        cout << "  PASS  " << what << endl;
    else
    {
        cout << "  FAIL  " << what << endl;
        failures++;
    }
}

FaultEvent Make(int code, int priority, int time)
{
    FaultEvent e;
    e.code = code;
    e.priority = priority;
    e.timestamp = time;
    return e;
}

int main()
{
    // Test 1: empty heap
    {
        FaultDispatcher d;
        Check(d.IsEmpty(), "new heap is empty");
        Check(!d.PopHighestPriority(), "pop on empty heap returns nothing");
    }

    // Test 2: most critical fault comes out first
    {
        FaultDispatcher d;
        d.Push(Make(100, 4, 1));   // P4 info
        d.Push(Make(200, 0, 2));   // P0 critical (brake)
        d.Push(Make(300, 2, 3));   // P2 medium
        d.Push(Make(400, 1, 4));   // P1 high
        d.Push(Make(500, 3, 5));   // P3 low

        int expected[] = {200, 400, 300, 500, 100};
        bool ok = true;
        for (int k = 0; k < 5; k++)
        {
            FaultEvent f = *d.PopHighestPriority();
            if (f.code != expected[k])
                ok = false;
        }
        Check(ok, "faults come out in priority order (P0, P1, P2, P3, P4)");
        Check(d.IsEmpty(), "heap is empty after popping everything");
    }

    // Test 3: same priority -> older fault first
    {
        FaultDispatcher d;
        d.Push(Make(1, 3, 30));
        d.Push(Make(2, 3, 10));
        d.Push(Make(3, 3, 20));
        int a = d.PopHighestPriority()->code;
        int b = d.PopHighestPriority()->code;
        int c = d.PopHighestPriority()->code;
        Check(a == 2 && b == 3 && c == 1, "same priority: older fault first");
    }

    // Test 4: after deleting the root, the last child must still be checked
    {
        FaultDispatcher d;
        d.Push(Make(10, 0, 1));
        d.Push(Make(20, 1, 2));
        d.Push(Make(30, 3, 3));
        d.PopHighestPriority();    // removes P0
        Check(d.PopHighestPriority()->code == 20, "heap stays correct after delete (P0, P1, P3 case)");
    }

    // Test 5: 3000 random faults come out sorted
    {
        FaultDispatcher d;
        srand(7);
        for (int i = 0; i < 3000; i++)
            d.Push(Make(i, rand() % 5, i));

        bool ok = true;
        int last = -1;
        while (!d.IsEmpty())
        {
            int p = d.PopHighestPriority()->priority;
            if (p < last)
                ok = false;
            last = p;
        }
        Check(ok, "3000 random faults come out sorted (P0 first)");
    }

    // Test 6: full heap does not grow, extra faults are counted
    {
        FaultDispatcher d;
        for (int i = 0; i < FaultDispatcher::kCapacity + 10; i++)
            d.Push(Make(i, 1, i));
        Check(d.IsFull(), "heap is full at capacity");
        Check(d.DroppedCount() == 10, "extra faults are counted as dropped");
    }

    if (failures == 0)
    {
        cout << "All tests passed" << endl;
        return 0;
    }
    cout << "Some tests FAILED" << endl;
    return 1;
}
