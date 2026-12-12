#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "vte/types.hpp"

namespace vte::routing
{

// Routes CAN frames to handlers by arbitration ID.
//
// Lookup order in Find (first match wins):
//   1. Exact route  - hash map with separate chaining, O(1) average
//   2. Prefix route - bit-level binary trie, longest-prefix match, O(W),
//                     W = 11 (standard) or 29 (extended) ID bits
//   3. Default route, if one is set
//
// All buckets, entries and trie nodes are preallocated in the constructor.
// Register/Find/Dispatch do not allocate. Not thread-safe.
class MessageRouter
{
public:
    using Handler = void (*)(const CanFrame&);

    enum class Match
    {
        None,
        Exact,
        Prefix,
        Default,
        Invalid
    };

    struct Stats
    {
        std::uint64_t total = 0;
        std::uint64_t exact = 0;
        std::uint64_t prefix = 0;
        std::uint64_t fallback = 0;
        std::uint64_t unrouted = 0;
        std::uint64_t invalid = 0;
    };

    static constexpr std::size_t kDefaultExactCapacity = 2048;
    static constexpr std::size_t kDefaultPrefixNodeCapacity = 4096;

    explicit MessageRouter(
        std::size_t exact_capacity = kDefaultExactCapacity,
        std::size_t prefix_node_capacity = kDefaultPrefixNodeCapacity);

    // Exact routes. Registering an existing ID replaces its handler.
    // Throws std::out_of_range for an ID too wide for its format,
    // std::invalid_argument for a null handler, std::length_error when full.
    void Register(std::uint32_t arbitration_id, bool is_extended, Handler handler);
    bool Unregister(std::uint32_t arbitration_id, bool is_extended) noexcept;

    // Prefix routes: the leading prefix_length bits (MSB first) of the
    // 11- or 29-bit ID must match. Example: (0x7E8, 8, false) covers 0x7E8-0x7EF.
    void RegisterPrefix(
        std::uint32_t prefix, std::uint32_t prefix_length, bool is_extended, Handler handler);
    bool UnregisterPrefix(
        std::uint32_t prefix, std::uint32_t prefix_length, bool is_extended) noexcept;

    // Inclusive range that must be one aligned power-of-two block
    // (for example 0x400-0x4FF). Throws std::invalid_argument otherwise.
    void RegisterRange(std::uint32_t first_id, std::uint32_t last_id, bool is_extended, Handler handler);

    void SetDefault(Handler handler) noexcept;

    // Returns the handler for the frame, or nullptr if none matches or the
    // frame is malformed (ID too wide for its format, or payload_size > 8).
    [[nodiscard]] Handler Find(const CanFrame& frame) const;
    [[nodiscard]] Handler Find(const CanFrame& frame, Match& match) const noexcept;

    // Find, call the handler, update Stats. Returns how the frame matched.
    Match Dispatch(const CanFrame& frame);

    [[nodiscard]] const Stats& GetStats() const noexcept { return stats_; }
    void ResetStats() noexcept { stats_ = Stats{}; }

    [[nodiscard]] std::size_t ExactRouteCount() const noexcept { return exact_size_; }
    [[nodiscard]] std::size_t ExactCapacity() const noexcept { return entries_.size(); }
    [[nodiscard]] std::size_t BucketCount() const noexcept { return buckets_.size(); }
    [[nodiscard]] std::size_t LongestChain() const noexcept;
    [[nodiscard]] std::size_t PrefixRouteCount() const noexcept { return prefix_size_; }
    [[nodiscard]] std::size_t PrefixNodesUsed() const noexcept { return trie_used_; }

    [[nodiscard]] static bool IsValid(const CanFrame& frame) noexcept;

private:
    static constexpr std::uint32_t kNone = std::numeric_limits<std::uint32_t>::max();
    static constexpr std::uint32_t kStandardBits = 11;
    static constexpr std::uint32_t kExtendedBits = 29;

    struct Entry
    {
        std::uint32_t key = 0;   // ID, with bit 31 set for extended frames
        Handler handler = nullptr;
        std::uint32_t next = kNone;
    };

    struct TrieNode
    {
        std::uint32_t child[2] = {kNone, kNone};
        Handler handler = nullptr;
    };

    static std::uint32_t MakeKey(std::uint32_t id, bool is_extended) noexcept;
    static std::uint32_t Mix(std::uint32_t key) noexcept;
    static std::uint32_t Width(bool is_extended) noexcept;
    static void CheckId(std::uint32_t id, bool is_extended);

    [[nodiscard]] std::size_t BucketOf(std::uint32_t key) const noexcept;
    [[nodiscard]] Handler FindPrefix(std::uint32_t id, bool is_extended) const noexcept;

    // Hash map: buckets_ hold the head entry index of each chain.
    std::vector<std::uint32_t> buckets_;
    std::vector<Entry> entries_;
    std::uint32_t free_head_ = kNone;   // recycled entries
    std::uint32_t next_unused_ = 0;     // first never-used entry
    std::size_t exact_size_ = 0;

    // Trie: node 0 = standard root, node 1 = extended root.
    std::vector<TrieNode> trie_;
    std::size_t trie_used_ = 2;
    std::size_t prefix_size_ = 0;

    Handler default_ = nullptr;
    Stats stats_{};
};

} // namespace vte::routing
