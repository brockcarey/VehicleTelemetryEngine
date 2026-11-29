#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>
#include <random>
#include <stdexcept>
#include <tuple>
#include <vector>

#include "vte/thresholds/threshold_engine.hpp"

namespace
{
bool track_allocations = false;
std::size_t allocation_count = 0;
}

void* operator new(std::size_t size)
{
    if (track_allocations)
    {
        ++allocation_count;
    }
    if (void* memory = std::malloc(size == 0 ? 1 : size))
    {
        return memory;
    }
    throw std::bad_alloc();
}

void* operator new[](std::size_t size)
{
    return ::operator new(size);
}

void operator delete(void* memory) noexcept
{
    std::free(memory);
}

void operator delete[](void* memory) noexcept
{
    ::operator delete(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    ::operator delete(memory);
}

void operator delete[](void* memory, std::size_t) noexcept
{
    ::operator delete(memory);
}

namespace
{
using vte::TelemetrySample;
using vte::thresholds::InsertResult;
using vte::thresholds::QueryStatus;
using vte::thresholds::ThresholdEngine;

void Check(bool condition, const char* message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

void CheckRotations()
{
    for (const auto& values : std::array<std::array<double, 3>, 4>{
             {{{3, 2, 1}}, {{1, 2, 3}}, {{3, 1, 2}}, {{1, 3, 2}}}})
    {
        ThresholdEngine tree(3);
        for (double value : values)
        {
            Check(tree.Insert({1, value, 0}) == InsertResult::Inserted, "Rotation insert failed");
        }
        std::array<TelemetrySample, 3> output{};
        const auto result = tree.QueryRange(1, 1, 3, output.data(), output.size());
        Check(tree.Height() == 2 && result.status == QueryStatus::Ok && result.matched == 3,
              "Tree did not rebalance");
        Check(output[0].value == 1 && output[1].value == 2 && output[2].value == 3,
              "Rotation changed query ordering");
    }
}

void CheckRangesAndCapacity()
{
    ThresholdEngine tree(6);
    Check(tree.QueryRange(7, 0, 10, nullptr, 0).status == QueryStatus::Ok,
          "Empty query failed");
    const std::array<TelemetrySample, 6> samples{{
        {7, 10, 4}, {8, 5, 1}, {7, 5, 3}, {7, 5, 2}, {7, 5, 2}, {7, 0, 1}
    }};
    for (const auto& sample : samples)
    {
        Check(tree.Insert(sample) == InsertResult::Inserted, "Insert failed");
    }
    Check(tree.Size() == 6 && tree.Capacity() == 6 &&
          tree.Insert({7, 1, 5}) == InsertResult::Full,
          "Capacity was not enforced");

    std::array<TelemetrySample, 6> output{};
    const auto full = tree.QueryRange(7, 5, 10, output.data(), output.size());
    Check(full.status == QueryStatus::Ok && full.written == 4 && full.matched == 4,
          "Inclusive range or signal filter failed");
    Check(output[0].value == 5 && output[0].timestamp == 2 &&
          output[1].value == 5 && output[1].timestamp == 2 &&
          output[2].value == 5 && output[2].timestamp == 3 && output[3].value == 10,
          "Duplicate retention or ordering failed");
    const auto short_result = tree.QueryRange(7, 5, 10, output.data(), 2);
    Check(short_result.status == QueryStatus::BufferTooSmall && short_result.written == 2 &&
          short_result.matched == 4, "Truncated result was not reported");
    const auto count_only = tree.QueryRange(7, 5, 5, nullptr, 0);
    Check(count_only.status == QueryStatus::BufferTooSmall && count_only.written == 0 &&
          count_only.matched == 3, "Count-only query failed");
    Check(tree.QueryRange(8, 0, 10, output.data(), output.size()).matched == 1,
          "Signal filtering failed");
    Check(tree.QueryRange(7, 11, 12, output.data(), output.size()).matched == 0,
          "Nonmatching range failed");

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    ThresholdEngine invalid_values(2);
    Check(invalid_values.Insert({7, nan, 0}) == InsertResult::InvalidValue &&
          invalid_values.Insert({7, infinity, 0}) == InsertResult::InvalidValue &&
          invalid_values.Size() == 0,
          "Non-finite samples were accepted");
    Check(tree.QueryRange(7, 2, 1, output.data(), output.size()).status == QueryStatus::InvalidRange &&
          tree.QueryRange(7, nan, 1, output.data(), output.size()).status == QueryStatus::InvalidRange &&
          tree.QueryRange(7, 0, infinity, output.data(), output.size()).status == QueryStatus::InvalidRange &&
          tree.QueryRange(7, 0, 1, nullptr, 1).status == QueryStatus::InvalidBuffer,
          "Invalid query was accepted");
    ThresholdEngine empty(0);
    Check(empty.Insert({1, 1, 0}) == InsertResult::Full, "Zero capacity was not enforced");
}

void CheckAgainstReference()
{
    constexpr std::size_t count = 10000;
    ThresholdEngine tree(count);
    std::vector<TelemetrySample> samples;
    samples.reserve(count);
    std::mt19937 generator(1234);
    for (std::size_t i = 0; i < count; ++i)
    {
        TelemetrySample sample{generator() % 5, static_cast<double>(generator() % 101) - 50,
                               generator() % 100};
        samples.push_back(sample);
        Check(tree.Insert(sample) == InsertResult::Inserted, "Random insert failed");
    }
    Check(tree.Height() <= 20, "Tree height exceeded the AVL bound");
    std::vector<TelemetrySample> output(count);
    for (std::uint32_t signal = 0; signal < 5; ++signal)
    {
        for (int low = -50; low <= 50; low += 10)
        {
            std::vector<TelemetrySample> expected;
            for (const auto& sample : samples)
            {
                if (sample.signal_id == signal && sample.value >= low && sample.value <= low + 15)
                {
                    expected.push_back(sample);
                }
            }
            std::sort(expected.begin(), expected.end(), [](const auto& a, const auto& b) {
                return std::tie(a.value, a.timestamp) < std::tie(b.value, b.timestamp);
            });
            const auto result = tree.QueryRange(signal, low, low + 15, output.data(), output.size());
            Check(result.status == QueryStatus::Ok && result.matched == expected.size() &&
                  result.written == expected.size(), "Query differs from reference count");
            for (std::size_t i = 0; i < expected.size(); ++i)
            {
                Check(output[i].signal_id == expected[i].signal_id &&
                      output[i].value == expected[i].value &&
                      output[i].timestamp == expected[i].timestamp,
                      "Query differs from reference values");
            }
        }
    }
}

void CheckSortedInputAndAllocations()
{
    constexpr std::size_t count = 4096;
    ThresholdEngine tree(count);
    std::array<TelemetrySample, count> output{};
    allocation_count = 0;
    track_allocations = true;
    bool inserted = true;
    for (std::size_t i = 0; i < count; ++i)
    {
        inserted = (tree.Insert({1, static_cast<double>(i), i}) == InsertResult::Inserted) && inserted;
    }
    const auto result = tree.QueryRange(1, 0, count - 1, output.data(), output.size());
    track_allocations = false;
    Check(inserted && result.status == QueryStatus::Ok && result.matched == count,
          "Sorted input query failed");
    Check(tree.Height() <= 13, "Sorted input was not balanced");
    Check(allocation_count == 0, "Insert or query allocated after initialization");
}
}

int main()
{
    try
    {
        CheckRotations();
        CheckRangesAndCapacity();
        CheckAgainstReference();
        CheckSortedInputAndAllocations();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
