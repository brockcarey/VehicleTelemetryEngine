#include <cstddef>
#include <iostream>
#include <stdexcept>

#include "vte/logging/telemetry_ring_buffer.hpp"
#include "vte/types.hpp"

namespace
{
void Check(bool condition, const char* message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}
} // namespace

int main()
{
    try
    {
        vte::logging::TelemetryRingBuffer<vte::TelemetrySample, 3> buffer;
        Check(buffer.capacity() == 3, "Incorrect capacity");
        Check(buffer.Size() == 0, "New buffer is not empty");
        Check(!buffer.GetOldest(0).has_value(), "Empty buffer returned an item");

        buffer.Append({1, 1.0, 1});
        buffer.Append({2, 2.0, 2});
        Check(buffer.Size() == 2, "Incorrect size before wraparound");
        Check(buffer.GetOldest(0)->signal_id == 1, "Incorrect oldest item");
        Check(buffer.GetOldest(1)->signal_id == 2, "Incorrect offset item");
        Check(!buffer.GetOldest(2).has_value(), "Out-of-range offset returned an item");

        buffer.Append({3, 3.0, 3});
        Check(buffer.Size() == 3, "Buffer did not reach capacity");
        buffer.Append({4, 4.0, 4});
        Check(buffer.Size() == 3, "Size exceeded capacity");
        Check(buffer.GetOldest(0)->signal_id == 2, "Oldest item was not overwritten");
        Check(buffer.GetOldest(1)->signal_id == 3, "Incorrect wrapped item");
        Check(buffer.GetOldest(2)->signal_id == 4, "Incorrect newest item");
        Check(!buffer.GetOldest(3).has_value(), "Offset beyond window returned an item");
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
