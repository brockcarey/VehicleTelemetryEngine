#pragma once

#include <optional>

#include "vte/types.hpp"

namespace vte::faults
{

// Min-heap of faults. P0 is the most critical fault.
// The root heap[0] is always the most critical fault.
// Children of i: 2*i+1 and 2*i+2. Parent of i: (i-1)/2.
class FaultDispatcher
{
public:
    static const int kCapacity = 4096;

    // Add a fault to the heap.
    void Push(const FaultEvent& event);

    // Remove and return the most critical fault. Returns nothing if the heap is empty.
    std::optional<FaultEvent> PopHighestPriority();

    int Size() const { return n; }
    bool IsEmpty() const { return n == 0; }
    bool IsFull() const { return n == kCapacity; }
    int DroppedCount() const { return dropped; }

private:
    FaultEvent heap[kCapacity];  // fixed size array, no new/delete
    int n = 0;                   // number of faults in the heap
    int dropped = 0;             // faults lost because the heap was full
};

} // namespace vte::faults
