// Throughput of MessageRouter::Dispatch with baseline comparison.
// Usage: message_router_benchmark [frames]   (default 10,000,000)
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

#include "vte/routing/message_router.hpp"

namespace
{
volatile std::uint64_t sink = 0;  // keeps the handler from being optimized away

void Handler(const vte::CanFrame& frame)
{
    sink = sink + frame.arbitration_id;
}
} // namespace

int main(int argc, char* argv[])
{
    const std::size_t frames_to_route =
        argc > 1 ? static_cast<std::size_t>(std::strtoull(argv[1], nullptr, 10)) : 1'000'000u;  // Reduced default for baseline comparison

    vte::routing::MessageRouter router;
    std::vector<std::uint32_t> routedIds;

    // Register routes
    for (std::uint32_t id = 0; id < 0x800; id += 4)
    {
        router.Register(id, false, Handler);  // 512 exact standard IDs
        routedIds.push_back(id);
    }
    for (std::uint32_t pgn = 0; pgn < 256; ++pgn)
    {
        router.Register(0x18F00000u | (pgn << 8), true, Handler);  // 256 J1939-style IDs
        routedIds.push_back(0x18F00000u | (pgn << 8));
    }
    for (std::uint32_t block = 0; block < 8; ++block)
    {
        router.RegisterPrefix(block << 8, 3, false, Handler);
    }
    router.RegisterPrefix(0x18000000u, 3, true, Handler);

    std::mt19937 generator(7);
    std::vector<vte::CanFrame> frames(1u << 16);
    for (auto& frame : frames)
    {
        frame.is_extended = generator() % 4 == 0;
        frame.arbitration_id = frame.is_extended
            ? 0x18F00000u | ((static_cast<std::uint32_t>(generator()) % 512u) << 8)
            : static_cast<std::uint32_t>(generator()) & 0x7FFu;
        frame.payload_size = 8;
    }

    for (const auto& frame : frames)
    {
        (void)router.Dispatch(frame);  // warm-up
    }
    router.ResetStats();

    // Benchmark: Hash/Trie routing
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < frames_to_route; ++i)
    {
        (void)router.Dispatch(frames[i & (frames.size() - 1)]);
    }
    const auto stop = std::chrono::steady_clock::now();

    const double routerSeconds = std::chrono::duration<double>(stop - start).count();
    const auto& s = router.GetStats();

    // Baseline: Linear search through registered IDs
    const auto baseline_start = std::chrono::steady_clock::now();
    volatile std::uint64_t baseline_matches = 0;
    for (std::size_t i = 0; i < frames_to_route; ++i)
    {
        const auto& frame = frames[i & (frames.size() - 1)];
        for (const auto& id : routedIds)
        {
            if (frame.arbitration_id == id)
            {
                baseline_matches++;
                break;
            }
        }
    }
    const auto baseline_stop = std::chrono::steady_clock::now();
    const double baselineSeconds = std::chrono::duration<double>(baseline_stop - baseline_start).count();

    // Output results
    std::cout << "MESSAGE ROUTER BENCHMARK (Hash/Trie vs Linear Search)\n";
    std::cout << "====================================================\n\n";
    
    std::cout << "Hash/Trie Implementation:\n";
    std::cout << "  frames routed : " << s.total << '\n'
              << "  exact / prefix / default / unrouted : " << s.exact << " / " << s.prefix
              << " / " << s.fallback << " / " << s.unrouted << '\n'
              << "  elapsed       : " << routerSeconds << " s\n"
              << "  throughput    : " << frames_to_route / routerSeconds / 1e6 << " M frames/s\n"
              << "  avg latency   : " << routerSeconds * 1e9 / frames_to_route << " ns/frame\n"
              << "  hash table    : " << router.ExactRouteCount() << " routes, "
              << router.BucketCount() << " buckets, longest chain " << router.LongestChain()
              << '\n';

    std::cout << "\nLinear Search Baseline:\n";
    std::cout << "  frames matched : " << baseline_matches << '\n'
              << "  elapsed        : " << baselineSeconds << " s\n"
              << "  throughput     : " << frames_to_route / baselineSeconds / 1e6 << " M frames/s\n"
              << "  avg latency    : " << baselineSeconds * 1e9 / frames_to_route << " ns/frame\n";

    std::cout << "\nComparison (Speedup):\n";
    std::cout << "  Speedup        : " << baselineSeconds / routerSeconds << "x faster\n"
              << "  Time saved     : " << (baselineSeconds - routerSeconds) << " s\n"
              << "  Latency ratio  : " 
              << (baselineSeconds * 1e9 / frames_to_route) / (routerSeconds * 1e9 / frames_to_route)
              << "x\n";

    return 0;
}
