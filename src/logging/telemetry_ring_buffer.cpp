#include "vte/logging/telemetry_ring_buffer.hpp"

#include "vte/types.hpp"

namespace vte::logging
{

template <typename T, std::size_t Capacity>
void TelemetryRingBuffer<T, Capacity>::Append(const T& item) noexcept
{
    const std::size_t write_index = write_index_.load(std::memory_order_relaxed);
    storage_[write_index] = item;
    write_index_.store((write_index + 1) % Capacity, std::memory_order_release);

    const std::size_t current_size = size_.load(std::memory_order_relaxed);
    if (current_size < Capacity)
    {
        size_.store(current_size + 1, std::memory_order_release);
    }
}

template <typename T, std::size_t Capacity>
std::optional<T> TelemetryRingBuffer<T, Capacity>::GetOldest(
    std::size_t offset) const noexcept
{
    const std::size_t current_size = size_.load(std::memory_order_acquire);
    if (offset >= current_size)
    {
        return std::nullopt;
    }

    const std::size_t write_index = write_index_.load(std::memory_order_acquire);
    const std::size_t oldest_index = current_size == Capacity ? write_index : 0;
    return storage_[(oldest_index + offset) % Capacity];
}

template <typename T, std::size_t Capacity>
std::size_t TelemetryRingBuffer<T, Capacity>::Size() const noexcept
{
    return size_.load(std::memory_order_acquire);
}

// These are the concrete combinations currently used by the application and
// tests. Keeping the definitions in this translation unit prevents template
// implementation details from being duplicated in every including source file.
template class TelemetryRingBuffer<TelemetrySample, 3>;
template class TelemetryRingBuffer<TelemetrySample, 4096>;

} // namespace vte::logging
