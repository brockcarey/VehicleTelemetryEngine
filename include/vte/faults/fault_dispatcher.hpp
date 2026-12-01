#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "vte/types.hpp"

namespace vte::faults
{

// Min-heap of fault events.
// Priority P0 is the most critical (e.g. brake failure); larger numbers are less urgent.
// The fault with the lowest priority number always comes out first.
// If two faults have the same priority, the older one (smaller timestamp) comes first.
// Storage is a fixed array, so nothing is allocated while the engine is running.
class FaultDispatcher
{
public:
    static constexpr std::size_t kCapacity = 4096;

    // Inserts a fault. If the heap is full, the fault is dropped and counted.
    void Push(const FaultEvent& event);

    // Removes and returns the most critical fault, or std::nullopt if empty.
    [[nodiscard]] std::optional<FaultEvent> PopHighestPriority();

    [[nodiscard]] std::size_t Size() const noexcept { return n_; }
    [[nodiscard]] bool IsEmpty() const noexcept { return n_ == 0; }
    [[nodiscard]] bool IsFull() const noexcept { return n_ == kCapacity; }
    [[nodiscard]] std::size_t DroppedCount() const noexcept { return dropped_; }

private:
    // Root is heap_[0].
    // Children of i: 2*i+1 and 2*i+2. Parent of i: (i-1)/2.
    std::array<FaultEvent, kCapacity> heap_{};
    std::size_t n_ = 0;        // number of faults in the heap
    std::size_t dropped_ = 0;  // faults rejected because the heap was full
};

} // namespace vte::faults
