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
        return a.priority > b.priority;   // higher priority first
    return a.timestamp < b.timestamp;     // same priority: older first
}
} // namespace

// Lecture 10 insert: put the new fault at the next free slot,
// then move it up while it is more urgent than its parent.
// Runtime: O(log n)
void FaultDispatcher::Push(const FaultEvent& event)
{
    if (IsFull())
    {
        dropped_++;
        return;
    }

    n_++;
    std::size_t i = n_;
    while (i > 1 && Before(event, heap_[i / 2]))
    {
        heap_[i] = heap_[i / 2];
        i = i / 2;
    }
    heap_[i] = event;
}

// Lecture 10 delete: take the root, move the last fault to the root,
// then move it down by promoting the more urgent child.
// Runtime: O(log n)
std::optional<FaultEvent> FaultDispatcher::PopHighestPriority()
{
    if (IsEmpty())
        return std::nullopt;

    FaultEvent x = heap_[1];
    heap_[1] = heap_[n_];
    n_--;

    std::size_t i = 1;
    std::size_t j = 2 * i;
    while (j <= n_)
    {
        if (j + 1 <= n_ && Before(heap_[j + 1], heap_[j]))
            j = j + 1;
        if (Before(heap_[j], heap_[i]))
        {
            std::swap(heap_[i], heap_[j]);
            i = j;
            j = 2 * j;
        }
        else
            break;
    }
    return x;
}

} // namespace vte::faults
