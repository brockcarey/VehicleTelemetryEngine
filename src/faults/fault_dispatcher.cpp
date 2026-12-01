#include "vte/faults/fault_dispatcher.hpp"

#include <utility>

namespace vte::faults
{

namespace
{
// Returns true if fault a must come out before fault b.
bool Before(const FaultEvent& a, const FaultEvent& b)
{
    if (a.priority != b.priority)
        return a.priority < b.priority;   // lower number = more critical (P0 first)
    return a.timestamp < b.timestamp;     // same priority: older first
}
} // namespace

// Insert: put the new fault at the next free slot,
// then move it up while it is more critical than its parent.
// Runtime: O(log n)
void FaultDispatcher::Push(const FaultEvent& event)
{
    if (IsFull())
    {
        dropped_++;
        return;
    }

    std::size_t i = n_;
    n_++;
    while (i > 0 && Before(event, heap_[(i - 1) / 2]))
    {
        heap_[i] = heap_[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    heap_[i] = event;
}

// Extract: take the root, move the last fault to the root,
// then move it down by promoting the more critical child.
// Runtime: O(log n)
std::optional<FaultEvent> FaultDispatcher::PopHighestPriority()
{
    if (IsEmpty())
        return std::nullopt;

    FaultEvent x = heap_[0];
    n_--;
    heap_[0] = heap_[n_];

    std::size_t i = 0;
    std::size_t j = 2 * i + 1;
    while (j < n_)
    {
        if (j + 1 < n_ && Before(heap_[j + 1], heap_[j]))
            j = j + 1;
        if (Before(heap_[j], heap_[i]))
        {
            std::swap(heap_[i], heap_[j]);
            i = j;
            j = 2 * i + 1;
        }
        else
            break;
    }
    return x;
}

} // namespace vte::faults
