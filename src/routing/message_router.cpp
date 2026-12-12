#include "vte/routing/message_router.hpp"

#include <stdexcept>

namespace vte::routing
{

namespace
{
std::size_t NextPowerOfTwo(std::size_t n) noexcept
{
    std::size_t p = 1;
    while (p < n)
    {
        p <<= 1;
    }
    return p;
}
} // namespace

MessageRouter::MessageRouter(std::size_t exact_capacity, std::size_t prefix_node_capacity)
{
    if (exact_capacity == 0 || exact_capacity >= kNone)
    {
        throw std::invalid_argument("exact_capacity must be between 1 and 2^32-2");
    }
    if (prefix_node_capacity < 2 || prefix_node_capacity >= kNone)
    {
        throw std::invalid_argument("prefix_node_capacity must be at least 2");
    }
    // Buckets sized so a full table stays at load factor <= 0.75: no rehashing.
    buckets_.assign(NextPowerOfTwo(exact_capacity + exact_capacity / 3 + 1), kNone);
    entries_.resize(exact_capacity);
    trie_.resize(prefix_node_capacity);
}

std::uint32_t MessageRouter::MakeKey(std::uint32_t id, bool is_extended) noexcept
{
    return id | (is_extended ? 0x80000000u : 0u);
}

// Murmur3 fmix32: spreads sequential CAN IDs evenly across buckets.
std::uint32_t MessageRouter::Mix(std::uint32_t key) noexcept
{
    key ^= key >> 16;
    key *= 0x85ebca6bu;
    key ^= key >> 13;
    key *= 0xc2b2ae35u;
    key ^= key >> 16;
    return key;
}

std::uint32_t MessageRouter::Width(bool is_extended) noexcept
{
    return is_extended ? kExtendedBits : kStandardBits;
}

void MessageRouter::CheckId(std::uint32_t id, bool is_extended)
{
    if ((id >> Width(is_extended)) != 0)
    {
        throw std::out_of_range("CAN ID does not fit its 11/29-bit format");
    }
}

bool MessageRouter::IsValid(const CanFrame& frame) noexcept
{
    return (frame.arbitration_id >> Width(frame.is_extended)) == 0 && frame.payload_size <= 8;
}

std::size_t MessageRouter::BucketOf(std::uint32_t key) const noexcept
{
    return Mix(key) & (buckets_.size() - 1);
}

void MessageRouter::Register(std::uint32_t arbitration_id, bool is_extended, Handler handler)
{
    CheckId(arbitration_id, is_extended);
    if (handler == nullptr)
    {
        throw std::invalid_argument("handler must not be null");
    }
    const std::uint32_t key = MakeKey(arbitration_id, is_extended);
    std::uint32_t& head = buckets_[BucketOf(key)];
    for (std::uint32_t i = head; i != kNone; i = entries_[i].next)
    {
        if (entries_[i].key == key)
        {
            entries_[i].handler = handler;
            return;
        }
    }

    std::uint32_t slot = kNone;
    if (free_head_ != kNone)
    {
        slot = free_head_;
        free_head_ = entries_[slot].next;
    }
    else if (next_unused_ < entries_.size())
    {
        slot = next_unused_++;
    }
    else
    {
        throw std::length_error("exact route table is full");
    }

    entries_[slot] = Entry{key, handler, head};
    head = slot;
    ++exact_size_;
}

bool MessageRouter::Unregister(std::uint32_t arbitration_id, bool is_extended) noexcept
{
    if ((arbitration_id >> Width(is_extended)) != 0)
    {
        return false;
    }
    const std::uint32_t key = MakeKey(arbitration_id, is_extended);
    std::uint32_t* link = &buckets_[BucketOf(key)];
    while (*link != kNone)
    {
        const std::uint32_t i = *link;
        if (entries_[i].key == key)
        {
            *link = entries_[i].next;
            entries_[i] = Entry{0, nullptr, free_head_};
            free_head_ = i;
            --exact_size_;
            return true;
        }
        link = &entries_[i].next;
    }
    return false;
}

void MessageRouter::RegisterPrefix(
    std::uint32_t prefix, std::uint32_t prefix_length, bool is_extended, Handler handler)
{
    CheckId(prefix, is_extended);
    const std::uint32_t width = Width(is_extended);
    if (prefix_length > width)
    {
        throw std::out_of_range("prefix_length exceeds the ID width");
    }
    if (handler == nullptr)
    {
        throw std::invalid_argument("handler must not be null");
    }

    // Count the nodes this path still needs, so a full pool changes nothing.
    std::uint32_t node = is_extended ? 1u : 0u;
    std::uint32_t depth = 0;
    while (depth < prefix_length)
    {
        const std::uint32_t bit = (prefix >> (width - 1 - depth)) & 1u;
        if (trie_[node].child[bit] == kNone)
        {
            break;
        }
        node = trie_[node].child[bit];
        ++depth;
    }
    if (trie_used_ + (prefix_length - depth) > trie_.size())
    {
        throw std::length_error("prefix trie node pool is full");
    }
    for (; depth < prefix_length; ++depth)
    {
        const std::uint32_t bit = (prefix >> (width - 1 - depth)) & 1u;
        const auto fresh = static_cast<std::uint32_t>(trie_used_++);
        trie_[fresh] = TrieNode{};
        trie_[node].child[bit] = fresh;
        node = fresh;
    }
    if (trie_[node].handler == nullptr)
    {
        ++prefix_size_;
    }
    trie_[node].handler = handler;
}

bool MessageRouter::UnregisterPrefix(
    std::uint32_t prefix, std::uint32_t prefix_length, bool is_extended) noexcept
{
    const std::uint32_t width = Width(is_extended);
    if ((prefix >> width) != 0 || prefix_length > width)
    {
        return false;
    }
    std::uint32_t node = is_extended ? 1u : 0u;
    for (std::uint32_t depth = 0; depth < prefix_length; ++depth)
    {
        node = trie_[node].child[(prefix >> (width - 1 - depth)) & 1u];
        if (node == kNone)
        {
            return false;
        }
    }
    if (trie_[node].handler == nullptr)
    {
        return false;
    }
    // The path stays in place and is reused if this prefix is registered again.
    trie_[node].handler = nullptr;
    --prefix_size_;
    return true;
}

void MessageRouter::RegisterRange(
    std::uint32_t first_id, std::uint32_t last_id, bool is_extended, Handler handler)
{
    CheckId(first_id, is_extended);
    CheckId(last_id, is_extended);
    if (last_id < first_id)
    {
        throw std::invalid_argument("last_id is below first_id");
    }
    const std::uint64_t span = std::uint64_t{last_id} - first_id + 1;
    if ((span & (span - 1)) != 0 || (first_id & (span - 1)) != 0)
    {
        throw std::invalid_argument("range must be one aligned power-of-two block");
    }
    std::uint32_t free_bits = 0;
    while ((std::uint64_t{1} << free_bits) < span)
    {
        ++free_bits;
    }
    RegisterPrefix(first_id, Width(is_extended) - free_bits, is_extended, handler);
}

void MessageRouter::SetDefault(Handler handler) noexcept
{
    default_ = handler;
}

MessageRouter::Handler MessageRouter::FindPrefix(std::uint32_t id, bool is_extended) const noexcept
{
    const std::uint32_t width = Width(is_extended);
    std::uint32_t node = is_extended ? 1u : 0u;
    Handler best = trie_[node].handler;
    for (std::uint32_t depth = 0; depth < width; ++depth)
    {
        node = trie_[node].child[(id >> (width - 1 - depth)) & 1u];
        if (node == kNone)
        {
            break;
        }
        if (trie_[node].handler != nullptr)
        {
            best = trie_[node].handler;
        }
    }
    return best;
}

MessageRouter::Handler MessageRouter::Find(const CanFrame& frame, Match& match) const noexcept
{
    if (!IsValid(frame))
    {
        match = Match::Invalid;
        return nullptr;
    }
    const std::uint32_t key = MakeKey(frame.arbitration_id, frame.is_extended);
    for (std::uint32_t i = buckets_[BucketOf(key)]; i != kNone; i = entries_[i].next)
    {
        if (entries_[i].key == key)
        {
            match = Match::Exact;
            return entries_[i].handler;
        }
    }
    if (Handler h = FindPrefix(frame.arbitration_id, frame.is_extended))
    {
        match = Match::Prefix;
        return h;
    }
    if (default_ != nullptr)
    {
        match = Match::Default;
        return default_;
    }
    match = Match::None;
    return nullptr;
}

MessageRouter::Handler MessageRouter::Find(const CanFrame& frame) const
{
    Match ignored = Match::None;
    return Find(frame, ignored);
}

MessageRouter::Match MessageRouter::Dispatch(const CanFrame& frame)
{
    ++stats_.total;
    Match match = Match::None;
    Handler handler = Find(frame, match);
    switch (match)
    {
    case Match::Exact:
        ++stats_.exact;
        break;
    case Match::Prefix:
        ++stats_.prefix;
        break;
    case Match::Default:
        ++stats_.fallback;
        break;
    case Match::Invalid:
        ++stats_.invalid;
        return match;
    case Match::None:
        ++stats_.unrouted;
        return match;
    }
    handler(frame);
    return match;
}

std::size_t MessageRouter::LongestChain() const noexcept
{
    std::size_t longest = 0;
    for (std::uint32_t head : buckets_)
    {
        std::size_t length = 0;
        for (std::uint32_t i = head; i != kNone; i = entries_[i].next)
        {
            ++length;
        }
        if (length > longest)
        {
            longest = length;
        }
    }
    return longest;
}

} // namespace vte::routing
