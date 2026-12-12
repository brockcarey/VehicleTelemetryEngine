#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "vte/types.hpp"

namespace vte::thresholds
{

enum class InsertResult
{
    Inserted,
    Full,
    InvalidValue
};

enum class QueryStatus
{
    Ok,
    BufferTooSmall,
    InvalidRange,
    InvalidBuffer
};

struct QueryResult
{
    QueryStatus status;
    std::size_t written;
    std::size_t matched;
};

class ThresholdEngine
{
public:
    explicit ThresholdEngine(std::size_t capacity);
    ThresholdEngine(const ThresholdEngine&) = delete;
    ThresholdEngine& operator=(const ThresholdEngine&) = delete;
    ThresholdEngine(ThresholdEngine&&) = delete;
    ThresholdEngine& operator=(ThresholdEngine&&) = delete;

    [[nodiscard]] InsertResult Insert(const TelemetrySample& sample);
    [[nodiscard]] QueryResult QueryRange(
        std::uint32_t signal_id,
        double minimum_value,
        double maximum_value,
        TelemetrySample* output,
        std::size_t output_capacity) const noexcept;

    [[nodiscard]] std::size_t Size() const noexcept;
    [[nodiscard]] std::size_t Capacity() const noexcept;
    [[nodiscard]] std::size_t Height() const noexcept;

private:
    static constexpr std::size_t kNone = std::numeric_limits<std::size_t>::max();

    struct Node
    {
        TelemetrySample sample;
        std::size_t left = kNone;
        std::size_t right = kNone;
        std::size_t height = 1;
    };

    [[nodiscard]] std::size_t NodeHeight(std::size_t index) const noexcept;
    void UpdateHeight(std::size_t index) noexcept;
    [[nodiscard]] std::size_t RotateLeft(std::size_t index) noexcept;
    [[nodiscard]] std::size_t RotateRight(std::size_t index) noexcept;
    [[nodiscard]] std::size_t InsertNode(std::size_t root, std::size_t inserted) noexcept;
    void CollectRange(
        std::size_t root,
        std::uint32_t signal_id,
        double minimum_value,
        double maximum_value,
        TelemetrySample* output,
        std::size_t output_capacity,
        QueryResult& result) const noexcept;

    std::vector<Node> nodes_;
    std::size_t capacity_;
    std::size_t root_ = kNone;
};

} // namespace vte::thresholds
