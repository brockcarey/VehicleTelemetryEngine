#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <optional>

namespace vte::logging
{

template <typename T, std::size_t Capacity>
class TelemetryRingBuffer
{
    static_assert(Capacity > 0, "Ring buffer capacity must be positive");

public:
    // Appends an item in O(1). Once full, the oldest retained item is
    // overwritten, preserving the most recent Capacity items.
    void Append(const T& item) noexcept;

    // Returns the item at offset from the oldest retained item in O(1).
    // An offset outside the current window returns std::nullopt.
    [[nodiscard]] std::optional<T> GetOldest(std::size_t offset) const noexcept;

    [[nodiscard]] std::size_t Size() const noexcept;

    static constexpr std::size_t capacity() noexcept
    {
        return Capacity;
    }

private:
    std::array<T, Capacity> storage_{};
    std::atomic<std::size_t> write_index_{0};
    std::atomic<std::size_t> size_{0};
};

} // namespace vte::logging
