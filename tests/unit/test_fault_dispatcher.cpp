// Unit tests for the fault dispatcher (min-heap, P0 = most critical).
#include <cstdlib>
#include <iostream>

#include "vte/faults/fault_dispatcher.hpp"

using vte::FaultEvent;
using vte::faults::FaultDispatcher;

static int failures = 0;

static void Check(bool ok, const char* what)
{
    std::cout << (ok ? "  PASS  " : "  FAIL  ") << what << "\n";
    if (!ok)
        failures++;
}

static FaultEvent Make(std::uint32_t code, std::uint8_t priority, std::uint64_t time)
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
        Check(d.IsEmpty(), "new dispatcher is empty");
        Check(!d.PopHighestPriority().has_value(), "pop on empty returns nothing");
    }

    // Test 2: most critical comes out first
    {
        FaultDispatcher d;
        d.Push(Make(100, 4, 1));   // P4 info
        d.Push(Make(200, 0, 2));   // P0 critical (brake)
        d.Push(Make(300, 2, 3));   // P2 medium
        d.Push(Make(400, 1, 4));   // P1 high
        d.Push(Make(500, 3, 5));   // P3 low

        std::uint32_t expected[] = {200, 400, 300, 500, 100};
        bool ok = true;
        for (std::uint32_t code : expected)
        {
            auto f = d.PopHighestPriority();
            if (!f || f->code != code)
                ok = false;
        }
        Check(ok, "faults come out in priority order");
        Check(d.IsEmpty(), "dispatcher is empty after popping everything");
    }

    // Test 3: same priority -> older first
    {
        FaultDispatcher d;
        d.Push(Make(1, 3, 30));
        d.Push(Make(2, 3, 10));
        d.Push(Make(3, 3, 20));
        bool ok = d.PopHighestPriority()->code == 2 &&
                  d.PopHighestPriority()->code == 3 &&
                  d.PopHighestPriority()->code == 1;
        Check(ok, "same priority: older fault first");
    }

    // Test 4: after deleting the root, the last child must still be compared
    // (the case that breaks a "while (j < n-1)" loop)
    {
        FaultDispatcher d;
        d.Push(Make(10, 0, 1));
        d.Push(Make(20, 1, 2));
        d.Push(Make(30, 3, 3));
        (void)d.PopHighestPriority();  // removes P0
        Check(d.PopHighestPriority()->code == 20, "heap stays correct after delete (P0,P1,P3 case)");
    }

    // Test 5: random faults always come out in non-increasing priority
    {
        FaultDispatcher d;
        std::srand(7);
        for (int i = 0; i < 3000; i++)
            d.Push(Make(i, static_cast<std::uint8_t>(std::rand() % 5), i));
        bool ok = true;
        int last = -1;
        while (!d.IsEmpty())
        {
            int p = d.PopHighestPriority()->priority;
            if (p < last)
                ok = false;
            last = p;
        }
        Check(ok, "3000 random faults come out sorted by priority (P0 first)");
    }

    // Test 6: full heap drops new faults instead of growing
    {
        FaultDispatcher d;
        for (std::size_t i = 0; i < FaultDispatcher::kCapacity + 10; i++)
            d.Push(Make(static_cast<std::uint32_t>(i), 1, i));
        Check(d.IsFull(), "heap is full at capacity");
        Check(d.DroppedCount() == 10, "extra faults are counted as dropped");
    }

    std::cout << (failures == 0 ? "All tests passed\n" : "Some tests FAILED\n");
    return failures == 0 ? 0 : 1;
}
