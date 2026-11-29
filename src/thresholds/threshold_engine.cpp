#include "vte/thresholds/threshold_engine.hpp"

#include <algorithm>
#include <cmath>
#include <tuple>

namespace vte::thresholds
{

ThresholdEngine::ThresholdEngine(std::size_t capacity) : capacity_(capacity)
{
    nodes_.reserve(capacity);
}

InsertResult ThresholdEngine::Insert(const TelemetrySample& sample)
{
    if (!std::isfinite(sample.value))
    {
        return InsertResult::InvalidValue;
    }
    if (nodes_.size() == capacity_)
    {
        return InsertResult::Full;
    }

    const std::size_t inserted = nodes_.size();
    nodes_.push_back(Node{sample});
    root_ = InsertNode(root_, inserted);
    return InsertResult::Inserted;
}

std::size_t ThresholdEngine::NodeHeight(std::size_t index) const noexcept
{
    return index == kNone ? 0 : nodes_[index].height;
}

void ThresholdEngine::UpdateHeight(std::size_t index) noexcept
{
    Node& node = nodes_[index];
    node.height = 1 + std::max(NodeHeight(node.left), NodeHeight(node.right));
}

std::size_t ThresholdEngine::RotateLeft(std::size_t index) noexcept
{
    const std::size_t new_root = nodes_[index].right;
    nodes_[index].right = nodes_[new_root].left;
    nodes_[new_root].left = index;
    UpdateHeight(index);
    UpdateHeight(new_root);
    return new_root;
}

std::size_t ThresholdEngine::RotateRight(std::size_t index) noexcept
{
    const std::size_t new_root = nodes_[index].left;
    nodes_[index].left = nodes_[new_root].right;
    nodes_[new_root].right = index;
    UpdateHeight(index);
    UpdateHeight(new_root);
    return new_root;
}

std::size_t ThresholdEngine::InsertNode(std::size_t root, std::size_t inserted) noexcept
{
    if (root == kNone)
    {
        return inserted;
    }

    const auto& sample = nodes_[inserted].sample;
    const auto& current = nodes_[root].sample;
    if (std::tie(sample.signal_id, sample.value, sample.timestamp) <
        std::tie(current.signal_id, current.value, current.timestamp))
    {
        nodes_[root].left = InsertNode(nodes_[root].left, inserted);
    }
    else
    {
        nodes_[root].right = InsertNode(nodes_[root].right, inserted);
    }

    UpdateHeight(root);
    const std::size_t left_height = NodeHeight(nodes_[root].left);
    const std::size_t right_height = NodeHeight(nodes_[root].right);
    if (left_height > right_height + 1)
    {
        const std::size_t left = nodes_[root].left;
        if (NodeHeight(nodes_[left].right) > NodeHeight(nodes_[left].left))
        {
            nodes_[root].left = RotateLeft(left);
        }
        return RotateRight(root);
    }
    if (right_height > left_height + 1)
    {
        const std::size_t right = nodes_[root].right;
        if (NodeHeight(nodes_[right].left) > NodeHeight(nodes_[right].right))
        {
            nodes_[root].right = RotateRight(right);
        }
        return RotateLeft(root);
    }
    return root;
}

QueryResult ThresholdEngine::QueryRange(
    std::uint32_t signal_id,
    double minimum_value,
    double maximum_value,
    TelemetrySample* output,
    std::size_t output_capacity) const noexcept
{
    if (!std::isfinite(minimum_value) || !std::isfinite(maximum_value) ||
        minimum_value > maximum_value)
    {
        return {QueryStatus::InvalidRange, 0, 0};
    }
    if (output == nullptr && output_capacity != 0)
    {
        return {QueryStatus::InvalidBuffer, 0, 0};
    }

    QueryResult result{QueryStatus::Ok, 0, 0};
    CollectRange(root_, signal_id, minimum_value, maximum_value, output, output_capacity, result);
    if (result.matched > result.written)
    {
        result.status = QueryStatus::BufferTooSmall;
    }
    return result;
}

void ThresholdEngine::CollectRange(
    std::size_t root,
    std::uint32_t signal_id,
    double minimum_value,
    double maximum_value,
    TelemetrySample* output,
    std::size_t output_capacity,
    QueryResult& result) const noexcept
{
    if (root == kNone)
    {
        return;
    }

    const Node& node = nodes_[root];
    const TelemetrySample& sample = node.sample;
    if (sample.signal_id > signal_id ||
        (sample.signal_id == signal_id && sample.value >= minimum_value))
    {
        CollectRange(node.left, signal_id, minimum_value, maximum_value, output, output_capacity, result);
    }

    if (sample.signal_id == signal_id && sample.value >= minimum_value && sample.value <= maximum_value)
    {
        if (result.written < output_capacity)
        {
            output[result.written++] = sample;
        }
        ++result.matched;
    }

    if (sample.signal_id < signal_id ||
        (sample.signal_id == signal_id && sample.value <= maximum_value))
    {
        CollectRange(node.right, signal_id, minimum_value, maximum_value, output, output_capacity, result);
    }
}

std::size_t ThresholdEngine::Size() const noexcept
{
    return nodes_.size();
}

std::size_t ThresholdEngine::Capacity() const noexcept
{
    return capacity_;
}

std::size_t ThresholdEngine::Height() const noexcept
{
    return NodeHeight(root_);
}

} // namespace vte::thresholds
