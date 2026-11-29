#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "vte/types.hpp"

namespace vte::faults
{

// Max-heap of fault events (Lecture 10).
// The fault with the highest priority always comes out first.
// If two faults have the same priority, the older one (smaller timestamp) comes first.
// Storage is a fixed array, so nothing is allocated while the engine is running.
class FaultDispatcher
{
public:
    static constexpr std::size_t kCapacity = 4096;

    // Inserts a fault. If the heap is full, the fault is dropped and counted.
    void Push(const FaultEvent& event);

    // Removes and returns the most urgent fault, or std::nullopt if empty.
    [[nodiscard]] std::optional<FaultEvent> PopHighestPriority();

    [[nodiscard]] std::size_t Size() const noexcept { return n_; }
    [[nodiscard]] bool IsEmpty() const noexcept { return n_ == 0; }
    [[nodiscard]] bool IsFull() const noexcept { return n_ == kCapacity; }
    [[nodiscard]] std::size_t DroppedCount() const noexcept { return dropped_; }

private:
    // heap_[0] is not used. Root is heap_[1].
    // Children of i: 2*i and 2*i+1. Parent of i: i/2.
    std::array<FaultEvent, kCapacity + 1> heap_{};
    std::size_t n_ = 0;        // number of faults (index of the last one)
    std::size_t dropped_ = 0;  // faults rejected because the heap was full
};

} // namespace vte::faults
