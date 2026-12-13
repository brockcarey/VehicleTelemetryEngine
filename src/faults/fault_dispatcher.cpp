#include "vte/faults/fault_dispatcher.hpp"

namespace vte::faults
{


// Return morecritical fault: If a is more critical than b return true.
// Smaller priority number is more critical. If they are equal, the older fault is more critical.
static bool MoreCritical(const FaultEvent& a, const FaultEvent& b)
{
    if(a.priority==b.priority)
        return a.timestamp < b.timestamp;
    return a.priority < b.priority;
}

// Insert fault: insert the new fault at the the end, if this is more critical then move it up.
// O(log n) 
void FaultDispatcher::Push(const FaultEvent& event)
{
    // if the heap is full, we do not add the new fault. Then, increase dropped
    if (IsFull())
    {
        dropped++;
        return;
    }

    int i = n;
    n++;
    // (i-1)/ 2 parent index
    // Add the fault at the end. Then move it up while it is more critical than its parent.
    while (i > 0 && MoreCritical(event, heap[(i - 1) / 2]))
    {
        heap[i] = heap[(i - 1) / 2];   // move parent down
        i = (i - 1) / 2;               // go up one level
    }
    heap[i] = event;
}

// Return the most critical fault (the root).
// Delete the root: Move the last fault to root, then if is less critical move it child.
// O(logN)
std::optional<FaultEvent> FaultDispatcher::PopHighestPriority()
{
    if (IsEmpty())
        return std::nullopt;

    FaultEvent x = heap[0];   // most critical fault
    n--;
    heap[0] = heap[n];        // last fault goes to the root

    int i = 0;                // parent index
    int j = 2 * i + 1;        // left child (2i+1)
    while (j < n)
    {
        if (j + 1 < n && MoreCritical(heap[j + 1], heap[j]))
            j = j + 1;        // right child (2i+2) is more critical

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
