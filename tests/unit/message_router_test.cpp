#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <new>
#include <random>
#include <stdexcept>
#include <unordered_map>

#include "vte/routing/message_router.hpp"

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
using vte::CanFrame;
using vte::routing::MessageRouter;
using Match = MessageRouter::Match;

int failures = 0;

void Check(bool condition, const char* expression, int line)
{
    if (!condition)
    {
        ++failures;
        std::cerr << "FAIL line " << line << ": " << expression << '\n';
    }
}

#define CHECK(condition) Check((condition), #condition, __LINE__)

template <typename Function>
bool Throws(Function function)
{
    try
    {
        function();
    }
    catch (const std::exception&)
    {
        return true;
    }
    return false;
}

// Handlers are plain function pointers, so they record calls in globals.
int hits_a = 0;
int hits_b = 0;
int hits_c = 0;
int hits_default = 0;
std::uint32_t last_id = 0;

void HandlerA(const CanFrame& f) { ++hits_a; last_id = f.arbitration_id; }
void HandlerB(const CanFrame& f) { ++hits_b; last_id = f.arbitration_id; }
void HandlerC(const CanFrame& f) { ++hits_c; last_id = f.arbitration_id; }
void HandlerDefault(const CanFrame& f) { ++hits_default; last_id = f.arbitration_id; }

void ResetHits()
{
    hits_a = hits_b = hits_c = hits_default = 0;
    last_id = 0;
}

CanFrame Frame(std::uint32_t id, bool extended = false, std::uint8_t size = 8)
{
    CanFrame frame{};
    frame.arbitration_id = id;
    frame.is_extended = extended;
    frame.payload_size = size;
    return frame;
}

void TestExactRoutes()
{
    MessageRouter router;
    router.Register(0x0C0, false, HandlerA);
    router.Register(0x0D0, false, HandlerB);
    CHECK(router.Find(Frame(0x0C0)) == HandlerA);
    CHECK(router.Find(Frame(0x0D0)) == HandlerB);
    CHECK(router.Find(Frame(0x0E0)) == nullptr);
    CHECK(router.ExactRouteCount() == 2);

    router.Register(0x0C0, false, HandlerC);  // replace
    CHECK(router.Find(Frame(0x0C0)) == HandlerC);
    CHECK(router.ExactRouteCount() == 2);

    CHECK(router.Unregister(0x0C0, false));
    CHECK(!router.Unregister(0x0C0, false));
    CHECK(router.Find(Frame(0x0C0)) == nullptr);
    CHECK(router.ExactRouteCount() == 1);
}

void TestStandardAndExtendedAreSeparate()
{
    MessageRouter router;
    router.Register(0x100, false, HandlerA);
    router.Register(0x100, true, HandlerB);
    CHECK(router.Find(Frame(0x100, false)) == HandlerA);
    CHECK(router.Find(Frame(0x100, true)) == HandlerB);
    router.Register(0x18FEF100, true, HandlerC);
    CHECK(router.Find(Frame(0x18FEF100, true)) == HandlerC);
}

void TestPrefixLongestMatch()
{
    MessageRouter router;
    router.RegisterPrefix(0x700, 3, false, HandlerA);  // 0x700-0x7FF
    router.RegisterPrefix(0x7E0, 7, false, HandlerB);  // 0x7E0-0x7EF
    router.RegisterRange(0x7E8, 0x7EF, false, HandlerC);
    CHECK(router.Find(Frame(0x7E9)) == HandlerC);
    CHECK(router.Find(Frame(0x7E1)) == HandlerB);
    CHECK(router.Find(Frame(0x701)) == HandlerA);
    CHECK(router.Find(Frame(0x100)) == nullptr);
    CHECK(router.PrefixRouteCount() == 3);

    CHECK(router.UnregisterPrefix(0x7E8, 8, false));
    CHECK(!router.UnregisterPrefix(0x7E8, 8, false));
    CHECK(router.Find(Frame(0x7E9)) == HandlerB);
    CHECK(router.PrefixRouteCount() == 2);

    // Extended prefix: J1939 priority 6 (top 3 bits 110).
    router.RegisterPrefix(0x18000000, 3, true, HandlerA);
    CHECK(router.Find(Frame(0x18FEF100, true)) == HandlerA);
    CHECK(router.Find(Frame(0x0CF00400, true)) == nullptr);
}

void TestPriorityAndDefault()
{
    MessageRouter router;
    router.RegisterRange(0x7E0, 0x7EF, false, HandlerA);
    router.Register(0x7E8, false, HandlerB);

    Match match = Match::None;
    CHECK(router.Find(Frame(0x7E8), match) == HandlerB && match == Match::Exact);
    CHECK(router.Find(Frame(0x7E9), match) == HandlerA && match == Match::Prefix);
    CHECK(router.Find(Frame(0x123), match) == nullptr && match == Match::None);

    router.SetDefault(HandlerDefault);
    CHECK(router.Find(Frame(0x123), match) == HandlerDefault && match == Match::Default);
}

void TestDispatchAndStats()
{
    ResetHits();
    MessageRouter router;
    router.Register(0x0C0, false, HandlerA);
    router.RegisterRange(0x400, 0x4FF, false, HandlerB);

    CHECK(router.Dispatch(Frame(0x0C0)) == Match::Exact);
    CHECK(router.Dispatch(Frame(0x450)) == Match::Prefix);
    CHECK(router.Dispatch(Frame(0x123)) == Match::None);
    CHECK(router.Dispatch(Frame(0x900)) == Match::Invalid);        // 12 bits, standard
    CHECK(router.Dispatch(Frame(0x0C0, false, 9)) == Match::Invalid);  // payload_size > 8
    router.SetDefault(HandlerDefault);
    CHECK(router.Dispatch(Frame(0x123)) == Match::Default);

    CHECK(hits_a == 1 && hits_b == 1 && hits_default == 1 && last_id == 0x123);
    const auto& s = router.GetStats();
    CHECK(s.total == 6 && s.exact == 1 && s.prefix == 1 && s.fallback == 1);
    CHECK(s.unrouted == 1 && s.invalid == 2);
    router.ResetStats();
    CHECK(router.GetStats().total == 0);
}

void TestValidation()
{
    MessageRouter router;
    CHECK(Throws([&] { router.Register(0x800, false, HandlerA); }));
    CHECK(Throws([&] { router.Register(0x20000000, true, HandlerA); }));
    CHECK(Throws([&] { router.Register(0x100, false, nullptr); }));
    CHECK(Throws([&] { router.RegisterPrefix(0x100, 12, false, HandlerA); }));
    CHECK(Throws([&] { router.RegisterRange(0x101, 0x102, false, HandlerA); }));  // misaligned
    CHECK(Throws([&] { router.RegisterRange(0x100, 0x17E, false, HandlerA); }));  // not 2^n
    CHECK(Throws([] { MessageRouter bad(0); }));
    CHECK(router.ExactRouteCount() == 0 && router.PrefixRouteCount() == 0);
}

void TestCapacityLimits()
{
    MessageRouter router(4, 12);  // 4 exact entries, 12 trie nodes (2 roots + 10)
    for (std::uint32_t id = 0; id < 4; ++id)
    {
        router.Register(id, false, HandlerA);
    }
    CHECK(Throws([&] { router.Register(0x10, false, HandlerA); }));
    router.Register(0x3, false, HandlerB);  // replacing still works when full
    CHECK(router.Find(Frame(0x3)) == HandlerB);
    CHECK(router.Unregister(0x2, false));
    router.Register(0x10, false, HandlerC);  // freed slot is reused
    CHECK(router.Find(Frame(0x10)) == HandlerC);

    router.RegisterPrefix(0x7E8, 8, false, HandlerA);  // uses 8 nodes
    CHECK(Throws([&] { router.RegisterPrefix(0x100, 3, false, HandlerB); }));  // needs 3, 2 left
    CHECK(router.Find(Frame(0x100)) == nullptr);  // failed insert changed nothing
    router.RegisterPrefix(0x7E0, 7, false, HandlerB);  // shares the path: no new nodes
    CHECK(router.Find(Frame(0x7E1)) == HandlerB);
}

void TestRandomAgainstReference()
{
    MessageRouter router(8192);
    std::unordered_map<std::uint32_t, MessageRouter::Handler> reference;
    const MessageRouter::Handler handlers[] = {HandlerA, HandlerB, HandlerC};
    std::mt19937 generator(42);
    for (int step = 0; step < 50000; ++step)
    {
        const bool extended = (generator() & 1u) != 0;
        const std::uint32_t id = static_cast<std::uint32_t>(generator()) & (extended ? 0x1FFu : 0x7FFu);
        const std::uint32_t key = id | (extended ? 0x80000000u : 0u);
        if (generator() % 3 != 0)
        {
            const auto handler = handlers[generator() % 3];
            router.Register(id, extended, handler);
            reference[key] = handler;
        }
        else
        {
            CHECK(router.Unregister(id, extended) == (reference.erase(key) == 1));
        }
    }
    CHECK(router.ExactRouteCount() == reference.size());
    for (const auto& [key, handler] : reference)
    {
        const bool extended = (key & 0x80000000u) != 0;
        CHECK(router.Find(Frame(key & 0x7FFFFFFFu, extended)) == handler);
    }
}

void TestHashSpread()
{
    MessageRouter router;
    for (std::uint32_t id = 0; id < 2048; ++id)
    {
        router.Register(id, false, HandlerA);  // every 11-bit ID, sequential
    }
    CHECK(router.ExactRouteCount() == 2048);
    CHECK(router.LongestChain() <= 8);
}

void TestNoAllocationWhileRouting()
{
    ResetHits();
    MessageRouter router;
    router.SetDefault(HandlerDefault);
    allocation_count = 0;
    track_allocations = true;
    for (std::uint32_t id = 0; id < 512; ++id)
    {
        router.Register(id, false, HandlerA);
    }
    router.RegisterRange(0x400, 0x4FF, false, HandlerB);
    for (std::uint32_t i = 0; i < 100000; ++i)
    {
        (void)router.Dispatch(Frame(i & 0x7FFu));
    }
    (void)router.Unregister(0x10, false);
    track_allocations = false;
    CHECK(allocation_count == 0);
    CHECK(hits_a + hits_b + hits_default == 100000);
}
} // namespace

int main()
{
    TestExactRoutes();
    TestStandardAndExtendedAreSeparate();
    TestPrefixLongestMatch();
    TestPriorityAndDefault();
    TestDispatchAndStats();
    TestValidation();
    TestCapacityLimits();
    TestRandomAgainstReference();
    TestHashSpread();
    TestNoAllocationWhileRouting();

    if (failures != 0)
    {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "message_router tests passed\n";
    return 0;
}
