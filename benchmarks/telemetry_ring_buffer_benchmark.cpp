#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <new>
#include <optional>
#include <vector>

#include "vte/logging/telemetry_ring_buffer.hpp"
#include "vte/types.hpp"

namespace
{
constexpr std::size_t kFrameCount = 500'000;
constexpr std::size_t kWindowCapacity = 4096;

std::atomic<std::size_t> g_allocation_count{0};
volatile std::uint64_t g_sink = 0;

void* Allocate(std::size_t size)
{
    if (size == 0)
    {
        size = 1;
    }
    if (void* memory = std::malloc(size))
    {
        g_allocation_count.fetch_add(1, std::memory_order_relaxed);
        return memory;
    }
    throw std::bad_alloc{};
}

void* operator_new(std::size_t size)
{
    return Allocate(size);
}

void operator_delete(void* memory) noexcept
{
    std::free(memory);
}

struct Result
{
    double total_milliseconds{};
    double throughput_frames_per_second{};
    std::uint64_t p99_nanoseconds{};
    std::size_t heap_allocations{};
};

vte::TelemetrySample MakeSample(std::size_t index)
{
    return vte::TelemetrySample{
        static_cast<std::uint32_t>(index % 16),
        static_cast<double>((index * 17) % 1000) / 10.0,
        static_cast<std::uint64_t>(index)};
}

std::uint64_t Percentile99(std::vector<std::uint64_t>& samples)
{
    std::sort(samples.begin(), samples.end());
    const std::size_t index = (samples.size() - 1) * 99 / 100;
    return samples[index];
}

Result BenchmarkRingBuffer()
{
    using RingBuffer = vte::logging::TelemetryRingBuffer<
        vte::TelemetrySample, kWindowCapacity>;

    RingBuffer buffer;
    std::vector<std::uint64_t> latencies;
    latencies.reserve(kFrameCount);
    g_allocation_count.store(0, std::memory_order_relaxed);

    const auto start = std::chrono::steady_clock::now();
    for (std::size_t index = 0; index < kFrameCount; ++index)
    {
        const auto operation_start = std::chrono::steady_clock::now();
        buffer.Append(MakeSample(index));
        const std::optional<vte::TelemetrySample> oldest = buffer.GetOldest(0);
        const auto operation_end = std::chrono::steady_clock::now();
        latencies.push_back(static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                operation_end - operation_start)
                .count()));
        g_sink += oldest->signal_id;
    }
    const auto end = std::chrono::steady_clock::now();

    const double milliseconds =
        std::chrono::duration<double, std::milli>(end - start).count();
    return Result{
        milliseconds,
        static_cast<double>(kFrameCount) / (milliseconds / 1000.0),
        Percentile99(latencies),
        g_allocation_count.load(std::memory_order_relaxed)};
}

Result BenchmarkDeque()
{
    std::deque<vte::TelemetrySample> buffer;
    std::mutex mutex;
    std::vector<std::uint64_t> latencies;
    latencies.reserve(kFrameCount);
    g_allocation_count.store(0, std::memory_order_relaxed);

    const auto start = std::chrono::steady_clock::now();
    for (std::size_t index = 0; index < kFrameCount; ++index)
    {
        const auto operation_start = std::chrono::steady_clock::now();
        std::optional<vte::TelemetrySample> oldest;
        {
            std::lock_guard<std::mutex> lock(mutex);
            buffer.push_back(MakeSample(index));
            if (buffer.size() > kWindowCapacity)
            {
                buffer.pop_front();
            }
            if (!buffer.empty())
            {
                oldest = buffer.front();
            }
        }
        const auto operation_end = std::chrono::steady_clock::now();
        latencies.push_back(static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                operation_end - operation_start)
                .count()));
        g_sink += oldest->signal_id;
    }
    const auto end = std::chrono::steady_clock::now();

    const double milliseconds =
        std::chrono::duration<double, std::milli>(end - start).count();
    return Result{
        milliseconds,
        static_cast<double>(kFrameCount) / (milliseconds / 1000.0),
        Percentile99(latencies),
        g_allocation_count.load(std::memory_order_relaxed)};
}

void PrintRow(const char* label, double value, const char* unit)
{
    std::cout << std::left << std::setw(32) << label << std::right
              << std::setw(14) << std::fixed << std::setprecision(3) << value
              << ' ' << unit << '\n';
}
} // namespace

void* operator new(std::size_t size)
{
    return operator_new(size);
}

void* operator new[](std::size_t size)
{
    return operator_new(size);
}

void operator delete(void* memory) noexcept
{
    operator_delete(memory);
}

void operator delete[](void* memory) noexcept
{
    operator_delete(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    operator_delete(memory);
}

void operator delete[](void* memory, std::size_t) noexcept
{
    operator_delete(memory);
}

int main()
{
    const Result ring = BenchmarkRingBuffer();
    const Result deque = BenchmarkDeque();

    std::cout << "Telemetry ring buffer benchmark (" << kFrameCount
              << " frames, window capacity " << kWindowCapacity << ")\n\n";
    std::cout << "Metric                         Static Ring Buffer  Mutex std::deque\n";
    PrintRow("Total execution time", ring.total_milliseconds, "ms");
    PrintRow("Throughput", ring.throughput_frames_per_second, "frames/sec");
    PrintRow("p99 operation latency", static_cast<double>(ring.p99_nanoseconds), "ns");
    PrintRow("Runtime heap allocations", static_cast<double>(ring.heap_allocations), "count");
    PrintRow("Baseline total execution time", deque.total_milliseconds, "ms");
    PrintRow("Baseline throughput", deque.throughput_frames_per_second, "frames/sec");
    PrintRow("Baseline p99 operation latency", static_cast<double>(deque.p99_nanoseconds), "ns");
    PrintRow("Baseline heap allocations", static_cast<double>(deque.heap_allocations), "count");

    std::cout << "\nImprovement ratios (higher is better)\n";
    PrintRow("Execution time", deque.total_milliseconds / ring.total_milliseconds, "x");
    PrintRow("Throughput", ring.throughput_frames_per_second /
                              deque.throughput_frames_per_second,
             "x");
    PrintRow("p99 latency", static_cast<double>(deque.p99_nanoseconds) /
                             static_cast<double>(ring.p99_nanoseconds),
             "x");
    std::cout << "\nChecksum: " << g_sink << '\n';
}
