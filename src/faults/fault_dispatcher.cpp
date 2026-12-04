#include "vte/faults/fault_dispatcher.hpp"

namespace vte::faults
{

// Returns true if fault a is more critical than fault b.
// Smaller priority number = more critical. If equal, the older fault wins.
static bool MoreCritical(const FaultEvent& a, const FaultEvent& b)
{
    if (a.priority != b.priority)
        return a.priority < b.priority;
    return a.timestamp < b.timestamp;
}

// Insert: put the new fault at the end, then move it up
// while it is more critical than its parent. O(log n)
void FaultDispatcher::Push(const FaultEvent& event)
{
    if (IsFull())
    {
        dropped++;
        return;
    }

    int i = n;
    n++;
    while (i > 0 && MoreCritical(event, heap[(i - 1) / 2]))
    {
        heap[i] = heap[(i - 1) / 2];   // move parent down
        i = (i - 1) / 2;               // go up one level
    }
    heap[i] = event;
}

// Delete: take the root, move the last fault to the root, then move it down
// by swapping with its more critical child. O(log n)
std::optional<FaultEvent> FaultDispatcher::PopHighestPriority()
{
    if (IsEmpty())
        return std::nullopt;

    FaultEvent x = heap[0];   // most critical fault
    n--;
    heap[0] = heap[n];        // last fault goes to the root

    int i = 0;
    int j = 2 * i + 1;        // left child
    while (j < n)
    {
        if (j + 1 < n && MoreCritical(heap[j + 1], heap[j]))
            j = j + 1;        // right child is more critical

        if (MoreCritical(heap[j], heap[i]))
        {
            FaultEvent temp = heap[i];
            heap[i] = heap[j];
            heap[j] = temp;
            i = j;
            j = 2 * i + 1;
        }
        else
            break;
    }
    return x;
}

} // namespace vte::faults
